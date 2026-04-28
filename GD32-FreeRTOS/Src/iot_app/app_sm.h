#ifndef _APP_SM_H_
#define _APP_SM_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "app_common.h"
#include "app_gps.h"
#include "app_mqtt.h"
#include "..\utils\utility.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_TOPIC_LEN               100
#define MAX_MQTT_MSG_LEN            1000

#define AT_RECV_TIMEOUT             3000
#define GPS_TIME_OUT                3000 //try multiple times

#define MIN_RSSI                    -75

#define RESPONSE_LEN_NO_GPS         200
#define RESPONSE_LEN_GPS            1500

#define DEFAULT_UNLOCK_GPS_INTERVAL 5
#define DEFAULT_LOCK_GPS_INTERVAL   600

typedef enum _lte_sm_at_cmd
{
    NONE    = 0         ,           // 0
    RESP_OK             ,           // 1
    RESP_ERR            ,           // 2
    COLD_START_TIMEOUT  ,           // 3
    CMD_READY           ,           // 4
    CCLK                ,           // 5
    AT                  ,           // 6
    CFUN                ,           // 7
    CGSN                ,           // 8
    CCID                ,           // 9
    CSQ                 ,           // 10
    COPS                ,           // 11
    CPIN                ,           // 12
    CEREG               ,           // 13
    SETGTGPSPOWER       ,           // 14
    GTGPS               ,           // 15
    GTGPSEPO            ,           // 16
    GTGPSSET            ,           // 17
    MIPCALL             ,           // 18
    MQTT_USER           ,           // 19
    MQTT_OPEN           ,           // 20
    MQTT_SUB            ,           // 21
    MQTT_PUB_ECHO       ,           // 22
    MQTT_PUB_RESULT     ,           // 23
    MQTT_MSG            ,           // 24 /*proactive*/
    MQTT_UNSUB          ,           // 25
    MQTT_CLOSE          ,           // 26
    MQTT_WILL           ,           // 27
    MQTT_BREAK          ,           // 28 /*proactive*/
    MQTT_MSGI           ,           // 29 /*proactive*/
    MQTT_AUTHEVENT      ,           // 30 /*proactive*/
    GTTS                ,           // 31
    FTPOPEN             ,           // 32
    FTPGET              ,           // 33
    FTPRECV1            ,           // 34
    FTPRECV2            ,           // 35
    QUERYGTGPSPOWER                 // 36
} LTE_SM_AT_CMD;

typedef enum _lte_sm_at_cmd_type { AT_SET, AT_QUERY, AT_PARAM_RANGE }LTE_SM_AT_CMD_TYPE;
typedef enum _parse_at_result { AT_SUCCESS = 0, LEN_SHORT,INVALID_DATA,AT_ERROR,UNKNOWN } PARSE_AT_RESULT;


typedef struct _at_cmd {
	LTE_SM_AT_CMD Cmd;
	LTE_SM_AT_CMD_TYPE Type;
}AT_CMD;






typedef enum _RGU_STATE { NORMAL, OTA_PROCESS, TEST_MODE, SLEEP_MODE } RGU_STATE;
extern RGU_STATE rgu_state;
extern char last_at_command[LTE_SEND_CMD_LEN];

void lte_init(void);
void SetLteStartState(void);
void DeviceInit(void);

void AT_COMMAND(char *cmd, bool print_log);
void lte_sm_process(LTE_SM_AT_CMD ATCmd, char *info, int length);
void Set_new_lte_state(LTE_SM_STATUS new_state);

void SendATCmd(char *CmdStr, bool bLog, LTE_SM_AT_CMD Cmd, LTE_SM_AT_CMD_TYPE Type);
char* RecvATMsg(int* pLen, int MinResponseLen, int timeout);
char* SendRecvATCmd(char *CmdStr, LTE_SM_AT_CMD Cmd, LTE_SM_AT_CMD_TYPE Type, char* RecvBuf, int* pRecvLen, int MinResponseLen, int Timeout);
void SendATCmdBinary(uint8_t* CmdStr, int Len, bool bLog);
char* SendRecvPubBinary(uint8_t *pBinary, int BinaryLen, int Timeout, MQTT_STATE* pMQTTInfo);

LTE_SM_AT_CMD ParseATRecvPackage(char *info, int length, char** pStartReturn);
PARSE_AT_RESULT ParseCSQPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseMQTTMSGPackage(const char *pInfo, int* Length, MQTT_RECV_MSG* Msg);
PARSE_AT_RESULT ParseOKPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParsePackageCommon(const char *pInfo, int Length, char* pStringToMatch, int MinLen);
PARSE_AT_RESULT ParseCCIDPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseCGSNPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseCEREGPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseMIPCALLPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseGPSColdStartPackage(const char *pInfo, int Length, GPS_INFO * pGpsInfo);
PARSE_AT_RESULT ParseGPSInfoPackage(const char *pInfo, int Length, GPS_INFO * pGpsInfo);
PARSE_AT_RESULT ParseCOPSPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseGPowerQueryPackage(const char *pInfo, int Length, int* pGPSOnOff);
PARSE_AT_RESULT ParseMQTTOpenPackage(const char *pInfo, int Length, MQTT_STATE* pMQTTInfo);
PARSE_AT_RESULT ParseMQTTSubPackage(const char *pInfo, int Length, MQTT_STATE* pMQTTInfo);
PARSE_AT_RESULT ParseMQTTPubPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseCCLKPackage(const char *pInfo, int Length);
PARSE_AT_RESULT ParseCPINPackage(const char *pInfo, int Length);

int HandleMqttMsg(uint8_t* pBuf, int BufLen);


#ifdef __cplusplus
}
#endif

#endif  /**/
