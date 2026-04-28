#ifndef _APP_MQTT_H_
#define _APP_MQTT_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "app_common.h"
#include "..\iot_protocol\mqtt_protocol.h"
#ifdef __cplusplus
extern "C" {
#endif

//#define MQTT_URL_STR "47.106.156.80"
//#define MQTT_PORT 1883
//#define DEFAULT_USERNAME_STR "ShenZhong"
//#define DEFAULT_PASSWORD_STR "123456"
#define V2SERVER 1
#define XCSERVER 0

#if V2SERVER
#define MQTT_URL_STR "iot.hzxiaochao.com"
#define MQTT_PORT 1883
#define DEFAULT_USERNAME_STR "admin"
#define DEFAULT_PASSWORD_STR "HZXC123456"
#define CMD_TOPIC_STR "Command"
#define REPORT_TOPIC_STR "Report"
#define REGISTER_TOPIC_STR "Register"
#define WILL_STR "Iot Disconnected unexpected"
#define DEFAULT_FATHER_TOPIC_STR "XIAOCHAO"
#define CLIENT_ID 1
#else
#define MQTT_URL_STR             "47.94.104.138"
#define MQTT_PORT                1883
#define DEFAULT_USERNAME_STR     "admin"
#define DEFAULT_PASSWORD_STR     "HZXC123321"
#define CMD_TOPIC_STR            "Command"
#define REPORT_TOPIC_STR         "Report"
#define REGISTER_TOPIC_STR       "Register"
#define WILL_STR                 "Iot Disconnected unexpected"
#define DEFAULT_FATHER_TOPIC_STR "XIAOCHAO"
#define CLIENT_ID                1
#endif

#define KEEPALIVE_INTERVAL 60

#define DEFAULT_QOS 2 //QoS 0：消息最多传递一次，如果当时客户端不可用，则会丢失该消息。
                      //QoS 1：消息传递至少 1 次。
                      //QoS 2：只有一次，消息将被准确地传递一次

#define MQTT_FLAG 0
#define MQTT_CONNECT_CNT 60
#define MQTT_MSG_SIZE 500

#define MQTT_USERNAME_LEN 20
#define MQTT_PASSWORD_LEN 20
#define MQTT_TOPIC_LEN 30
#define MQTT_URL_LEN 20
#define MQTT_MSG_LEN 500

#define MQTT_PUB_TIMEOUT 5000

#pragma pack(1)

typedef enum _mqtt_status { MQTT_STATE_DISCONNECT, MQTT_STATE_OPEN, MQTT_STATE_SUB }MQTT_STATUS;
typedef enum _mqtt_error { MQTT_NO_ERR,MQTT_BUFFER_OVERFLOW,MQTT_OPEN_FAIL, MQTT_SUB_FAIL, MQTT_PUB_FAIL, MQTT_WILL_FAIL,MQTT_LOGIN_FAIL, MQTT_REGISTER_FAIL,MQTT_REPORT_LOCATION_FAIL,MQTT_HB_FAIL}MQTT_ERROR;
typedef struct _mqtt_state {
    MQTT_STATUS MqttState;
    char UserName[MQTT_USERNAME_LEN];
    char Pwd[MQTT_PASSWORD_LEN];
    char Url[MQTT_URL_LEN];
    int Port;
    char FatherTopic[MQTT_TOPIC_LEN];
    char CmdTopic[MQTT_TOPIC_LEN];
    char ReportTopic[MQTT_TOPIC_LEN];
    char Will[MQTT_TOPIC_LEN];
    char Qos;
}MQTT_STATE;

typedef struct _mqtt_recv_msg {
    char ClientId;
    char Qos;
    char Topic[MQTT_TOPIC_LEN];
    char Msg[MQTT_MSG_LEN];
}MQTT_RECV_MSG;
//"AT+MQTTUSER=1, "ShenZhong","123456"\r\n";
//"AT+MQTTOPEN=1, "47.106.156.80",1883,0,60\r\n";

#pragma pack()


void InitMQTT(void);
MQTT_ERROR MQTTSubTopic(void);
void MQTTUpdateSubTopicState(const char *pInfo, int Length);
MQTT_STATUS GetMQTTState(void);
MQTT_ERROR MQTTSetWill(void);
MQTT_ERROR MQTTLogin(void);
MQTT_ERROR MQTTRegister(void);
MQTT_ERROR MQTTReportLocation(void);
MQTT_ERROR MQTTReportHB(void);
MQTT_ERROR MQTTSendPlayVoiceAck(uint8_t Result, uint8_t Voice, char *pMsgId, int msgLen);
MQTT_ERROR MQTTSendRemoteCtrlAck(int Result, char *pMsgId, int msgLen);
MQTT_ERROR MQTTSendRemoteSetAck(char* pResultStr, int ResultStrLen, char *pMsgId, int msgLen);
MQTT_ERROR MQTTSendAlarm(ALARM_TYPE Alarm);
MQTT_ERROR MQTTSendOtaAck(int rc,  char *pMsgId);
#ifdef __cplusplus
}
#endif

#endif  /**/
