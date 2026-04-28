/**
 * @file app_mqtt.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-20
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "c_defs.h"
#include "co_debug.h"
#include "app_common.h"
#include "app_mqtt.h"
#include "app_sm.h"
#include "..\iot_protocol\mqtt_protocol.h"

extern LTE_STATE gLteCurrentState;

MQTT_STATE      gMQTTInfo;
extern mqtt_msg                gMqttMsg[MQTT_QUEUE_LEN];
extern TaskHandle_t LTE_RECV_TaskHandle;
extern TaskHandle_t GPS_STATE_MACHINE_TaskHandle;

uint32_t gSendPubPackageStatistic[10];

void InitMQTT(void)//to do , will need to load the saved config from flash
{
    gMQTTInfo.Port = MQTT_PORT;

    strcpy(gMQTTInfo.CmdTopic,      CMD_TOPIC_STR);
    strcpy(gMQTTInfo.FatherTopic,   DEFAULT_FATHER_TOPIC_STR);
    strcpy(gMQTTInfo.Pwd,           DEFAULT_PASSWORD_STR);
    strcpy(gMQTTInfo.ReportTopic,   REPORT_TOPIC_STR);
    strcpy(gMQTTInfo.Url,           MQTT_URL_STR);
    strcpy(gMQTTInfo.UserName,      DEFAULT_USERNAME_STR);
    strcpy(gMQTTInfo.Will,          WILL_STR);

    gMQTTInfo.MqttState = MQTT_STATE_DISCONNECT;
    gMQTTInfo.Qos       = DEFAULT_QOS;
    for (int i = 0; i < MQTT_QUEUE_LEN; i++)
        memset(&gMqttMsg[i],0,sizeof(mqtt_msg));
    memset(gSendPubPackageStatistic,0,sizeof(gSendPubPackageStatistic));
}


int MQTTRecvLen = 0;

MQTT_ERROR MQTTSubTopic()
{
    char* pRecvBuf = NULL;
    static char MQTTRecvString[80] = { 0 };
    static char Cmd[50] = { 0 };
    //AT+MQTTSUB=1,"test1",0
    MQTTRecvLen = sizeof(MQTTRecvString);
    memset(MQTTRecvString, 0, sizeof(MQTTRecvString));

    sprintf(Cmd, "AT+MQTTSUB=%d,\"%s/%s/%s\",%d\r\n", CLIENT_ID, gMQTTInfo.FatherTopic, gMQTTInfo.CmdTopic,gLteCurrentState.IMEI,  gMQTTInfo.Qos);
    //--sprintf(Cmd, "AT+MQTTSUB=%d,\"%s/%s\",%d\r\n", CLIENT_ID, gMQTTInfo.FatherTopic, gMQTTInfo.CmdTopic, gMQTTInfo.Qos);

    log_warn("~~~~~~%s~~~~~~~~~~~~~~\r\n", Cmd);
    pRecvBuf = SendRecvATCmd(Cmd, MQTT_SUB, AT_SET, MQTTRecvString, &MQTTRecvLen, 12, 15000); //expect only +MQTTSUB: 1,1, ignor the 1st reply "AT+MQTTSUB=1,"topic",0";wait for MQTTSUB: instead of MQTTSUB
    if (pRecvBuf != NULL && MQTTRecvLen != -1)                                                //potentiall block all AT CMD including GPS query
    {
        if (ParseMQTTSubPackage(MQTTRecvString, MQTTRecvLen,&gMQTTInfo) == AT_SUCCESS)
        {
            if (gMQTTInfo.MqttState == MQTT_STATE_SUB)
            {
                return MQTT_NO_ERR;
            }
        }
    }

    return MQTT_SUB_FAIL;
}


void MQTTUpdateSubTopicState(const char *pInfo, int Length)
{
    if (pInfo != NULL && Length != -1)
    {
        if (ParseMQTTSubPackage(pInfo, Length, &gMQTTInfo) == AT_SUCCESS)
        {

        }
    }
}


MQTT_STATUS GetMQTTState()
{
    return gMQTTInfo.MqttState;
}

MQTT_ERROR MQTTLogin()
{
    static uint8_t Payload[100] = { 0 };
    static uint16_t RetryCount = 0;

    RetryCount++;
    if (RetryCount > 5 && RetryCount < 60) //retry 5 times and stop for 60s
        return MQTT_NO_ERR;
    else if (RetryCount >= 60)
        RetryCount = 0;

    memset(Payload, 0, sizeof(Payload));
    
    int PayloadLen = ComposeLoginPackage(Payload);
    log_debug_t("Send Login Package \r\n");
    gSendPubPackageStatistic[0]++;
    if (SendRecvPubBinary(Payload, PayloadLen, MQTT_PUB_TIMEOUT, &gMQTTInfo) != NULL)
    {
        return MQTT_NO_ERR;
    }
    //char* pRecvBuf = NULL;
    //static char MQTTRecvString[80] = { 0 };
    //static char Cmd[100] = { 0 };
    //MQTTRecvLen = sizeof(MQTTRecvString);
    //memset(MQTTRecvString, 0, sizeof(MQTTRecvString));

    //sprintf(Cmd, "AT+MQTTPUB=%d,\"%s/%s\",%d,0,\"%s\"\r\n", CLIENT_ID, gMQTTInfo.FatherTopic, gMQTTInfo.CmdTopic, gMQTTInfo.Qos,"Msg From Iot");
    //pRecvBuf = SendRecvATCmd(Cmd, MQTT_PUB_RESULT, AT_SET, MQTTRecvString, &MQTTRecvLen, strlen(Cmd)+2, 3000); //expect only +MQTTSUB: 1,1, ignor the 1st reply "AT+MQTTSUB=1,"topic",0";wait for MQTTSUB: instead of MQTTSUB
    //if (pRecvBuf != NULL && MQTTRecvLen != -1)                                                //potentiall block all AT CMD including GPS query
    //{
    //  if (ParseMQTTPubPackage(MQTTRecvString, MQTTRecvLen) == AT_SUCCESS)
    //  {
    //      return MQTT_NO_ERR;
    //  }
    //}
    return MQTT_LOGIN_FAIL;
}


MQTT_ERROR MQTTRegister()
{
    static uint8_t Payload[50] = { 0 };
    memset(Payload, 0, sizeof(Payload));

    int PayloadLen = ComposeRegisterPackage(Payload);
    log_debug_t("Send register Package \r\n");
    gSendPubPackageStatistic[1]++;
    if (SendRecvPubBinary(Payload, PayloadLen, MQTT_PUB_TIMEOUT, &gMQTTInfo) != NULL)
    {
        return MQTT_NO_ERR;
    }

    return MQTT_REGISTER_FAIL;
}


MQTT_ERROR MQTTReportLocation()
{
    static uint8_t Payload[100] = { 0 };

    int PayloadLen = ComposeReportLocationPackage(Payload);
    if (PayloadLen > sizeof(Payload))
    {
        log_warn("MQTTReportLocation,Package len overflow, PayloadLen=%d\r\n", PayloadLen);
        return MQTT_BUFFER_OVERFLOW;
    }

    log_debug_t("Send GPS Package\r\n");
    gSendPubPackageStatistic[2]++;
    if (SendRecvPubBinary(Payload, PayloadLen, MQTT_PUB_TIMEOUT, &gMQTTInfo) !=NULL)
    {
        return MQTT_NO_ERR;
    }
    else
    {
        return MQTT_REPORT_LOCATION_FAIL;
    }
}


MQTT_ERROR MQTTReportHB()
{
    int FreeStack = 0;
    FreeStack = uxTaskGetStackHighWaterMark(LTE_RECV_TaskHandle);
    log_debug_t("+++++++FreeStack in LTE_RECV_TaskHandle=%d++++++++++++++++\n", FreeStack);
    FreeStack = uxTaskGetStackHighWaterMark(GPS_STATE_MACHINE_TaskHandle);
    log_debug_t("+++++++FreeStack in GPS_STATE_MACHINE_TaskHandle=%d++++++++++++++++\n", FreeStack);
    FreeStack = uxTaskGetStackHighWaterMark(NULL);
    log_debug_t("+++++++FreeStack in BGTaskHandle=%d++++++++++++++++\n", FreeStack);
    static uint8_t Payload[100] = { 0 };

    int PayloadLen = ComposeHeatbeatPackage(Payload);
    if (PayloadLen > sizeof(Payload))
    {
        log_warn("MQTTReportHB,Package len overflow, PayloadLen=%d\r\n", PayloadLen);
        return MQTT_BUFFER_OVERFLOW;
    }
    log_debug_t("Send HB Package \r\n");
    gSendPubPackageStatistic[3]++;
    if (SendRecvPubBinary(Payload, PayloadLen, MQTT_PUB_TIMEOUT, &gMQTTInfo) != NULL)
    {
        return MQTT_NO_ERR;
    }
    else
    {
        return MQTT_HB_FAIL;
    }
}


MQTT_ERROR MQTTSetWill()
{
    //will needs to be set before MQTT open, WILL sends to who subscribed on report topic
    char* pRecvBuf = NULL;
    static char MQTTRecvString[80] = { 0 };
    static char Cmd[100] = { 0 };
    //AT + MQTTWILL = 1, "topic", 0, 0, "disconnect unexpectly"
    MQTTRecvLen = sizeof(MQTTRecvString);
    memset(MQTTRecvString, 0, sizeof(MQTTRecvString));

    sprintf(Cmd, "AT+MQTTWILL=%d,\"%s/%s\",%d,0,\"%s\"\r\n", CLIENT_ID, gMQTTInfo.FatherTopic, gMQTTInfo.ReportTopic, gMQTTInfo.Qos,gMQTTInfo.Will);
    pRecvBuf = SendRecvATCmd(Cmd, MQTT_WILL, AT_SET, MQTTRecvString, &MQTTRecvLen, 12, 3000);
    if (pRecvBuf != NULL && MQTTRecvLen != -1)
    {
        if (ParseOKPackage(MQTTRecvString, MQTTRecvLen) == AT_SUCCESS)
        {
            return MQTT_NO_ERR;
        }
    }

    return MQTT_WILL_FAIL;
}


MQTT_ERROR MQTTSendRemoteCtrlAck(int Result, char *pMsgId, int msgLen)
{
    static uint8_t Payload[40+19] = { 0 };

    int PayloadLen = ComposeRemoteControlAckPackage(Payload, Result, pMsgId, msgLen);
    if (PayloadLen > sizeof(Payload))
    {
        log_error_t("MQTTSendRemoteCtrlAck,dangerous!! Package len overflow, PayloadLen=%d\n", PayloadLen);
        return MQTT_BUFFER_OVERFLOW;
    }

#if CONFIG_LOG_LEVEL >= 4
    log_debug_t("[MQTTSendRemoteCtrlAck]payload:\n", Result);
    dump_hex(Payload, PayloadLen);
#endif
    log_debug_t("Send remote ctrl ack Package \r\n");
    gSendPubPackageStatistic[4]++;
    if (SendRecvPubBinary(Payload, PayloadLen, 8000, &gMQTTInfo) != NULL)
    {
        return MQTT_NO_ERR;
    }
    else
    {
        return MQTT_HB_FAIL;
    }
}


MQTT_ERROR MQTTSendPlayVoiceAck(uint8_t Result, uint8_t Voice, char *pMsgId, int msgLen)
{
    static uint8_t Payload[40+19] = { 0 };

    int PayloadLen = ComposePlayVoiceAckPackage(Payload, Result, Voice, pMsgId, msgLen);
    if (PayloadLen > sizeof(Payload))
    {
        log_error_t("MQTTSendPlayVoiceAck,dangerous!! Package len overflow, PayloadLen=%d\n", PayloadLen);
        return MQTT_BUFFER_OVERFLOW;
    }
    log_debug_t("Send play voice ack Package \r\n");
    gSendPubPackageStatistic[5]++;
    if (SendRecvPubBinary(Payload, PayloadLen, MQTT_PUB_TIMEOUT, &gMQTTInfo) != NULL)
    {
        log_error_t("[MQTTSendPlayVoiceAck] MQTT_NO_ERR\n");
        return MQTT_NO_ERR;
    }
    else
    {
        log_error_t("[MQTTSendPlayVoiceAck] MQTT_HB_FAIL\n");
        return MQTT_HB_FAIL;
    }
}

MQTT_ERROR MQTTSendRemoteSetAck(char* pResultStr,int ResultStrLen,  char *pMsgId, int msgLen)
{
    static uint8_t Payload[90] = { 0 };

    int PayloadLen = ComposeRemoteSetAckPackage(Payload, pResultStr, ResultStrLen, pMsgId, msgLen);
    if (PayloadLen > sizeof(Payload))
    {
        log_error_t("MQTTSendRemoteSetAck,dangerous!! Package len overflow, PayloadLen=%d\n", PayloadLen);
        return MQTT_BUFFER_OVERFLOW;
    }
    log_debug_t("Send remote set ack Package \r\n");
    gSendPubPackageStatistic[6]++;
    if (SendRecvPubBinary(Payload, PayloadLen, MQTT_PUB_TIMEOUT, &gMQTTInfo) != NULL)
    {
        log_error_t("[MQTTSendRemoteSetAck] MQTT_NO_ERR\n");
        return MQTT_NO_ERR;
    }
    else
    {
        log_error_t("[MQTTSendRemoteSetAck] MQTT_HB_FAIL\n");
        return MQTT_HB_FAIL;
    }
}

MQTT_ERROR MQTTSendAlarm(ALARM_TYPE Alarm)
{
    static uint8_t Payload[40] = { 0 };
    if (gLteCurrentState.LteState < SERVER_CONNECTED)  //--SERVER_LOGIN)
        return MQTT_OPEN_FAIL;

    int PayloadLen = ComposeAlarmPackage(Payload, Alarm);
    if (PayloadLen > sizeof(Payload))
    {
        log_error_t("MQTTSendAlarm,dangerous!! Package len overflow, PayloadLen=%d\n", PayloadLen);
        return MQTT_BUFFER_OVERFLOW;
    }
    log_debug_t("Send alarm Package \r\n");
    gSendPubPackageStatistic[7]++;
    if (SendRecvPubBinary(Payload, PayloadLen, MQTT_PUB_TIMEOUT, &gMQTTInfo) != NULL)
    {
        log_error_t("[MQTTSendAlarm] MQTT_NO_ERR, Type=%d\n", Alarm);
        return MQTT_NO_ERR;
    }
    else
    {
        log_error_t("[MQTTSendAlarm] MQTT_HB_FAIL Type=%d\n", Alarm);
        return MQTT_HB_FAIL;
    }
}


MQTT_ERROR MQTTSendOtaAck(int rc,  char *pMsgId)
{
    static uint8_t Payload[120] = { 0 };

    int PayloadLen = ComposeOtaAckPackage(Payload, rc, pMsgId);
    if (PayloadLen > sizeof(Payload))
    {
        log_error_t("[MQTTSendOtaAck]dangerous!! Package len overflow, PayloadLen=%d\n", PayloadLen);
        return MQTT_BUFFER_OVERFLOW;
    }

#if CONFIG_LOG_LEVEL >= 4
        log_debug_t("[MQTTSendOtaAck]rc=%d\n", rc);
        log_debug_t("[MQTTSendOtaAck]payload:\n");
        dump_hex(Payload, PayloadLen);
#endif
        log_debug_t("Send OTA ack Package \r\n");
        gSendPubPackageStatistic[8]++;
    if (SendRecvPubBinary(Payload, PayloadLen, 5000, &gMQTTInfo) != NULL)
    {
        log_error_t("[MQTTSendOtaAck] MQTT_NO_ERR\n");
        return MQTT_NO_ERR;
    }
    else
    {
        log_error_t("[MQTTSendOtaAck] MQTT_HB_FAIL\n");
        return MQTT_HB_FAIL;
    }

 
}

