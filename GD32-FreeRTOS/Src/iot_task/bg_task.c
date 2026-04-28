/**
 * @file bg_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "hal_dr_wtd.h"
#include "..\iot_app\app_common.h"
#include "lte_task.h"
#include "co_debug.h"
#include "boot_flash.h"
#include "..\iot_app\app_sm.h"
#include "..\iot_driver\interface_driver.h"
#include "..\iot_protocol\modbus_protocol.h"
#include "..\iot_protocol\santroll_protocol.h"
#include "..\iot_task\rs485_task.h"
#include "bg_task.h"
#include "..\iot_app\app_mqtt.h"
#include "..\iot_driver\bsp_dr_io_control.h"
#include "..\iot_app\app_ota.h"

#define FTP_MCU_BIN_A       "\"ftpA.bin\""
#define FTP_MCU_BIN_B       "\"ftpB.bin\""

#define FTP_MCU_PKG_SIZE    32


TaskHandle_t        BGTaskHandle;
TaskHandle_t        VehicleTaskHandle;
TaskHandle_t        OtaTaskHandle;

dma_idx             lte_dma_index;
OTA_Info            gOtaStat = {OTA_STATE_UNKNOWN, 0, 0, 0};

extern LTE_STATE    gLteCurrentState;
extern IOT_Info     gIOTInfo;
extern MC_INFO      gMCInfo;
extern uint8_t      g_wheel_status;
extern char         ftp_cmd_str[128];
extern char         RecvATString[RESPONSE_LEN_NO_GPS];
extern RGU_STATE    rgu_state;
extern OTA_PARAM    gOTAParam;
extern uint8_t   gbInFindingReport;
extern void ota_prepare(void);

int UpdateSystemTime()
{
    char * pRecvBuf = NULL;
    static char RecvATString[50] = { 0 };
    int RecvLen = sizeof(RecvATString);
    memset(RecvATString, 0, sizeof(RecvATString));

    pRecvBuf = SendRecvATCmd("AT+CCLK?\r\n", CCLK, AT_QUERY, RecvATString, &RecvLen, 22, AT_RECV_TIMEOUT);
    if (pRecvBuf != NULL && RecvLen != -1)
    {
        if (ParseCCLKPackage(RecvATString, RecvLen) == AT_SUCCESS)
        {
            uint32_t RTCTime = rtc_time_get();
            if (IsTimeValid(gLteCurrentState.SystemTimeUnix))
            {
                if ((RTCTime - gLteCurrentState.SystemTimeUnix) > 5 || (gLteCurrentState.SystemTimeUnix -RTCTime) > 5)
                {
                    SetSystemTime(gLteCurrentState.SystemTimeUnix);
                    log_debug_t("UpdateSystemTime,RTC=%d, gLteCurrentState.SystemTimeUnix=%d\n", RTCTime, gLteCurrentState.SystemTimeUnix);
                }
                return 0;
            }
            else
            {
                log_warn("Invalid Time in UpdateSystemTime,RTC=%d, gLteCurrentState.SystemTimeUnix=%d\n", RTCTime, gLteCurrentState.SystemTimeUnix);
                return -2;
            }
        }
        else
        {
            log_warn("ParseCCLKPackage failed\n");
            return -3;
        }
    }
    else
    {
        return -1;
    }
}

extern void lsm6d_init(void);


/**
 * @brief background task
 *
 * @param argument
 */
void Task_BG(void *argument)
{
    //if (ADDRESS_APP_A == SCB->VTOR)
    //{
    //    log_debug("---->APP A 5000 SCB->VTOR[0X%08X]\r\n", SCB->VTOR);
    //    timeout = 5000;
    //}
    //else
    //{
    //    log_debug("---->APP B 2000 SCB->VTOR[0X%08X]\r\n", SCB->VTOR);
    //    timeout = 2000;
    //}


    int UpdateTimeInterval = 500; //500s
    int UpdateTimeCount = 500, TimeCountHB=0; //do not wait for 500s at the beginning of boot up
    while (1 /* condition */)
    {
        gTaskAliveMonitor.BgTaskCount++;
        /* code */
        if (gLteCurrentState.LteState > ASSIGN_IP )
        {
            if (UpdateTimeCount++ > UpdateTimeInterval|| gLteCurrentState.SystemTimeUnix==0)
            {
                UpdateSystemTime();
                UpdateTimeCount = 0;
            }
        }
        uint16_t HBReportInterval = 5;
        if (gIOTInfo.IotState == DEVICE_STATE_UNLOCK )
        {
            HBReportInterval = 20;// sjc gIOTInfo.UnLockHeatBeatInterval;
        }
        else if (gIOTInfo.IotState == DEVICE_STATE_LOCK || (gIOTInfo.IotState == DEVICE_STATE_UNLOCK_POWER_OFF))
        {
            HBReportInterval = 20;// sjc gIOTInfo.LockHeatBeatInterval;
        }
        if (gLteCurrentState.LteState >= /*SERVER_LOGIN*/SERVER_CONNECTED && 
            TimeCountHB++ > HBReportInterval)
        {
            if(rgu_state != OTA_PROCESS)
            {
                MQTTReportHB(); // heartbeat
                TimeCountHB = 0;
							  
							  TriggerGPSReport();  //sjc
            }
            else
            {
                log_debug_t("OTA process, skip HB\r\n");
            }
        }
        //log_debug_t("LTE state=%d , TimeCount=%d, interval=%d, rgu=%d \r\n", gLteCurrentState.LteState, TimeCountHB, gIOTInfo.HeatBeatInterval, rgu_state);
        // xQueueSend( modemQueueHandle, ( void* )&lte_dma_index, NULL );
        vTaskDelay(1000);
    }
}

int LockVehicle()
{
    //1. Send 485 cmd to ECU
    //2. disable ACC
    //3. enable wheel detection
    hal_acc_en(OFF);

		if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
		{
				//do nothing, just set acc to low
		}
		else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
    {
        //do nothing, just set acc to low
    }
    else if (gIOTInfo.ViechleModel == VIECHLE_C5)
    {
        //do nothing, just set acc to low
    }

    gIOTInfo.IotState = DEVICE_STATE_LOCK;
    SaveIOTConfig(&gIOTInfo);

    log_debug_t("~~~~~~~~~~~Lock Vehicle~~~~~~~~~~~~~~\r\n");
    return 0;
}

int UnLockVehicle()
{
    hal_acc_en(ON);
    vTaskDelay(200);
		if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
		{
        static uint8_t UnlockCmd[35] = { 0 };
        uint8_t CmdLen = ComposeSwitchMotorLock_Daxiang(UnlockCmd, 0);
        HALRS485Send((char*)UnlockCmd, CmdLen);
		}
		else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
    {
        static uint8_t UnlockCmd[10] = { 0 };
        uint8_t CmdLen = ComposeSwitchMotorLock(UnlockCmd, 0);
        HALRS485Send((char*)UnlockCmd, CmdLen);
    }
    else if (gIOTInfo.ViechleModel == VIECHLE_C5)
    {
        LockMotorC5(false);
    }

    //DisableWheelDetection();
    gIOTInfo.IotState = DEVICE_STATE_UNLOCK;
    SaveIOTConfig(&gIOTInfo);

    log_debug_t("~~~~~~~~~~~UnLock Vehicle~~~~~~~~~~~~~~\r\n");
    return 0;
}
int CheckMovement()
{
    static uint8_t MCCmd[10] = { 0 };
    uint8_t CmdLen = 0;
		if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
		{   
        memset(MCCmd, 0, sizeof(MCCmd));
        CmdLen = ComposeGetMCInfo_Daxiang(MCCmd);
        HALRS485Send((char*)MCCmd, CmdLen);
		}
		else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
    {
        memset(MCCmd, 0, sizeof(MCCmd));
        CmdLen = ComposeGetMCInfo(MCCmd);
        HALRS485Send((char*)MCCmd, CmdLen);
    }
    else if (gIOTInfo.ViechleModel == VIECHLE_C5)
    {
        QuerySpeedC5();
    }

    //log_debug("g_wheel_status=%d,Speed=%d\r\n", g_wheel_status, gMCInfo.Speed );
    if (gMCInfo.Speed  > 30 || g_wheel_status == E_WHEEL_RUNNING)
    {
        //log_debug("CheckMovement true\n");
        return 1;
    }
    else
    {
        //log_debug("CheckMovement false\n");
        return 0;
    }
}

int LockCheck()
{
    if (CheckMovement()) 
    {
        return 0;
    }

    return 1;
}

int UnLockCheck()
{
    if (gIOTInfo.Warning != 0)
    {
        return 1;
    }

    s_adc_value AdcValue;
    get_voltage(&AdcValue);

    if (AdcValue.big_Bat < MAIN_BAT_PROTECTION_LOW_VOL)
    {
        return 1;
    }

    return 1;
}

bool CheckIllegalMovement()
{
    static uint8_t TempCmd[35] = { 0 };
    static uint32_t LastTimeTicket = 0;
    //static bool bWheelLocked = false;
    
    uint8_t CmdLen = 0;

    if (CheckMovement()) //to do add 6D trigger
    {
        if (!gMCInfo.bWheelLock)
        {
            hal_acc_en(ON);

            vTaskDelay(pdMS_TO_TICKS(100));
            log_debug("~~~~~~~Illegal movement detected,lock the motor!!!~~~~~~~~~\r\n");
						if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
						{
                int i;
                for (i = 0; i < 5; i++)
                {
                    memset(TempCmd, 0, sizeof(TempCmd));
                    CmdLen = ComposeSwitchMotorLock_Daxiang(TempCmd, 1);
                    HALRS485Send((char*)TempCmd, CmdLen);

                    vTaskDelay(pdMS_TO_TICKS(100));
                }
						}
						else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
            {
                int i;
                for (i = 0; i < 5; i++)
                {
                    memset(TempCmd, 0, sizeof(TempCmd));
                    CmdLen = ComposeSwitchMotorLock(TempCmd, 1);
                    HALRS485Send((char*)TempCmd, CmdLen);

                    vTaskDelay(pdMS_TO_TICKS(100));
                }
            }
            else if (gIOTInfo.ViechleModel == VIECHLE_C5)
            {
                LockMotorC5(true);
            }
            gMCInfo.bWheelLock = 1;
        }

        if (TRUE == BeTimeOutMN(LastTimeTicket, ALERT_INTERVAL_MS))
        {
            PlayVoiceTTS("车辆非法移动", 1);

            //report to server
            QueryGPSInfo();
            MQTTSendAlarm(ALARM_TYPE_WHEEL);
            LastTimeTicket = (uint32_t)xTaskGetTickCount();
        }

        return true;
    }
    else
    {
        if (gMCInfo.bWheelLock)
        {
					  if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
						{
                int i;
                for (i = 0; i < 5; i++)
                {
                    memset(TempCmd, 0, sizeof(TempCmd));
                    CmdLen = ComposeSwitchMotorLock_Daxiang(TempCmd, 0);
                    HALRS485Send((char*)TempCmd, CmdLen);

                    vTaskDelay(pdMS_TO_TICKS(100));
                }	
						}
						else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
            {
                int i;
                for (i = 0; i < 5; i++)
                {
                    memset(TempCmd, 0, sizeof(TempCmd));
                    CmdLen = ComposeSwitchMotorLock(TempCmd, 0);
                    HALRS485Send((char*)TempCmd, CmdLen);

                    vTaskDelay(pdMS_TO_TICKS(100));
                }
            }
            else if (gIOTInfo.ViechleModel == VIECHLE_C5)
            {
                LockMotorC5(false);
            }

            hal_acc_en(OFF);
            gMCInfo.bWheelLock = 0;
        }

        return false;
    }
}

/**
 * @brief background task
 *
 * @param argument
 */
void VEHICLE_STATE_MACHINE_TASK(void *argument)
{
    static uint8_t MCCmd[10] = { 0 };
    uint8_t CmdLen = 0;
    uint32_t LastWarning = gIOTInfo.Warning;

    //--SensorInit();
	  gbInFindingReport=0;
    wheel_init();
		if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
		{
        // CmdLen = ComposeConfigIOTDetection_Daxiang(MCCmd, 0); //关闭联动，不需要IOT控制器也可以工作
        // HALRS485Send((char*)MCCmd, CmdLen);
		}
		else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
    {
        CmdLen = ComposeConfigIOTDetection(MCCmd, 0); //关闭联动，不需要IOT控制器也可以工作
        HALRS485Send((char*)MCCmd, CmdLen);
    }
    
    while (1 /* condition */)
    {
        gTaskAliveMonitor.VechicleStateTaskCount++;
        if(rgu_state == OTA_PROCESS)
        {
            vTaskDelay(1000);
            continue;
        }

        switch (gIOTInfo.IotState)
        {
        case DEVICE_STATE_UNLOCK:
					  if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG) 
						{
                memset(MCCmd, 0, sizeof(MCCmd));
                CmdLen = ComposeGetMCInfo_Daxiang(MCCmd);
                HALRS485Send((char*)MCCmd, CmdLen);									
						}
						else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
            {
                memset(MCCmd, 0, sizeof(MCCmd));
                CmdLen = ComposeGetMCInfo(MCCmd);
                HALRS485Send((char*)MCCmd, CmdLen);
            }
            else if (gIOTInfo.ViechleModel == VIECHLE_C5)
            {
                QuerySpeedC5();
            }
            break;
        case DEVICE_STATE_LOCK:
            CheckIllegalMovement();
            break;

        case DEVICE_STATE_FORCE_UNLOCK2LOCK:
            hal_acc_en(OFF);
            if (LockCheck())
            {
                LockVehicle();
                PlayVoiceTTS("车辆已上锁，欢迎再次使用", 1);
            }
            break;

        case DEVICE_STATE_FORCE_LOCK2UNLOCK:
            UnLockVehicle();
            PlayVoiceTTS("车辆已解锁，祝您骑行愉快", 1);
            break;

        case DEVICE_STATE_UNLOCK2LOCK:
            //check if user is riding
            if (LockCheck())
            {
                LockVehicle();
                PlayVoiceTTS("车辆已上锁，欢迎再次使用", 1);
            }
            break;

        case DEVICE_STATE_LOCK2UNLOCK:
            //check if device is malfunction, low battery
            if (UnLockCheck())
            {
                UnLockVehicle();
                PlayVoiceTTS("开锁成功，禁止多人骑行，行车请勿使用手机", 1);
            }
            break;

        case DEVICE_STATE_UNLOCK2LOCK_TEMP:
            //check if user is riding
            if (LockCheck())
            {
                LockVehicle();
                PlayVoiceTTS("临时锁车成功", 1);
            }
            break;

        case DEVICE_STATE_LOCK2UNLOCK_TEMP:
            //check if device is malfunction, low battery
            if (UnLockCheck())
            {
                UnLockVehicle();
                PlayVoiceTTS("临时锁车已解除，可以正常骑行", 1);
            }
            break;
        case DEVICE_STATE_UNLOCK_POWER_OFF:
            {
               if(!gbInFindingReport)
                hal_acc_en(OFF);
                //DisableWheelDetection();
            }
            break;
        default:
            break;
        }
      
        s_adc_value AdcValue;
        get_voltage(&AdcValue);

        if (AdcValue.small_Bat < BACKUP_BAT_PROTECTION_LOW_VOL)
        {
            if (!RetrieveBit(gIOTInfo.Warning, DEVICE_WARNING_LOW_BACKUP_BAT))
            {
                gIOTInfo.Warning |= 1 << DEVICE_WARNING_LOW_BACKUP_BAT;
                MQTTSendAlarm(ALARM_TYPE_LOW_BACKUP_BAT);
                log_warn("Backup Battery low %f\r\n", AdcValue.small_Bat);
            }
        }
        else
        {
            if (RetrieveBit(gIOTInfo.Warning, DEVICE_WARNING_LOW_BACKUP_BAT))
                log_debug_t("Backup Battery recover %f\r\n", AdcValue.small_Bat);

            gIOTInfo.Warning &= ~(1 << DEVICE_WARNING_LOW_BACKUP_BAT);
        }

        if (AdcValue.big_Bat < MAIN_BAT_PROTECTION_LOW_VOL)
        {
            gIOTInfo.Warning |= 1 << DEVICE_WARNING_LOW_BAT;
            //log_warn("Main Battery low %f\r\n", AdcValue.big_Bat);
        }
        else
        {
            if (RetrieveBit(gIOTInfo.Warning, DEVICE_WARNING_LOW_BAT))
                log_info_t("main Battery recover %f\r\n", AdcValue.big_Bat);

            gIOTInfo.Warning &= ~(1 << DEVICE_WARNING_LOW_BAT);
        }

        int Temp = GetBackupBatTemp();
        if (Temp < BACKUP_BAT_PROTECTION_LOW_TEMP || Temp > BACKUP_BAT_PROTECTION_HIGH_TEMP)
        {
            gIOTInfo.Warning |= 1 << DEVICE_WARNING_TEMP_BACKUP_BAT;
            log_debug_t("Backup Battery temp warning %d\r\n", Temp);
        }
        else
        {
            if (RetrieveBit(gIOTInfo.Warning, DEVICE_WARNING_TEMP_BACKUP_BAT))
                log_debug_t("Backup Battery temperature recover %f\r\n", Temp);

            gIOTInfo.Warning &= ~(1 << DEVICE_WARNING_TEMP_BACKUP_BAT);
        }

        if (GetLockSwitchState(1) == 1)
        {
            gIOTInfo.BatLockState = BAT_LOCK;
        }
        else
        {
            gIOTInfo.BatLockState = BAT_UNLOCK;
        }

#if 0
        int rc = hal_lsm6d_actual_data();
        if (rc)
        {
            if (!RetrieveBit(gIOTInfo.Warning, DEVICE_WARNING_FALLEN))
            {
                PlayVoiceTTS("车倒啦，快把我扶起来", 1);
                gIOTInfo.Warning |= 1 << DEVICE_WARNING_FALLEN;
                MQTTSendAlarm(ALARM_TYPE_FALLEN);
                log_debug_t("Scooter Fallen down\r\n");
            }
        }
        else
        {
            if (RetrieveBit(gIOTInfo.Warning, DEVICE_WARNING_FALLEN))
            {
                MQTTSendAlarm(ALARM_TYPE_FALLEN_RECOVER);
                gIOTInfo.Warning &= ~(1 << DEVICE_WARNING_FALLEN);
                log_debug_t("Scooter recovered from falling\r\n");
            }            
        }
#endif

        if (gIOTInfo.Warning != LastWarning)
        {
            MQTTSendAlarm(ALARM_TYPE_MALFUNCTION);
            LastWarning = gIOTInfo.Warning;
        }

        vTaskDelay(500);
    }
}


void OTA_STATE_MACHINE_TASK(void *argument)
{
    int RecvLen, Retry = 0;
    char *pRecvBuf = NULL;
    static char RecvATString[100]={0};

    while (true)
    {
        gTaskAliveMonitor.OTATaskCount++;

        switch (gOtaStat.OtaState)
        {
            case OTA_STATE_FTPOPEN:
            {
                char fn[32] = {0};
                memset(ftp_cmd_str, 0, sizeof(ftp_cmd_str));

                // GET MCU.bin
                // 需要区分AB镜像

                if(strlen(gOTAParam.FileName) == 0)
                {
                    if (ADDRESS_APP_A == SCB->VTOR)
                    {
                        sprintf(ftp_cmd_str, "AT+FTPGET=%s\r\n", FTP_MCU_BIN_B);
                        log_info_t("[OTA_STATE]DOWNLOAD(B)cmd=%s\r\n", ftp_cmd_str);
                    }
                    else if (ADDRESS_APP_B == SCB->VTOR)
                    {
                        sprintf(ftp_cmd_str, "AT+FTPGET=%s\r\n", FTP_MCU_BIN_A);
                        log_info_t("[OTA_STATE]DOWNLOAD(A)cmd=%s\r\n", ftp_cmd_str);
                    }
                    else
                    {
                        log_info_t("[OTA_STATE]unknow vtor=0x%x\r\n", SCB->VTOR);
                    }
                }
                else
                {
                    if (ADDRESS_APP_A == SCB->VTOR)
                    {
                        sprintf(fn, "\"%s-B.bin\"", gOTAParam.FileName);
                        sprintf(ftp_cmd_str, "AT+FTPGET=%s\r\n", fn);

                        log_info_t("[OTA_STATE]DOWNLOAD(B)cmd=%s\r\n", ftp_cmd_str);
                    }
                    else if (ADDRESS_APP_B == SCB->VTOR)
                    {
                        sprintf(fn, "\"%s-A.bin\"", gOTAParam.FileName);
                        sprintf(ftp_cmd_str, "AT+FTPGET=%s\r\n", fn);

                        log_info_t("[OTA_STATE]DOWNLOAD(A)cmd=%s\r\n", ftp_cmd_str);
                    }
                    else
                    {
                        log_info_t("[OTA_STATE]unknow vtor=0x%x\r\n", SCB->VTOR);
                    }
                }

                log_debug_t("[OTA_STATE]----->send FTPGET.rgu=%d cnt=%d try=%d\r\n", rgu_state, gOtaStat.Count, Retry);
#if 0
                SendATCmd(ftp_cmd_str, true, FTPGET, AT_SET);
#else
                RecvLen = sizeof(RecvATString);
                memset(RecvATString, 0, sizeof(RecvATString));

                pRecvBuf = SendRecvATCmd(ftp_cmd_str, FTPGET, AT_SET, RecvATString, &RecvLen, 8, 1000);
                if (pRecvBuf != NULL && RecvLen != -1)
                {
                    if (ParseOKPackage(RecvATString, RecvLen) == AT_SUCCESS)
                    {
                    }
                    else
                    {
                        log_debug_t("[OTA-%d-FTPGET][%d/%d]\r\n", gOtaStat.AtStat, gOtaStat.Count, Retry);
                        vTaskDelay(pdMS_TO_TICKS(500));
                    }
                }
#endif
            }
            break;
            case OTA_STATE_FTPGET:
            {
                memset(ftp_cmd_str, 0, sizeof(ftp_cmd_str));

                ota_prepare();
                vTaskDelay(2000);

                sprintf(ftp_cmd_str, "AT+FTPRECV?\r\n");
                log_debug_t("[OTA_STATE]----->send FTPRECV?.\r\n");
#if 0
                SendATCmd(ftp_cmd_str, true, FTPRECV1, AT_SET);
#else
                RecvLen = sizeof(RecvATString);
                memset(RecvATString, 0, sizeof(RecvATString));

                pRecvBuf = SendRecvATCmd(ftp_cmd_str, FTPRECV1, AT_SET, RecvATString, &RecvLen, 8, 1000);
                if (pRecvBuf != NULL && RecvLen != -1)
                {
                    if (ParseOKPackage(RecvATString, RecvLen) == AT_SUCCESS)
                    {
                    }
                    else
                    {
                        vTaskDelay(pdMS_TO_TICKS(500));
                    }
                }
#endif
            }
            break;
            case OTA_STATE_FTPRCV:
                memset(ftp_cmd_str, 0, sizeof(ftp_cmd_str));
                sprintf(ftp_cmd_str, "AT+FTPRECV=%d\r\n", FTP_MCU_PKG_SIZE);

                //log_debug_t("[OTA_STATE]----->send FTPRECV data.\r\n");
#if 1
                SendATCmd(ftp_cmd_str, true, FTPRECV2, AT_SET);
                gOtaStat.OtaState = OTA_STATE_FTPTRAN;
#else
                RecvLen = sizeof(RecvATString);
                memset(RecvATString, 0, sizeof(RecvATString));

                pRecvBuf = SendRecvATCmd(ftp_cmd_str, FTPRECV2, AT_SET, RecvATString, &RecvLen, 8, 1000);
                if (pRecvBuf != NULL && RecvLen != -1)
                {
                    if (ParseOKPackage(RecvATString, RecvLen) == AT_SUCCESS)
                    {
                        gOtaStat.OtaState = OTA_STATE_FTPTRAN;
                    }
                    else
                    {
                        log_debug_t("[OTA_STATE]ParseOKPackage: failed!\r\n");
                        vTaskDelay(pdMS_TO_TICKS(500));
                    }
                }
#endif
            break;

            case OTA_STATE_FTPTRAN:
                //log_debug_t("[OTA_STATE] OTA_STATE_FTPTRAN\r\n");
                vTaskDelay(pdMS_TO_TICKS(50));
            break;

            case OTA_STATE_FTPEOF:
                memset(ftp_cmd_str, 0, sizeof(ftp_cmd_str));
                strncpy(ftp_cmd_str, "AT+FTPCLOSE\r\n", FTP_MCU_PKG_SIZE);

                log_debug_t("[OTA_STATE]----->send FTPCLOSE data.\r\n");
#if 0
                SendATCmd(ftp_cmd_str, true, FTPRECV2, AT_SET);
#else
                RecvLen = sizeof(RecvATString);
                memset(RecvATString, 0, sizeof(RecvATString));

                pRecvBuf = SendRecvATCmd(ftp_cmd_str, FTPRECV2, AT_SET, RecvATString, &RecvLen, 8, 1000);
                if (pRecvBuf != NULL && RecvLen != -1)
                {
                    if (ParseOKPackage(RecvATString, RecvLen) == AT_SUCCESS)
                    {
                    }
                    else
                    {
                        vTaskDelay(pdMS_TO_TICKS(500));
                    }
                }
#endif
            break;
            case OTA_STATE_FTPCLOSE:
                log_debug_t("[OTA_STATE]reboot!\r\n");
                ota_reboot();
            break;
            default:
                //log_debug_t("[OTA_STATE]unknow[%d]\r\n", gOtaStat.OtaState);
                //vTaskDelay(1000);
            break;
        }


        gOtaStat.Count ++;

        if(rgu_state == OTA_PROCESS)
        {
            if(gOtaStat.OtaState == OTA_STATE_FTPOPEN || gOtaStat.OtaState == OTA_STATE_FTPGET)
            {
                if(gOtaStat.Count > 10)
                {
                    gOtaStat.Count = 0;
                    log_debug_t("[OTA_STATE]ota=%d timeout! [%d/%d]\r\n", gOtaStat.OtaState, gOtaStat.Count, Retry);

                    Retry++;
                }
            }
            else
            {
                if(gOtaStat.Count > 320)
                {
                    gOtaStat.Count = 0;
                    log_debug_t("[OTA_STATE]ota=%d timeout! [%d/%d]\r\n", gOtaStat.OtaState, gOtaStat.Count, Retry);

                    Retry++;
                }
            }

            if(Retry > 3)
            {
                log_debug_t("[OTA_STATE]Retry>3 reboot!\r\n");
                ota_reboot();
            }
        }

        //log_debug_t("[OTA%d][%d/%d]\r\n", gOtaStat.AtStat, gOtaStat.Count, Retry);
        vTaskDelay(20);
    }
}

