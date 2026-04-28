/**
 * @file tts_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-05
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "co_debug.h"

#include "gd32f30x.h"
#include "tts_task.h"
#include "utility.h"

#include "bsp_dr_io_control.h"
#include "hal_dr_adc.h"
#include "hal_dr_iic.h"

#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "bsp_dr_rs485_uart.h"
#include "mir3da_standard.h"

#include "hal_dr_io_control.h"
#include "..\iot_driver\interface_driver.h"
#include "..\iot_app\app_sm.h"

TaskHandle_t TTSTaskHandle;


#define TEST_IO_CONTROL_ON  0
#define TEST_ADC_ON         0
#define TEST_IIC_GSENSOR_ON 0
#define TEST_cJSON_ON       0
#define TEST_RTC_ON         0
#define TEST_WHEEL_ON       0
#define TEST_RS485_ON       0

#define TEST_LOWPOWER_ON    0
#define TEST_LOCK_STATUS    0



extern TTS_INFO gTTSInfo;


// ackType: PlayVoiceAck 1, RemoteCtrlAck 0
// 0 - GB2312, 1 - unicode

static int PlayTts(char* pContent, int Encoding, int ackType, int voiceId, char *pMsgid, int msgLen)
{
    static char RecvATString[50] = { 0 };
    static char Cmd[80] = { 0 };
    //static char TtsBuff[MAX_TTS_LENGTH+1];
    int RecvLen = sizeof(RecvATString);
    char *pRecvBuf = NULL;

    log_debug_t("[PlayTTS]>\r\n");

    if (pContent == NULL)
    {
        return -1;
    }

    if (strlen(pContent) > 60)
    {
        log_info("[PlayVoiceTTS]TTS content is longer than 60 char\r\n");
        return -2;
    }

    if (Encoding != 0 && Encoding != 1)
    {
        log_info("[PlayVoiceTTS][error] ret = -3!\r\n");
        return -3;
    }

    if (pMsgid == NULL)
    {
        return -4;
    }

    memset(RecvATString, 0, sizeof(RecvATString));

    //ENABLE PA
    hal_tts_pa_en(ON);

    sprintf(Cmd, "AT+GTTS=1,\"%s\",%d\r\n", pContent, Encoding);
    pRecvBuf = SendRecvATCmd(Cmd, GTTS, AT_SET, RecvATString, &RecvLen, 9, 10*1000); //--AT_RECV_TIMEOUT);

    if (pRecvBuf != NULL && RecvLen != -1)
    {
        if (ParseOKPackage(RecvATString, RecvLen) == AT_SUCCESS)
        {
            //DISABLE PA
            hal_tts_pa_en(OFF);
            return AT_SUCCESS;
        }
        else
        {
            log_info("[PlayVoiceTTS]GTTS ParseOKPackage failed\r\n");
        }
    }
    else
    {
        //timeout
        log_info("[PlayVoiceTTS]GTTS Timeout\r\n");
    }

    //DISABLE PA
    hal_tts_pa_en(OFF);

    if(ackType == 1)
    {
        MQTTSendRemoteCtrlAck(1, pMsgid, msgLen);
    }
    else if(ackType == 2)
    {
        MQTTSendPlayVoiceAck(1, voiceId, pMsgid, msgLen);
    }

    return 0;
}


/**
 * @brief
 *
 * @param argument
 */
void TTS_Task(void *argument)
{
    log_debug_t("[TTS_Task]\r\n");

    while (1)
    {
        /* code */
        //log_debug_t("tts.");

        if(gTTSInfo.stat == E_TTS_READY)
        {
            gTTSInfo.stat = E_TTS_RUNNING;
            PlayTts(gTTSInfo.tts, gTTSInfo.encoding, gTTSInfo.cmd, gTTSInfo.voiceId, gTTSInfo.msgid, gTTSInfo.msgLen);
            gTTSInfo.stat = E_TTS_INIT;
        }

        vTaskDelay(100);
    }
}
