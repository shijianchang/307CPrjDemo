/**
 * @file app_sm.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "..\utils\co_debug.h"
#include <limits.h>


#include "bsp_dr_lte_uart.h"
#include "c_defs.h"
#include "bsp_dr_ble_uart.h"
#include "app_common.h"
#include "app_sm.h"
#include "semphr.h"
#include "event_groups.h"
#include "..\iot_driver\hal_dr_io_control.h"
#include "..\utils\utility.h"
#include "..\iot_protocol\mqtt_protocol.h"
#include "..\iot_driver\interface_driver.h"
#include "..\iot_task\rs485_task.h"
#include "..\iot_app\app_ota.h"

#define  LTE_ACK_EVENT_BIT 1


uint8_t ClientID = 1;

extern char ftp_cmd_str[128];
char last_at_command[LTE_SEND_CMD_LEN];

char ATRespBuf[LTE_UART_MAXLEN] = { 0 }; //only need one buf,since do not allow to handle more than one AT cmd at the same time

int ATRespBufUsedLen = 0;

extern LTE_STATE        gLteCurrentState;
MQTT_RECV_MSG           gMQTTMsgContent;       //proces one msg at a time       
extern IOT_Info         gIOTInfo;
extern mqtt_msg                gMqttMsg[MQTT_QUEUE_LEN];
extern OTA_PARAM        gOTAParam;

AT_CMD LastATCmd;


RGU_STATE rgu_state;
//bool has_at_command_waiting = true;

SemaphoreHandle_t ATSendRecvSyncSemaphore = NULL;
EventGroupHandle_t LteAckEvent = NULL;  //use to notify that, an AT msg recevied and need to handle

extern void ParseOtaCmd(uint8_t* pBuf, uint32_t BufLen);


int setOta()
{
    log_error_t("[setOta]lteStat=%d\r\n", gLteCurrentState.LteState);

    if(gLteCurrentState.LteState < SERVER_CONNECTED)
    {
        log_error_t("[setOta]lteStat=%d\r\n", gLteCurrentState.LteState);
        return -1;
    }

    memset(ftp_cmd_str, 0, sizeof(ftp_cmd_str));

    if(strlen(gOTAParam.Url) == 0 || strlen(gOTAParam.UserName) == 0 || gOTAParam.Port == 0)
    {
        sprintf(ftp_cmd_str, "AT+FTPOPEN=%s,%s,%s,,,%d,,0\r\n", FTP_URL, FTP_USERNAME, FTP_PASSWORD, FTP_PORT);
    }
    else
    {
        sprintf(ftp_cmd_str, "AT+FTPOPEN=%s,%s,%s,,,%d,,0\r\n", gOTAParam.Url, gOTAParam.UserName, gOTAParam.Password, gOTAParam.Port);
    }

    SendATCmd(ftp_cmd_str, true, FTPOPEN, AT_SET);
    vTaskDelay(100);

    return 0;
    // AT_COMMAND("AT+MIPCALL=1,\"CMNET\"\r\n", true);   // REQUEST IP
    // AT_COMMAND("AT+FTPOPEN=?\r\n", true);
    // AT+FTPOPEN = "111.231.250.105", "ftpuser1", "test" ,,,21,,0
    // AT_COMMAND("AT+FTPOPEN=\"111.231.250.105\",\"ftpuser1\",\"test\" ,,,21,,0\r\n", true);
}

//
char* SendRecvPubBinary(uint8_t *pBinary,int BinaryLen,  int Timeout, MQTT_STATE* pMQTTInfo)
{
    static char Cmd[80] = { 0 };
    static char ErrorCount = 0;
    if (xSemaphoreTake(ATSendRecvSyncSemaphore, portMAX_DELAY) == pdFALSE)
    {
        log_error_t("abnormal condition\r\n");
    }

    int pRecvLen = 0;

    EventBits_t BitState = xEventGroupGetBits(LteAckEvent);
    if (BitState == LTE_ACK_EVENT_BIT)//sometimes, the received package may be seperated, and setbit more than once for one sending AT cmd
    {
        log_error_t("abnormal condition\r\n");
        xEventGroupClearBits(LteAckEvent, LTE_ACK_EVENT_BIT);
    }

    //sprintf(Cmd, "AT+MQTTPUB=%d,\"%s/%s\",%d,0,%d\r\n", CLIENT_ID, pMQTTInfo->FatherTopic, pMQTTInfo->ReportTopic, pMQTTInfo->Qos, BinaryLen);
    sprintf(Cmd, "AT+MQTTPUB=%d,\"%s/%s/%s\",%d,0,%d\r\n", CLIENT_ID, pMQTTInfo->FatherTopic, pMQTTInfo->ReportTopic, gLteCurrentState.IMEI,pMQTTInfo->Qos, BinaryLen);
   // log_debug_t("~~~~~~~~~~~%s~~~~~~~~~\n", Cmd);

    SendATCmd(Cmd, true, MQTT_PUB_ECHO, AT_SET);

    char* pAtMsg = RecvATMsg(&pRecvLen, strlen(Cmd)+1, Timeout);

    if (pRecvLen >= LTE_UART_MAXLEN ) //can not be larger than the input buffer length
    {
        pAtMsg = NULL;
        log_warn("AT msg is too long, Len=%d\r\n", pRecvLen);
    }
    else if (pAtMsg == NULL || pRecvLen==-1)
    {
        log_error_t("Recv AT msg time out,received=%d bytes\r\n", ATRespBufUsedLen);
        ErrorCount++;
    }
    else
    {
        if (ParsePackageCommon(pAtMsg, pRecvLen, ">", 5) == AT_SUCCESS)
        {
            ///////////////////////////////////
            //////////////////////////////////
            //send the binary payload
            /////////////////////////////////

            SendATCmdBinary(pBinary, BinaryLen, true);
            pAtMsg = RecvATMsg(&pRecvLen, 13, Timeout); //wait for +MQTTPUB: 1,1

            if (pRecvLen >= LTE_UART_MAXLEN ) //can not be larger than the input buffer length
            {
                pAtMsg = NULL;
                log_error_t("AT msg is too long, Len=%d\r\n", pRecvLen);
            }
            else if (pAtMsg == NULL || pRecvLen == -1)
            {
                log_error_t("wait for +MQTTPUB: 1,1 time out\r\n");
                ErrorCount++;
            }
            else
            {
                PARSE_AT_RESULT Result;
                if ((Result=ParseMQTTPubPackage(pAtMsg, pRecvLen)) != AT_SUCCESS)//parse + MQTTPUB: 1, 1
                {
                    pAtMsg = NULL;
                }
                else if(Result == AT_ERROR)
                {
                    if (ErrorCount++ > 10)
                    {
                        s_adc_value AdcValue;
                        get_voltage(&AdcValue);

                        if (AdcValue.small_Bat < BACKUP_BAT_PROTECTION_LOW_VOL)
                        {
                            log_debug("Backup battery is too low %f  ..........\r\n", AdcValue.small_Bat);
                        }
                        ErrorCount = 0; //clear retry before go to next step
                        gLteCurrentState.LteState = BOOT_UP;
                        hal_lte_reset();
                        vTaskDelay(pdMS_TO_TICKS(500));
                        log_debug("MQTT Pub got error for %d times  ..........\r\n", ErrorCount);
                    }
                    pAtMsg = NULL;
                }
                else if (Result == AT_SUCCESS)
                {
                    ErrorCount = 0;
                    log_debug("MQTT Pub success ..........\r\n");
                }

            }
            ///////////////////////////////////
            //////////////////////////////////
        }
        else if (ParsePackageCommon(pAtMsg, pRecvLen, "ERROR", 5) == AT_SUCCESS)
        {
            if (ErrorCount++ > 10)
            {
                s_adc_value AdcValue;
                get_voltage(&AdcValue);

                if (AdcValue.small_Bat < BACKUP_BAT_PROTECTION_LOW_VOL)
                {
                    log_debug("Backup battery is too low %f  ..........\r\n", AdcValue.small_Bat);
                }
                ErrorCount = 0; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                log_debug("MQTT Pub got error for %d times  ..........\r\n", ErrorCount);
            }      
        }
    }
    if (ErrorCount> 10)
    {
        s_adc_value AdcValue;
        get_voltage(&AdcValue);

        if (AdcValue.small_Bat < BACKUP_BAT_PROTECTION_LOW_VOL)
        {
            log_debug("Backup battery is too low %f  ..........\r\n", AdcValue.small_Bat);
        }
        ErrorCount = 0; //clear retry before go to next step
        gLteCurrentState.LteState = BOOT_UP;
        hal_lte_reset();
        vTaskDelay(pdMS_TO_TICKS(500));
        log_debug("MQTT Pub got error for %d times  ..........\r\n", ErrorCount);
    }
    LastATCmd.Cmd = NONE;
    xSemaphoreGive(ATSendRecvSyncSemaphore);
    return pAtMsg;
}


char* SendRecvATCmd(char *CmdStr, LTE_SM_AT_CMD Cmd, LTE_SM_AT_CMD_TYPE Type, char* RecvBuf, int* pInLen,int MinResponseLen,int Timeout)
{
    if (xSemaphoreTake(ATSendRecvSyncSemaphore, portMAX_DELAY) == pdFALSE)
    {
        log_error_t("abnormal condition\r\n");
    }

    int pRecvLen = 0;

    EventBits_t BitState = xEventGroupGetBits(LteAckEvent);
    if (BitState == LTE_ACK_EVENT_BIT)//sometimes, the received package may be seperated, and setbit more than once for one sending AT cmd
    {
        log_error_t("abnormal condition\r\n");
        xEventGroupClearBits(LteAckEvent, LTE_ACK_EVENT_BIT);
    }

    SendATCmd(CmdStr, true, Cmd, Type);
    vTaskDelay(200);//to do,useless, need to be removed
    char* pAtMsg = RecvATMsg(&pRecvLen, MinResponseLen, Timeout);
    log_debug_t("sjc  pRecvLen : %d\r\n",pRecvLen);
		
    if (pRecvLen >= LTE_UART_MAXLEN || pRecvLen > *pInLen) //can not be larger than the input buffer length
    {
        *pInLen = -1;
        pAtMsg = NULL;
        log_error_t("AT msg is too long, Len=%d\r\n", pRecvLen);
    }
    else if (pAtMsg == NULL || pRecvLen == -1)
    {
        s_adc_value AdcValue;
        get_voltage(&AdcValue);

        if (AdcValue.small_Bat < BACKUP_BAT_PROTECTION_LOW_VOL)
        {
            log_debug("Backup battery is too low %f  ..........\r\n", AdcValue.small_Bat);
        }
        log_error_t("Recv AT msg time out\r\n");
    }
    else
    {
        memcpy(RecvBuf, pAtMsg, pRecvLen); //copy the msg in this critical section , the data may be modified after exit this section
        *pInLen = pRecvLen;
    }
    LastATCmd.Cmd = NONE;
    xSemaphoreGive(ATSendRecvSyncSemaphore);
    return pAtMsg;
}
void SendATCmdBinary(uint8_t* CmdStr, int Len, bool bLog)
{
    if (CmdStr == NULL)
        return;

    LastATCmd.Cmd = MQTT_PUB_RESULT;
    LastATCmd.Type = AT_SET;

    if(bLog)
#if CONFIG_LOG_LEVEL >= 4
        //dump_hex(CmdStr, Len);
#endif
    ATRespBufUsedLen = 0; //new cmd

    hal_lte_uart_send(CmdStr, Len);

    return;
}
void SendATCmd(char *CmdStr, bool bLog, LTE_SM_AT_CMD Cmd, LTE_SM_AT_CMD_TYPE Type)
{
    if (CmdStr == NULL)
        return;

    if (strlen(CmdStr) >= LTE_SEND_CMD_LEN - 2)
    {
        log_warn("AT Command is too long\r\n");
        return;
    }

    if (bLog)
        log_debug_t("SendATCmd(%s)\r\n", CmdStr);


    LastATCmd.Cmd = Cmd;
    LastATCmd.Type = Type;

    //has_at_command_waiting = true;

    ATRespBufUsedLen = 0; //new cmd
    memset(ATRespBuf, 0, sizeof(ATRespBuf));
    hal_lte_uart_send((uint8_t*)CmdStr, strlen(CmdStr));

    return;
}

void AT_COMMAND(char *cmd, bool print_log)
{
    static char uart_cmd[LTE_SEND_CMD_LEN];
    if (cmd == NULL)
        return;

    if (strlen(cmd) >= LTE_SEND_CMD_LEN - 2)
    {
        log_warn("AT Command is too long\r\n");
        return;
    }

    if (print_log)
        log_info_t("\r\nAT_COMMAND(%s)\r\n", cmd);

    sprintf(last_at_command, "%s", cmd);
    // log_debug_t("last_at_command:{%s}\r\n", last_at_command);
    sprintf(uart_cmd, "%s\r\n", last_at_command);
    //has_at_command_waiting = true;
    // Output_String_to_UART(USART2, uart_cmd, strlen(uart_cmd));

    hal_lte_uart_send((uint8_t*)uart_cmd, strlen(uart_cmd));
    // log_debug_array_ex("lte AT s: ", uart_cmd, strlen(uart_cmd));

    return;
}
char* RecvATMsg(int* pLen, int MinResponseLen, int timeout)
{
    int TickValue = pdMS_TO_TICKS(timeout);
    do
    {
        EventBits_t xEventGroupValue = xEventGroupWaitBits(
            LteAckEvent,/* The event group to read. */
            LTE_ACK_EVENT_BIT,/* Bits to test. */
            /* Clear bits on exit if the
            unblock condition is met. */
            pdTRUE,
            /* Don't wait for all bits. This
            parameter is set to pdTRUE for the
            second execution. */
            pdFALSE,
            /* time out. */
            TickValue);

        if ((xEventGroupValue & LTE_ACK_EVENT_BIT) == 0)
        {//time out
            *pLen = -1;
            return NULL;
        }
        //log_debug_t("ATRespBufUsedLen=%d, MinResponseLen=%d\r\n\r\n", ATRespBufUsedLen, MinResponseLen);
    }while (ATRespBufUsedLen < MinResponseLen);

    *pLen = ATRespBufUsedLen;
    return ATRespBuf;


}
// osTimerDef(delay_send_at_timer, delay_send_at_timer_callback);
// delay_send_at_timerHandle = osTimerCreate(osTimer(delay_send_at_timer), osTimerOnce, NULL);
/* delay_send_at_timer_callback function */


//lte_sm_status lte_sim_action(const char *info);

void lte_init()
{
    rgu_state = NORMAL;
    //has_at_command_waiting = false;

    ATSendRecvSyncSemaphore = xSemaphoreCreateMutex();
    if(ATSendRecvSyncSemaphore == NULL)
    {
        log_error("ATSendRecvSyncSemaphore Create Failed!\r\n");
    }
    else
    {
        xSemaphoreGive(ATSendRecvSyncSemaphore); //set to 1
    }

    LteAckEvent = xEventGroupCreate();
    if (LteAckEvent != NULL)
    {
        xEventGroupClearBits(LteAckEvent, LTE_ACK_EVENT_BIT);
    }

    SetLteStartState();
    gps_init();
    InitMQTT();
    DeviceInit();
    MCInit();
    InitOTA();
}

void SetLteStartState()
{
    LastATCmd.Cmd    = NONE;
    LastATCmd.Type   = AT_SET;
    ATRespBufUsedLen = 0;
    memset(ATRespBuf, 0, LTE_UART_MAXLEN);
    gLteCurrentState.LteState = BOOT_UP;
    memset(gLteCurrentState.CCID, 0, sizeof(gLteCurrentState.CCID));
    memset(gLteCurrentState.IMEI, 0, sizeof(gLteCurrentState.IMEI));
    memset(gLteCurrentState.IP, 0, sizeof(gLteCurrentState.IP));
    gLteCurrentState.bSimReady = false;
    gLteCurrentState.CellId = 0;
    gLteCurrentState.Csq = 0;
    gLteCurrentState.LAC = 0;
    gLteCurrentState.bWill = false;
    gLteCurrentState.SystemTimeUnix = 0;
    gLteCurrentState.LoginReason = 0;
}

void DeviceInit()
{
    gIOTInfo.IotState            = DEVICE_STATE_UNKNOWN;
    //gIOTInfo.IotState          = DEVICE_STATE_UNLOCK; //for test
    gIOTInfo.Warning             = 0;
    gIOTInfo.UnlockQueryInterval = DEFAULT_GPS_UNLOCK_QUERY_INTERVAL;
    gIOTInfo.LockQueryInterval   = DEFAULT_GPS_LOCK_QUERY_INTERVAL;
    gIOTInfo.WakeupInterval      = DEFAULT_GPS_WAKEUP_INTERVAL;
    gIOTInfo.LockHeatBeatInterval = DEFAULT_HB_LOCK_INTERVAL;
    gIOTInfo.UnLockHeatBeatInterval = DEFAULT_HB_UNLOCK_INTERVAL;
    gIOTInfo.ViechleModel        = VIECHLE_DAXIANG;
    gIOTInfo.BatLockState        = BAT_LOCK_UNKNOWN;
    gIOTInfo.AccStat             = 0;
    gIOTInfo.MainBatCalib        = 0;
    gIOTInfo.BakBatCalib         = 0;
}

void Set_new_lte_state(LTE_SM_STATUS new_state)
{
    gLteCurrentState.LteState = new_state;
}


/////new arch by Jim
void lte_sm_process(LTE_SM_AT_CMD ATCmd,char *info, int length)
{
    if (info == NULL)
        return;

    //if (length < 1000) //the GPS data sometimes are too long, log_debug_t will cause the gLteCurrentState.LteState corruption
    //{
    //    log_debug_t("(current_status=%d, datalen=%d):{Recv info: %s}\r\n", gLteCurrentState.LteState, length, info);
    //}
    //else
    //    log_debug_t("(current_status=%d, datalen=%d)\r\n", gLteCurrentState.LteState, length);

    if (length > LTE_UART_MAXLEN)
        return;

#ifdef AT_FORWARD_BLE
    hal_ble_uart_send(info, length);  //debug
#endif // AT_FORWARD_BLE

#ifdef AT_FORWARD_485
    HALRS485Send(info, length);  //debug
#endif // AT_FORWARD_BLE


    //1st catagory, LTE proactively send the package to mcu(e.g MQTT msg from server), parse and handle the msg here
    if (ATCmd == CMD_READY && gLteCurrentState.LteState == START)
    {
        log_info_t("Modem boot up.\r\n");
        gLteCurrentState.LteState = BOOT_UP;
    }
    else if (ATCmd == COLD_START_TIMEOUT)
    {
        //TODO what to do?
    }
    else if (ATCmd == MQTT_MSG)
    {
        //workaround when +MQTTPUB:1,1 combined with +MQTTMSG in one package
        //char test[] = { "+MQTTMSG: 1,0,\"XIAOCHAO/Command/865403062806690\",\"\0xAA\0\0\"\r\nAT+MQTTPUB=1,\"XIAOCHAO / Report / 865403062806690\",2,0,29\r\n>\r\n\r\n"};
        char* pFind = NULL,*pMQTTMSGOffset=NULL;
        if (
            ((pFind= memstrstr(info, length, "MQTTPUB:",8))!=NULL && LastATCmd.Cmd == MQTT_PUB_RESULT)
            || 
            ((pFind= memstrstr(info, length, "AT+MQTTPUB=",11))!=NULL && LastATCmd.Cmd == MQTT_PUB_ECHO)
            )
        {
            pMQTTMSGOffset = memstrstr(info, length, "+MQTTMSG", 8);
            if (LteAckEvent != NULL)
            {
               /* log_debug("======================================\n");
                log_debug("/workaround when +MQTTPUB:1,1 combined with +MQTTMSG in one package,%s\n",pFind);
                log_debug("======================================\n");*/
                
                memcpy(ATRespBuf + ATRespBufUsedLen, pFind, length-(pFind-info)); 
                ATRespBufUsedLen = ATRespBufUsedLen + length - (pFind - info); //
                //log_debug_t("Len=%d, ATRespBuf=%s\r\n\r\n", ATRespBufUsedLen, ATRespBuf);
                xEventGroupSetBits(LteAckEvent, LTE_ACK_EVENT_BIT);
                if (pFind > pMQTTMSGOffset) // MQTTPUB is behind the +MQTTMSG
                {
                    log_debug("org len=%d, new len=%d\r\n", length, pFind - info);
                    length = pFind - info;
                }
            }
            else
            {
                log_error("LteAckEvent is NULL!\r\n");
            }
            
        }

        //parse and get the topic and msg

        if (ParseMQTTMSGPackage(info, &length, &gMQTTMsgContent) == AT_SUCCESS)
        {
#if 0
            HandleMqttMsg((uint8_t*)gMQTTMsg.Msg, sizeof(gMQTTMsg.Msg));
#else
            // sendto queue
            if (MqttQueueHandle)
            {
                //log_debug_t("[lte_sm_process]sendto mqtt queue. len=%d sz=%d\r\n", length, sizeof(gMQTTMsg.Msg));
                uint8_t AvaiableSlotIdx = 0;
                while (AvaiableSlotIdx < MQTT_QUEUE_LEN)
                {
                    if (!gMqttMsg[AvaiableSlotIdx].bUsed)
                        break;
                    AvaiableSlotIdx++;
                }
                if (AvaiableSlotIdx >= MQTT_QUEUE_LEN)
                {
                    log_debug_t("MQTT Msg Queue is full, will drop the MQTT msg !!!!!!!!!!\r\n");
                }
                else
                {

                    memset(&gMqttMsg[AvaiableSlotIdx], 0, sizeof(mqtt_msg));
                    memcpy(gMqttMsg[AvaiableSlotIdx].msg, gMQTTMsgContent.Msg, length);
                    gMqttMsg[AvaiableSlotIdx].len = length;
                   
                    uint8_t Ret = 0;
                    if ((Ret = xQueueSend(MqttQueueHandle, (void*)&AvaiableSlotIdx, NULL)) != pdPASS)
                    {
                        log_debug_t("Send to MQTT handler queue failed, ret=%d\r\n", Ret);
                    }
                    else
                    {
                        gMqttMsg[AvaiableSlotIdx].bUsed = true;
                        log_debug_t("Send to MQTT handler queue %d sucess!!!\r\n", AvaiableSlotIdx);
                    }
                }
               
            }
#endif
        }
    }
    else if (ATCmd == MQTT_BREAK)
    {
        //todo
    }
    else if (ATCmd == MQTT_AUTHEVENT)
    {
        //todo
    }
    else
    {
        //2nd catagory, ack of at cmd,set the Semaphore and copy the msg to buffer,the thread who send the AT CMD will handle this msg
        switch (ATCmd)
        {
        case RESP_OK:
        case RESP_ERR:
        case AT:
        case CCLK:
        case CFUN:
        case CGSN:
        case CCID:
        case CSQ:
        case COPS:
        case CPIN:
        case CEREG:
        case SETGTGPSPOWER: //"set" response "ok", but query and parameter range returns msg
		case QUERYGTGPSPOWER:
        case GTGPS:
        case GTGPSEPO:
        case GTGPSSET:
        case GTTS:
        case MIPCALL:
        case MQTT_USER://"set" response "ok", but query and parameter range returns msg
        case MQTT_OPEN:
        case MQTT_SUB:
        case MQTT_PUB_RESULT:
        case MQTT_PUB_ECHO:
        case MQTT_UNSUB:
        case MQTT_CLOSE:
        case MQTT_WILL://"set" response "ok", but query and parameter range returns msg
            if (LastATCmd.Cmd != ATCmd) //skip this response package, do not trigger LteAckEvent
                break;

            if (LteAckEvent != NULL)
            {
                //memset(ATRespBuf, 0, LTE_UART_MAXLEN);
                memcpy(ATRespBuf+ ATRespBufUsedLen, info, length);
                ATRespBufUsedLen = ATRespBufUsedLen+length;

                xEventGroupSetBits(LteAckEvent, LTE_ACK_EVENT_BIT);
            }
            else
            {
                log_error("LteAckEvent is NULL!\r\n");
            }
            break;
        default:
            //3rd catagory, unrecongnized msg

            break;
        }

    }

}

LTE_SM_AT_CMD ParseATRecvPackage(char *info, int length,char** pStartReturn)
{
    LTE_SM_AT_CMD FistATCmd = NONE;
    char* pStart = NULL;
    *pStartReturn = NULL;
    uint8_t MatchCount = 0;
    if (length < 0)
        return NONE;
    if ((pStart=strstr(info, "AT command ready"))!= NULL)
    {
        log_info_t("Modem boot up.\r\n");
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CMD_READY;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "+SIM READY"))!= NULL)
    {
        log_info_t("SIM READY...\r\n");
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CMD_READY;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "GNSS COLD START TIMEOUT"))!= NULL)
    {
        log_info_t("GNSS COLD START TIMEOUT...\r\n");
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = COLD_START_TIMEOUT;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "AT\r"))!= NULL) //"AT\r\nOK\r\n"
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = AT;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "CCLK"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CCLK;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "CFUN"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CFUN;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "CGSN:"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CGSN;
        }
        MatchCount++;
        ParseCGSNPackage(info, length);
    }
    if ((pStart = strstr(info, "CCID"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CCID;
        }
        MatchCount++;
        ParseCCIDPackage(info, length);
    }
    if ((pStart = strstr(info, "CSQ"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CSQ;
        }
        MatchCount++;
        ParseCSQPackage(info, length);
    }
    if ((pStart = strstr(info, "COPS"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = COPS;
        }
        MatchCount++;
        ParseCOPSPackage(info, length);
    }
    if ((pStart = strstr(info, "CPIN"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CPIN;
        }
        if (ParsePackageCommon(info, length, "+CPIN: READY\r\n", 10) == AT_SUCCESS)
        {
            gLteCurrentState.bSimReady = true;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "CEREG"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = CEREG;
        }
        MatchCount++;
        ParseCEREGPackage(info, length);
    }
    //Received the MQTT message
    if ((pStart = memstrstr(info, length,"+MQTTMSG:",9))!= NULL)
    {
        if (memstrstr(pStart + 1, length-(pStart + 1- info),"+MQTTMSG:",9) != NULL)
        {
            log_debug("=======================================================\r\n");
            log_debug("==========more than one MQTT MSG in one send  =========\r\n");
            log_debug("=======================================================\r\n");
        }
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_MSG;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "GPSPOWER:"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = QUERYGTGPSPOWER;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "GPSPOWER=")) != NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = SETGTGPSPOWER;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "GPSEPO"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = GTGPSEPO;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "GPSSET"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = GTGPSSET;
        }
        MatchCount++;
    }

    if ((pStart = strstr(info, "GTGPS?"))!= NULL) //must behind all other GPS cmd
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = GTGPS;
        }
        MatchCount++;
    }

    if ((pStart = strstr(info, "TTS: END"))!= NULL)  //-- GTTS
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = GTTS;
        }
        MatchCount++;
    }

    if ((pStart = strstr(info, "MIPCALL"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MIPCALL;
        }
        MatchCount++;
        ParseMIPCALLPackage(info, length);
    }
    if ((pStart = strstr(info, "MQTTUSER"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_USER;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "MQTTOPEN"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_OPEN;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "MQTTSUB:"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_SUB;
        }
        MatchCount++;
    }
    if ((pStart = memstrstr(info,length, "+MQTTPUB:",9))!= NULL) //pub is different with sub, pub needs to send 2 msgs
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_PUB_RESULT;
        }
        MatchCount++;
    }
    if ((pStart = memstrstr(info, length, "AT+MQTTPUB=",11))!= NULL) //pub is different with sub, pub needs to send 2 msgs
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_PUB_ECHO;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "MQTTUNSUB:"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_UNSUB;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "MQTTCLOSE"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_CLOSE;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "MQTTWILL"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_WILL;
        }
        MatchCount++;
    }


    
    if ((pStart = strstr(info, "MQTTBREAK"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_BREAK;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "MQTTMSGI"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_MSGI;
        }
        MatchCount++;
    }
    if ((pStart = strstr(info, "MQTTAUTHEVENT"))!= NULL)
    {
        if (*pStartReturn == NULL || (pStart < *pStartReturn && pStart != NULL))
        {
            *pStartReturn = pStart;
            FistATCmd = MQTT_AUTHEVENT;
        }
        MatchCount++;
    }

    if (MatchCount > 1)
    {
       /* log_debug("============================================\r\n");
        log_debug("==========%d packages in one send  =========\r\n", MatchCount);
        log_debug("============================================\r\n");*/

    }
        

    if (strstr(info, "\r\n\r\nok\r\n")|| strstr(info, "\r\n\r\nOK\r\n") || strstr(info, "OK\r\n")) //need to check the difference with OK in other cmd
    {
        if (FistATCmd == NONE)
        {
            *pStartReturn = info;
            FistATCmd = RESP_OK;
        }
            
    }
    if ( strstr(info, "\r\n\r\nerror\r\n")|| strstr(info, "\r\n\r\nERROR\r\n")) //need to check the difference with error in other cmd
    {
        if (FistATCmd == NONE)
        {
            *pStartReturn = info;
            FistATCmd = RESP_ERR;
        }
    }
    //unknow cmd
    //log_warn("unknown cmd: %s.\r\n",info);
    if(FistATCmd ==NONE)
        *pStartReturn = info;
    return FistATCmd;
}

PARSE_AT_RESULT ParseOKPackage(const char *pInfo, int Length)
{
    char *p = NULL;
    if (Length < 2)
    {
        return LEN_SHORT;
    }

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }

    if (Length <= 0)
        return LEN_SHORT;

    if (strstr(pInfo, "OK\r\n")) //need to check the difference
    {
        return AT_SUCCESS;
    }

    if (strstr(pInfo, "ERROR\r\n")) //need to check the difference
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}


PARSE_AT_RESULT ParsePackageCommon(const char *pInfo, int Length, char* pStringToMatch,int MinLen)
{
    char *p = NULL;
    if (Length < MinLen)
        return LEN_SHORT;

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    if (strstr(pInfo, pStringToMatch))
    {
        return AT_SUCCESS;
    }
    if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }

}


PARSE_AT_RESULT ParseCCIDPackage(const char *pInfo, int Length)
{
    char *p = (char *)pInfo;

    if (Length < 15)
        return LEN_SHORT;

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    if (0 != (p = strstr(pInfo, "+CCID:")))
    {

        if (sscanf(p, "+CCID: %s", gLteCurrentState.CCID) == 0) //check if overflow
        {
            log_warn("sscanf + CCID failed \r\n");
            return AT_ERROR;
        }
        log_warn("\r\nCCID=%s\r\n", gLteCurrentState.CCID);


        return AT_SUCCESS;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseCGSNPackage(const char *pInfo, int Length)
{
    char *p = (char *)pInfo;
    if (Length < 15)
        return LEN_SHORT;

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    if (0 != (p = strstr(pInfo, "+CGSN:")))
    {

        if (sscanf(p, "+CGSN: \"%[^\"]", gLteCurrentState.IMEI) == 0) //to do check if overflow
        {
            log_warn("sscanf + CGSN failed \r\n");
            return AT_ERROR;
        }
        log_warn("\r\nIMEI=%s\r\n", gLteCurrentState.IMEI);


        return AT_SUCCESS;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseCSQPackage(const char *pInfo, int Length)
{
    char *p = NULL;
    if (Length < 10)
        return LEN_SHORT;


    if (0 != (p = strstr(pInfo, "+CSQ:")))
    {
        int rssi = 0;
        int ber = 0;
        if (sscanf(p, "+CSQ: %d,%d", &rssi, &ber) == 0)
        {
            log_warn("sscanf +CSQ failed \r\n");
            return AT_ERROR;
        }

        if (rssi == 99 || rssi == 0|| rssi == 1)
        {
            log_warn("\r\nNo signal\r\n");
            gLteCurrentState.Csq = -114; //still record
            return AT_SUCCESS;
        }

        rssi = -109 + (rssi - 2) * 2;

        log_debug_t("\r\nRSSI is %d\r\n", rssi);
        gLteCurrentState.Csq = rssi;

        return AT_SUCCESS;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }

}

PARSE_AT_RESULT ParseCCLKPackage(const char *pInfo, int Length)
{
    Date CurrentTime;
    char *p = NULL;
    if (Length < 22)
        return LEN_SHORT;

    uint32_t Year=0,Month=0,Day=0,Hour=0,Min=0,Sec=0,TimeZone = 0;
    if (0 != (p = strstr(pInfo, "+CCLK:")))
    {
        if (sscanf(p, "+CCLK: \"%u/%u/%u,%u:%u:%u %u", &Year, &Month,&Day,&Hour,&Min,&Sec,&TimeZone) < 6)
        {
            log_warn("sscanf +CCLK failed \r\n");
            return AT_ERROR;
        }

        CurrentTime.Year = Year + 2000;
        CurrentTime.Month = Month;
        CurrentTime.Day = Day;
        CurrentTime.Hour = Hour;
        CurrentTime.Min = Min;
        CurrentTime.Sec = Sec;
        TimeZone = TimeZone / 4;//相对于格林尼治标准时间的时区偏移量，以四分之一小时[-47~+ 48]为单位。如果未指定此值，则时区偏移量将为 0。
     //to do, handle 1/4 timezone
        log_info_t("\r\n Current Time is %d/%d/%d,%d:%d:%d,TimeZone=%d\r\n", CurrentTime.Year, CurrentTime.Month, CurrentTime.Day, CurrentTime.Hour, CurrentTime.Min, CurrentTime.Sec, TimeZone);

        uint32_t UnixTime = DateToUnix(&CurrentTime, TimeZone);
        if (IsTimeValid(UnixTime))
        {
            memcpy(&gLteCurrentState.SystemTime, &CurrentTime, sizeof(Date));
            gLteCurrentState.SystemTimeUnix = UnixTime;
            return AT_SUCCESS;
        }
        else
            return AT_ERROR;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseCOPSPackage(const char *pInfo, int Length)
{
    char *p = (char *)pInfo;
    if (Length < 15)
        return LEN_SHORT;

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    if (0 != (p = strstr(pInfo, "+COPS:")))
    {
        //TO DO

        return AT_SUCCESS;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseCEREGPackage(const char *pInfo, int Length)
{
    int NetState = 0, n = 0;
    char *p = NULL;
    if (Length < 8)
        return LEN_SHORT;


    if (0 != (p = strstr(pInfo, "+CEREG:")))
    {
        if (sscanf(p, "+CEREG: %d,%d", &n, &NetState) == 0)
        {
            log_warn("sscanf +CEREG failed \r\n");
            return AT_ERROR;
        }



        log_info_t("\r\n NetState is %d\r\n", NetState);

        gLteCurrentState.NetRegState = NetState;

        return AT_SUCCESS;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseMIPCALLPackage(const char *pInfo, int Length)
{

    char *p = NULL;
    if (Length <15)
        return LEN_SHORT;

  int IP[4]={0};
    if (0 != (p = strstr(pInfo, "+MIPCALL:")))
    {
        if (sscanf(p, "+MIPCALL: %d.%d.%d.%d", &IP[0], &IP[1], &IP[2], &IP[3]) == 0)
        {
            log_warn("sscanf +MIPCALL failed \r\n");
            return AT_ERROR;
        }

        gLteCurrentState.IP[0] = IP[0];
        gLteCurrentState.IP[1] = IP[1];
        gLteCurrentState.IP[2] = IP[2];
        gLteCurrentState.IP[3] = IP[3];
        log_info_t("ip: %d.%d.%d.%d\r\n", gLteCurrentState.IP[0], gLteCurrentState.IP[1], gLteCurrentState.IP[2], gLteCurrentState.IP[3]);

        return AT_SUCCESS;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }

}

PARSE_AT_RESULT ParseGPSColdStartPackage(const char *pInfo, int Length, GPS_INFO * pGpsInfo)
{
    char *p = (char *)pInfo;
    if (Length < 2)
        return LEN_SHORT;

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    if (strstr(pInfo, "GNSS COLD START TIMEOUT")) //need to check the difference
    {
        pGpsInfo->GPSErr = GPS_START_FAIL;
        return AT_ERROR;
    }

    if (strstr(pInfo, "OK\r\n")) //need to check the difference
    {
        return AT_SUCCESS;
    }

    if (strstr(pInfo, "ERROR\r\n")) //need to check the difference
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseGPowerQueryPackage(const char *pInfo, int Length, int* pGPSOnOff)
{
    char *p = (char *)pInfo;
    if (Length < 15)
        return LEN_SHORT;

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }

    if (Length <= 0)
        return LEN_SHORT;

    if (0 != (p = strstr(pInfo, "+GTGPSPOWER:")))
    {

        if (sscanf(p, "+GTGPSPOWER: %d", pGPSOnOff) == 0)
        {
            log_warn("sscanf +GTGPSPOWER: failed \r\n");
            return AT_ERROR;
        }

        log_info_t("\r\n+GTGPSPOWER:=%d\r\n", *pGPSOnOff);
        return AT_SUCCESS;
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseMQTTMSGPackage(const char *pInfo, int* pLength, MQTT_RECV_MSG* Msg)
{
    char *p = NULL;
    int Length = *pLength;
    int Len = Length;
    p = (char *)pInfo;
    if (Length < 10)
        return LEN_SHORT;
    while ((*p == '\r' || *p == '\n') && Len > 0)
    {
        p++;
        Len--;
    }

    if (Len <= 0)
        return LEN_SHORT;

    while ((pInfo[Length-1] == '\r' || pInfo[Length-1] == '\n') && Length > 1)
    {
        Length--;
    }

    if (pInfo[Length - 1] != '"')
        return INVALID_DATA;

    static char Section[300] = { 0 };
    int SectionLen = 0,ret=0;
    float TmpFloat = 0;
    if (NULL != (p = strstr(p, "MQTTMSG:")))
    {
        memset(Section, 0, sizeof(Section));
        SectionLen = 0;
        p[8] = ','; //fake the string, otherwise GetSection will not work for the 1st parameter

        if ((SectionLen = GetSection(p, Section, sizeof(Section), 1, ",",true)) > 0)
        {
            if (atof_s(Section, SectionLen, &TmpFloat) >= 0)
            {
                Msg->ClientId = (uint32_t)TmpFloat & 0xff;
                ret++;
            }
        }

        memset(Section, 0, sizeof(Section));
        SectionLen = 0;
        TmpFloat = 0;
        if ((SectionLen = GetSection(p, Section, sizeof(Section), 2, ",", true)) > 0)
        {
            if (atof_s(Section, SectionLen, &TmpFloat) >= 0)
            {
                Msg->Qos = (uint32_t)TmpFloat & 0xff;
                ret++;
            }
        }

        memset(Section, 0, sizeof(Section));
        SectionLen = 0;
        if ((SectionLen = GetSection(p, Section, sizeof(Section), 1, "\"", true)) > 0)
        {
            SectionLen = SectionLen > sizeof(Msg->Topic) ? sizeof(Msg->Topic) : SectionLen;
            memcpy(Msg->Topic, Section, SectionLen);
            ret++;
        }

        int Index = 0;//find the 3rd ' " '
        char* pCurPos = p;
        for (Index = 0; Index < 3; Index++)
        {
            if ((pCurPos = strstr(pCurPos, "\"")) == NULL)
            {
                break;
            }
            else
            {
                pCurPos++;
            }
        }

        if(Index<3)
        {
            log_warn("\r\nCan not find the MQTT msg section\r\n");
            return AT_ERROR;
        }

        memcpy(Msg->Msg, pCurPos, Length- (pCurPos-pInfo)-1); //exclude the ' " '
        *pLength = Length - (pCurPos - pInfo) - 1;
        /*memset(Section, 0, sizeof(Section));
        SectionLen = 0;
        if ((SectionLen = GetSection(p, Section, sizeof(Section),3, "\"", false)) > 0)
        {
            SectionLen = SectionLen > sizeof(Msg->Msg) ? sizeof(Msg->Msg) : SectionLen;
            memcpy(Msg->Msg, Section, SectionLen);
            ret++;
        }*/

        if (ret >= 3)
        {
            //log_info_t("\r\nMQTT msg is %d, %d, %s, Msg=%s\r\n", Msg->ClientId, Msg->Qos, Msg->Topic, Msg->Msg);
            return AT_SUCCESS;
        }
        else
        {
            log_warn("parse +MQTTMSG failed \r\n");
            return AT_ERROR;
        }

        /*if ((ret=sscanf(p, "+MQTTMSG: %d,%d,%s,%s", &clientId, &Qos, Msg->Topic, Msg->Msg)) >= 4)
        {
            Msg->ClientId = clientId & 0xff;
            Msg->Qos = Qos & 0xff;
            log_debug_t("\r\nMQTT msg is %d, %d, %s, %s\r\n", Msg->ClientId, Msg->Qos, Msg->Topic, Msg->Msg);
            return AT_SUCCESS;
        }
        else
        {
            log_debug_t("sscanf +MQTTMSG failed \r\n");
            return AT_ERROR;
        }*/
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseMQTTOpenPackage(const char *pInfo, int Length, MQTT_STATE* pMQTTInfo)
{
    char *p = NULL;
    p = (char *)pInfo;
    int clientId = 0, Status = 0;

    if (Length < 10)
        return LEN_SHORT;

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }

    if (Length <= 0)
        return LEN_SHORT;

    if (NULL != (p = strstr(p, "+MQTTOPEN:")))
    {
        if (sscanf(p, "+MQTTOPEN: %d, %d", &clientId, &Status) > 1)
        {
            if (Status == 1)
            {
                pMQTTInfo->MqttState = MQTT_STATE_OPEN;
            }
            else
            {
                pMQTTInfo->MqttState = MQTT_STATE_DISCONNECT;
            }
            return AT_SUCCESS;
        }
        else
        {
            log_warn("sscanf +MQTTOPEN failed \r\n");
            return AT_ERROR;
        }
    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseMQTTSubPackage(const char *pInfo, int Length, MQTT_STATE* pMQTTInfo)
{
    char *p = NULL;
    p = (char *)pInfo;
    int clientId = 0, Status = 0;
    if (Length < 10)
        return LEN_SHORT;
    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    if (NULL != (p = strstr(p, "+MQTTSUB:")))
    {
        if (sscanf(p, "+MQTTSUB:%d,%d", &clientId, &Status) > 1)
        {
            if (Status == 1)
            {
                pMQTTInfo->MqttState = MQTT_STATE_SUB;
            }

            return AT_SUCCESS;
        }
        else
        {
            log_warn("sscanf +MQTTSUB failed \r\n");
            return AT_ERROR;
        }

    }
    else if (strstr(pInfo, "ERROR\r\n"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }

}
PARSE_AT_RESULT ParseMQTTPubPackage(const char *pInfo, int Length)
{
    char *p = NULL;
    p = (char *)pInfo;
    int clientId = 0, Status = 0;
    if (Length < 10)
        return LEN_SHORT;
    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    if (NULL != (p = strstr(p, "+MQTTPUB:")))
    {
        if (sscanf(p, "+MQTTPUB:%d,%d", &clientId, &Status) > 1)
        {
            if (Status == 1)
            {
                return AT_SUCCESS;
            }
            else
                return AT_ERROR;
        }
        else
        {
            log_warn("sscanf +MQTTSUB failed \r\n");
            return AT_ERROR;
        }
    }
    else if (strstr(pInfo, "ERROR"))
    {
        return AT_ERROR;
    }
    else
    {
        return UNKNOWN;
    }
}

PARSE_AT_RESULT ParseGPSInfoPackage(const char *pInfo, int Length,GPS_INFO * pGpsInfo)
{
    char *p = NULL;
    p = (char *)pInfo;

    if (Length < 100)
        return LEN_SHORT;
    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }
    if (Length <= 0)
        return LEN_SHORT;

    int SectionLen = 0;
    char Section[20] = { 0 };

    uint32_t Year = 0, Month = 0, Day = 0, Hour = 0, Min = 0, Sec = 0,MiniSec=0;
    //GPS data
//    int FreeStack = uxTaskGetStackHighWaterMark(NULL);
//    if(FreeStack<100)
//        log_debug_t("FreeStack in ParseGPSInfoPackage=%d\n", FreeStack); //to do, do not use the scanf, write the parse code by ourselves

    if (0 != (p = strstr(pInfo, "ERROR")))
    {
        return AT_ERROR;
    }
    if (0 != (p = strstr(pInfo, "$GPRMC"))) //SJC GNRMC
    {
        float Latitude = 0, Longtitude = 0;
        int ret = 0;

        memset(Section, 0, sizeof(Section));
        SectionLen = 0;
        float TmpFloat = 0;
        // $GNRMC,030516.054,A,3019.57525,N,12003.33403,E,0.003,0.00,190423,,,A,S*3D
        if ((SectionLen = GetSection(p, Section, sizeof(Section), 1, ",", true)) > 0)
        {
            if (atof_s(Section, 2, &TmpFloat) >= 0)
            {
                Hour = (uint32_t)TmpFloat;
                ret++;
            }

            TmpFloat = 0;
            if (atof_s(Section+2, 2, &TmpFloat) >= 0)
            {
                Min = (uint32_t)TmpFloat;
                ret++;
            }

            TmpFloat = 0;
            if (atof_s(Section + 4, 2, &TmpFloat) >= 0)
            {
                Sec = (uint32_t)TmpFloat;
                ret++;
            }

            TmpFloat = 0;
            if (atof_s(Section + 7, SectionLen-7, &TmpFloat) >= 0)
            {
                MiniSec = (uint32_t)TmpFloat;
                ret++;
            }
        }

        memset(Section, 0, sizeof(Section));
        SectionLen = 0;
        if ((SectionLen = GetSection(p, Section, sizeof(Section), 2, ",", true)) > 0)
        {
            pGpsInfo->status = Section[0];
            ret++;
        }

        if (pGpsInfo->status == 'A')
        {
            int IntPart = 0;
            memset(Section, 0, sizeof(Section));
            SectionLen = 0;
            if ((SectionLen = GetSection(p, Section, sizeof(Section), 3, ",", true)) > 0)
            {
                if (atof_s(Section, SectionLen, &Latitude) >= 0)
                {
                    ret++;
                    IntPart = (int)(Latitude / 100);
                    pGpsInfo->latitude_value = IntPart + (Latitude - (float)(IntPart * 100)) / 60; //todo not accurate, need to check the 1/60000
                }
            }

            memset(Section, 0, sizeof(Section));
            SectionLen = 0;
            if ((SectionLen = GetSection(p, Section, sizeof(Section), 4, ",", true)) > 0)
            {
                pGpsInfo->latitude = Section[0];
                ret++;
            }

            memset(Section, 0, sizeof(Section));
            SectionLen = 0;
            if ((SectionLen = GetSection(p, Section, sizeof(Section), 5, ",", true)) > 0)
            {
                if (atof_s(Section, SectionLen, &Longtitude) >= 0)
                {
                    ret++;
                    IntPart = (int)(Longtitude / 100);
                    pGpsInfo->longtitude_value = IntPart + (Longtitude - (float)(IntPart * 100)) / 60; //todo not accurate, need to check the 1/60000
                }
            }

            memset(Section, 0, sizeof(Section));
            SectionLen = 0;
            if ((SectionLen = GetSection(p, Section, sizeof(Section), 6, ",", true)) > 0)
            {
                pGpsInfo->longtitude = Section[0];
                ret++;
            }

            memset(Section, 0, sizeof(Section));
            SectionLen = 0;
            if ((SectionLen = GetSection(p, Section, sizeof(Section), 7, ",", true)) > 0)
            {
                if (atof_s(Section, SectionLen, &pGpsInfo->speed) >= 0)
                {
                    ret++;
                }
            }

            memset(Section, 0, sizeof(Section));
            SectionLen = 0;
            if ((SectionLen = GetSection(p, Section, sizeof(Section), 8, ",", true)) > 0)
            {
                if (atof_s(Section, SectionLen, &pGpsInfo->azimuth_angle) >= 0)
                {
                    ret++;
                }
            }

            memset(Section, 0, sizeof(Section));
            SectionLen = 0;
            if ((SectionLen = GetSection(p, Section, sizeof(Section), 9, ",", true)) > 0)
            {
                if (atof_s(Section, 2, &TmpFloat) >= 0)
                {
                    Day = (uint32_t)TmpFloat;
                    ret++;
                }

                TmpFloat = 0;
                if (atof_s(Section + 2, 2, &TmpFloat) >= 0)
                {
                    Month = (uint32_t)TmpFloat;
                    ret++;
                }

                TmpFloat = 0;
                if (atof_s(Section + 4, 2, &TmpFloat) >= 0)
                {
                    Year = (uint32_t)TmpFloat;
                    ret++;
                }
            }

            pGpsInfo->date.Year = 2000 + Year;
            pGpsInfo->date.Month = Month;
            pGpsInfo->date.Day = Day;
            pGpsInfo->date.Hour = Hour;
            pGpsInfo->date.Min = Min;
            pGpsInfo->date.Sec = Sec;
            pGpsInfo->ms = MiniSec;

            if (ret == 14)
            {
                pGpsInfo->GPSErr = GPS_NO_ERR;
                pGpsInfo->GPSState = GPS_NORMAL;
            }
            else if (ret >= 5) //partitially fail
            {
                pGpsInfo->GPSErr = GPS_QUERY_WRONG_DATE;
                pGpsInfo->GPSState = GPS_NORMAL;
            }
            else
            {
                pGpsInfo->GPSErr = GPS_QUERY_WRONG_DATE;
                pGpsInfo->GPSState = GPS_FAIL;
            }
        }
        else if (pGpsInfo->status == 'V')
        {
            log_debug("================GPS data is invalid==================\r\n");
            pGpsInfo->GPSErr = GPS_QUERY_FAIL_BAD_SIGNAL;
            pGpsInfo->GPSState = GPS_FAIL;
        }
        else
        {
            log_debug("================GPS data is invalid==================\r\n");
            pGpsInfo->GPSErr = GPS_QUERY_WRONG_AT_FORMAT;
            pGpsInfo->GPSState = GPS_FAIL;
        }
    }
#if 0
    log_debug_t("UTCtime: [%d:%d:%d %d-%d-%d]", pGpsInfo->date.Hour, pGpsInfo->date.Min, pGpsInfo->date.Sec, pGpsInfo->date.Year, pGpsInfo->date.Month, pGpsInfo->date.Day);
    log_debug_t("status VA:[%c], latitude:[%f], SN:[%c],longtitude:[%f],EW:[%c]\r\n", pGpsInfo->status, pGpsInfo->latitude_value, pGpsInfo->latitude, pGpsInfo->longtitude_value, pGpsInfo->longtitude);
#endif

//    int FreeStack2 = uxTaskGetStackHighWaterMark(NULL);
    /*if (FreeStack - FreeStack2 > 10)
        vTaskDelay(10000);*/

    if (0 != (p = strstr(pInfo, "$GPGGA"))) // SJC GNGGA
    {
        float StarNum = -1;
        float Height = -1;
        //get the avaiable satellite number
        //$GNGGA, 032508.000, 3412.479757, N, 10849.782250, E, 1, 13, 2.446, 454.376, M, 0, M, , *64

        if ((SectionLen = GetSection(p, Section,sizeof(Section),7,",", true)) > 0)
        {
            if (atof_s(Section, SectionLen, &StarNum) >= 0)
            {
                pGpsInfo->StarNum = (int)StarNum;
            }
        }
        memset(Section, 0, sizeof(Section));
        SectionLen = 0;
        if ((SectionLen = GetSection(p, Section, sizeof(Section), 9, ",", true)) > 0)
        {
            if (atof_s(Section, SectionLen, &Height) >= 0)
            {

            }
        }
    }

    return AT_SUCCESS;
}


PARSE_AT_RESULT ParseCPINPackage(const char *pInfo, int Length)
{
    char buff[16] = {0};
    char *p = NULL;
    p = (char *)pInfo;
    if (Length < 12)
    {
        return LEN_SHORT;
    }

    while ((*p == '\r' || *p == '\n') && Length > 0)
    {
        p++;
        Length--;
    }


    if (Length <= 0)
    {
        return LEN_SHORT;
    }

    if (0 != (p = strstr(pInfo, "+CPIN:")))
    {

        if (sscanf(p, "+CPIN: %s", buff) == 0)
        {
            log_warn("sscanf + CPIN failed!\n");
            return AT_ERROR;
        }

        log_warn("[ParseCPINPackage]AT+CPIN=%s\n", buff);

        if (0 != (p = strstr(buff, "READY")))
        {
            gLteCurrentState.bSimReady = true;
        }
        else
        {
            gLteCurrentState.bSimReady = false;
        }

        return AT_SUCCESS;
    }
    else
    {
        return AT_ERROR;
    }
}


int HandleMqttMsg(uint8_t* pBuf,int BufLen)
{
    static uint8_t Payload[200] = { 0 };
    uint32_t PayloadLen = 0;
    int Cmd = ParsePackage(pBuf, BufLen, Payload, sizeof(Payload),&PayloadLen);
    if (Cmd < 0)
    {
        return Cmd;
    }
    static uint32_t RmoteCtrlOpenCount = 0;
    log_info_t("=====================================================Received CMD=%d~~~~~~~~~~~~~~\n", Cmd);
    switch (Cmd)
    {
    case SERVER_CMD_LOGIN:
        ParseLoginAckPackage(Payload, PayloadLen);
        break;
    case SERVER_CMD_REGISTER:
        ParseRegisterAckPackage(Payload, PayloadLen);
        break;
    case SERVER_CMD_LOCATION:
        break;
    case SERVER_CMD_HB:
        break;
    case SERVER_CMD_REMOTE_CONTROL:
        log_info_t("\r\n\r\n===========%d Times=============================================RemoteControl CMD=%d~~~~~~~~~~~~~~\r\n\r\n", RmoteCtrlOpenCount++, Payload[0]);
        ParseRemoteControlCmd(Payload, PayloadLen);
        break;
    case SERVER_CMD_PLAY_PROMPT:
        ParseRemotePlayPromptCmd(Payload, PayloadLen);
        break;
    case SERVER_CMD_SET:
        ParseRemoteSetPackage(Payload, PayloadLen);
        break;

    case SERVER_CMD_OTA:
        log_error("HandleMqttMsg> SERVER_CMD_OTA.\r\n");
        ParseOtaCmd(Payload, PayloadLen);//todo, pass the ftp url and port and target bin file path in
        break;
    default:
        break;
    }
    log_info_t("=====================================================exit HandleMqttMsg CMD=%d~~~~~~~~~~~~~~\n", Cmd);
    return 0;
}
