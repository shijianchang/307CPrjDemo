/**
 * @file lte_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "lte_task.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>

#include "..\utils\co_debug.h"
#include "..\utils\c_defs.h"
#include "..\iot_app\app_sm.h"
#include "..\iot_app\app_common.h"
#include "..\iot_driver\hal_dr_io_control.h"
#include "..\iot_protocol\mqtt_protocol.h"
#include "..\iot_driver\interface_driver.h"
#include "..\ota_mode\config_op.h"
// AT+CGMI?
// +CGMI: "Fibocom Wireless Inc."


char RecvATString[RESPONSE_LEN_NO_GPS] = { 0 }; //can only be used by LTE_STATE_MACHINE_TASK

int Retry=0;

LTE_STATE gLteCurrentState;
IOT_Info gIOTInfo;

extern MQTT_STATE gMQTTInfo;
extern uint8_t gRebootCount;
TaskHandle_t LTE_STATE_MACHINE_TaskHandle;



/**
 * @brief  处理lte 工作状态
 *
 * @param argument
 */
void LTE_STATE_MACHINE_TASK(void *argument)
{
    //BaseType_t xReturn = pdTRUE;
    char* pRecvBuf = NULL;
    int RecvLen = 0;
    static char Cmd[50] = { 0 };
    AbnormalRebootDetection();
    ///when boot up, trigger lock/unlock actions according to the saved state
    if (gIOTInfo.IotState == DEVICE_STATE_UNLOCK)
    {
        gIOTInfo.IotState = DEVICE_STATE_LOCK2UNLOCK;
    }
    else if (gIOTInfo.IotState == DEVICE_STATE_LOCK)
    {
        gIOTInfo.IotState = DEVICE_STATE_UNLOCK2LOCK;
    }
    /*if(gIOTInfo.IotState == DEVICE_STATE_LOCK)
    {
        EnableWheelDetection();
    }
    else
    {
        DisableWheelDetection();
    }*/

    int Retry = 1,TotalRetry=0;

    hal_lte_reset();
    vTaskDelay(pdMS_TO_TICKS(500));

    while (1)
    {
        gTaskAliveMonitor.LteStateTaskCount++;
        if(rgu_state == OTA_PROCESS)
        {
            vTaskDelay(1000);
            continue;
        }

        switch (gLteCurrentState.LteState)
        {
        case START:
            if (Retry++ % 50 == 0) //10
            {
                gLteCurrentState.LteState = BOOT_UP;
                Retry = 1;
            }
            break;
        case BOOT_UP:
            if (TotalRetry++ > 100)
            {
                TotalRetry = 1;
                RebootSystem(1);
            }

            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            pRecvBuf = SendRecvATCmd("AT\r\n", AT, AT_SET, RecvATString, &RecvLen,9, 1000);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseOKPackage(RecvATString, RecvLen) == AT_SUCCESS)
                {
                    TotalRetry += Retry - 1;
                    Retry = 1; //clear retry before go to next step
                    gLteCurrentState.LteState = READ_SIM_ID;
                }
                else
                    vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
            }

            log_debug_t("BOOT_UP, retried %d times  ..........\r\n", Retry);
            if (Retry++ % 10 == 0)
            {

                s_adc_value AdcValue;
                get_voltage(&AdcValue);
                if (AdcValue.small_Bat > BACKUP_BAT_PROTECTION_LOW_VOL)
                {
                    if (Retry > 100)
                        RebootSystem(2);

                    hal_lte_reset();
                    //no need to reset retry times
                    vTaskDelay(pdMS_TO_TICKS(500));
                }
                else
                {
                    Retry = 1;
                }
            }
            break;

        case READ_SIM_ID:
            if (Retry++ > 10)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step

                gLteCurrentState.LteState = BOOT_UP;

                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }

            log_debug_t("READ_SIM_ID, retried %d times  ..........\r\n", Retry - 1);

            //1. AT+CPIN? Check SIM card
            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            pRecvBuf = SendRecvATCmd("AT+CPIN?\r\n", CPIN, AT_QUERY, RecvATString, &RecvLen,19, AT_RECV_TIMEOUT);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParsePackageCommon(RecvATString, RecvLen, "+CPIN: READY\r\n", 10) != AT_SUCCESS)
                {
                    if (!gLteCurrentState.bSimReady)
                    {
                        vTaskDelay(pdMS_TO_TICKS(500));//delay to retry,do not fall back to bootup state,keep trying
                        break;
                    }
                }
                else
                {
                    gLteCurrentState.bSimReady = true;
                }
            }
            else
            {
                //timeout
                break;
            }

            //2. AT+CCID?
            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            pRecvBuf = SendRecvATCmd("AT+CCID?\r\n", CCID, AT_QUERY, RecvATString, &RecvLen, 35,1000);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseCCIDPackage(RecvATString, RecvLen) != AT_SUCCESS)
                {

                    if (strlen(gLteCurrentState.CCID) <= 0)
                    {
                        vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                        break;
                    }
                }
            }
            else
            {
                //timeout, not need additional delay
                break;
            }

            //3. AT+CGSN?  read IMEI
            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            pRecvBuf = SendRecvATCmd("AT+CGSN?\r\n", CGSN, AT_QUERY, RecvATString, &RecvLen,22, 1000);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseCGSNPackage(RecvATString, RecvLen) != AT_SUCCESS)
                {
                    if (strlen(gLteCurrentState.IMEI) <= 0)
                    {
                        vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                        break;
                    }
                }
            }
            else
            {
                //timeout
                break;
            }

            TotalRetry += Retry - 1;
            Retry = 1;                                  //clear retry before go to next step
            gLteCurrentState.LteState = CHECK_SIGNAL;
            break;

        case CHECK_SIGNAL:
            if (Retry++ > 30)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }

            log_debug("CHECK_SIGNAL, retried %d times  ..........\r\n", Retry - 1);

            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            pRecvBuf = SendRecvATCmd("AT+CSQ\r\n", CSQ, AT_QUERY, RecvATString, &RecvLen,17, AT_RECV_TIMEOUT);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseCSQPackage(RecvATString, RecvLen) != AT_SUCCESS)
                {
                    vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                    break;
                }
            }
            else
            {
                //timeout
                break;
            }

            //check the signal strength
            if (gLteCurrentState.Csq > MIN_RSSI)
            {
                TotalRetry += Retry - 1;
                Retry = 1;
                gLteCurrentState.LteState = CHECK_REG;
            }
            else
            {
                vTaskDelay(pdMS_TO_TICKS(1000));//delay to retry
            }
            break;

        case CHECK_OPERATOR:
            if (Retry++ > 10)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }

            log_debug("CHECK_OPERATOR, retried %d times  ..........\r\n", Retry - 1);

            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            pRecvBuf = SendRecvATCmd("AT+COPS?\r\n", COPS, AT_QUERY, RecvATString, &RecvLen,28, AT_RECV_TIMEOUT);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseCOPSPackage(RecvATString, RecvLen) != AT_SUCCESS)
                {
                    vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                    break;
                }
            }
            else
            {
                //timeout
                break;
            }
            //to do, check operator

            break;

        case CHECK_REG:
            if (Retry++ > 10)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }
            log_debug("CHECK_REG, retried %d times  ..........\r\n", Retry - 1);
            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));
            pRecvBuf = SendRecvATCmd("AT+CEREG?\r\n", CEREG, AT_QUERY, RecvATString, &RecvLen,19, AT_RECV_TIMEOUT);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseCEREGPackage(RecvATString, RecvLen) != AT_SUCCESS)
                {
                    vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                    break;
                }
            }
            else
            {
                //timeout
                break;
            }

            //check if register the network successfully
            if (gLteCurrentState.NetRegState == 1 || gLteCurrentState.NetRegState == 5)
            {
                gLteCurrentState.LteState = ASSIGN_IP;
                TotalRetry += Retry - 1;
                Retry = 1;
            }

            else
                vTaskDelay(pdMS_TO_TICKS(1000));//delay to retry

            break;

        case ASSIGN_IP:
            if (Retry++ > 10)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }
            log_debug("ASSIGN_IP, retried %d times  ..........\r\n", Retry - 1);
            //to do, sometimes it hangs here, need to reset the mcu
            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));
            pRecvBuf = SendRecvATCmd("AT+MIPCALL=1,\"CMNET\"\r\n", MIPCALL, AT_QUERY, RecvATString, &RecvLen, 42,5000);//MOBILE
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseMIPCALLPackage(RecvATString, RecvLen) != AT_SUCCESS)
                {
                    vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                    break;
                }
            }
            else
            {
                //timeout
                break;
            }

            vTaskDelay(pdMS_TO_TICKS(1500)); //delay to switch for GPS
            TotalRetry += Retry - 1;
            Retry = 1; //clear retry before go to next step
            gLteCurrentState.LteState = LTE_MQTT_USER;
            break;
        case LTE_MQTT_USER:
            if (Retry++ > 10)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }

            log_debug("LTE_MQTT_USER, retried %d times  ..........\r\n", Retry - 1);
            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            sprintf(Cmd, "AT+MQTTUSER=%d, \"%s\",\"%s\"\r\n", CLIENT_ID, gMQTTInfo.UserName, gMQTTInfo.Pwd);
            pRecvBuf = SendRecvATCmd(Cmd, MQTT_USER, AT_SET, RecvATString, &RecvLen,strlen(Cmd)+2, 5000);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseOKPackage(RecvATString, RecvLen) != AT_SUCCESS)
                {
                    vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                    break;
                }
            }
            else
            {
                //timeout
                break;
            }

            TotalRetry += Retry - 1;
            Retry = 1; //clear retry before go to next step
            gLteCurrentState.LteState = LTE_MQTT_OPEN;

            break;
        case LTE_MQTT_OPEN:
            if (Retry++ > 10)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }

            log_debug("LTE_MQTT_OPEN, retried %d times  ..........\r\n", Retry - 1);

            //set Will before open
            if (gLteCurrentState.bWill == false)
            {
                if (MQTTSetWill() != MQTT_NO_ERR)
                {
                    vTaskDelay(pdMS_TO_TICKS(800));
                    break;
                }
                else
                {
                    gLteCurrentState.bWill = true;
                }
            }


            //AT+MQTTOPEN=1,"MC66x.mqtt.iot.bj.baidubce.com",1883,0,60
            RecvLen = sizeof(RecvATString);
            memset(RecvATString, 0, sizeof(RecvATString));

            sprintf(Cmd, "AT+MQTTOPEN=%d, \"%s\",%d,%d,%d\r\n", CLIENT_ID, gMQTTInfo.Url, gMQTTInfo.Port,1, KEEPALIVE_INTERVAL);
            pRecvBuf = SendRecvATCmd(Cmd, MQTT_OPEN, AT_SET, RecvATString, &RecvLen, strlen(Cmd) + 8, 5000);
            if (pRecvBuf != NULL && RecvLen != -1)
            {
                if (ParseMQTTOpenPackage(RecvATString, RecvLen, &gMQTTInfo) != AT_SUCCESS)
                {
                    vTaskDelay(pdMS_TO_TICKS(500));//delay to retry
                    break;
                }
                else if (gMQTTInfo.MqttState == MQTT_STATE_OPEN) //open success
                {
                    TotalRetry += Retry - 1;
                    Retry = 1; //clear retry before go to next step
                    gLteCurrentState.LteState = LTE_MQTT_SUB_TOPIC;
                    //gLteCurrentState.LteState = SERVER_CONNECTED;
                }
            }
            else
            {
                //timeout
                break;
            }

            break;
        case LTE_MQTT_SUB_TOPIC:
            if (Retry++ > 10)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                gLteCurrentState.LteState = BOOT_UP;
                hal_lte_reset();
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            }

            log_debug("LTE_MQTT_SUB_TOPIC, retried %d times  ..........\r\n", Retry - 1);
            if (GetMQTTState() == MQTT_STATE_SUB)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                PlayVoiceTTS("车辆已启动", 1);
                vTaskDelay(2000);
                gLteCurrentState.LteState = SERVER_CONNECTED;
            }
            else if (MQTTSubTopic() == MQTT_NO_ERR)
            {
                TotalRetry += Retry - 1;
                Retry = 1; //clear retry before go to next step
                PlayVoiceTTS("车辆已启动", 1);
                vTaskDelay(2000);
                gLteCurrentState.LteState = SERVER_CONNECTED;
            }
            break;

        case SERVER_CONNECTED:
            /*if (MQTTRegister() != MQTT_NO_ERR)
                vTaskDelay(pdMS_TO_TICKS(800));
            else
                vTaskDelay(pdMS_TO_TICKS(800));
            break;*/
            if (MQTTLogin() != MQTT_NO_ERR) //SET TO SERVER_LOGIN after recv login confirmed MQTTMsg
                vTaskDelay(pdMS_TO_TICKS(800));
            else
                vTaskDelay(pdMS_TO_TICKS(800));
            break;

        case SERVER_REGISTERED:
            if(MQTTLogin()!= MQTT_NO_ERR)      //SET TO SERVER_LOGIN after recv login confirmed MQTTMsg
                vTaskDelay(pdMS_TO_TICKS(800));
            else
                vTaskDelay(pdMS_TO_TICKS(800));
            break;

        case SERVER_LOGIN:
            
            break;
        }

        if (gLteCurrentState.LteState > SERVER_CONNECTED)
        {
            hal_led_r(OFF);
        }
        else
        {
            hal_led_r(ON);
        }

        vTaskDelay(pdMS_TO_TICKS(200));//200ms // the time for switching to next state, if it is too short, the AT cmd may not work normally
    }
}

