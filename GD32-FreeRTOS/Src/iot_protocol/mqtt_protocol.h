#ifndef _MQTT_PROTOCOL_H_
#define _MQTT_PROTOCOL_H_

/**
 * Includes
 */
#include "gd32f30x.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PROTOCOL_VERSION 0

#define CMD_HEAD 0xAAAA

#define CMD_OFFSET_HEAD 0
#define CMD_OFFSET_PAYLOAD_LEN 2 //传输层头+装载数据+传输层尾的长度
#define CMD_OFFSET_VERSION 4
#define CMD_OFFSET_CMD 5
#define CMD_OFFSET_SEQ 6
#define CMD_OFFSET_PAYLOAD 10

#define CMD_FIX_LEN 12
#define CMD_HEAD_LEN 10

#define CMD_SET_HB_LOCKINTERVAL     "LockHBInterval"
#define CMD_SET_HB_UNLOCKINTERVAL   "UnLockHBInterval"
#define CMD_SET_GPS_LOCK_INTERVAL   "GPSLockInterval"
#define CMD_SET_GPS_UNLOCK_INTERVAL "GPSUnlockInterval"
#define CMD_SET_MODEL               "Model"
#define CMD_SET_OTA_ADDR            "OTAUrl"
#define CMD_SET_OTA_PORT            "OTAPort"
#define CMD_SET_OTA_ACCOUNT         "OTAUserName"
#define CMD_SET_OTA_PWD             "OTAPwd"
#define CMD_SET_OTA_CRCA            "OTACrcA"
#define CMD_SET_OTA_CRCB            "OTACrcB"
#define CMD_SET_OTA_IMGNAME         "OTAImgName"
#define CMD_SET_MQTT_URL            "MQTTUrl"
#define CMD_SET_MQTT_USERNAME       "MQTTUserName"
#define CMD_SET_MQTT_PWD            "MQTTPWD"


typedef enum {
    SERVER_CMD_NONE,                    // 0
    SERVER_CMD_LOGIN,                   // 1
    SERVER_CMD_LOCATION,                // 2
    SERVER_CMD_BATTERY,                 // 3
    SERVER_CMD_ALERT,                   // 4
    SERVER_CMD_HB,                      // 5
    SERVER_CMD_REMOTE_CONTROL,          // 6
    SERVER_CMD_QUERY,                   // 7
    SERVER_CMD_SET,                     // 8
    SERVER_CMD_PLAY_PROMPT      =0xC,   // 12
    SERVER_CMD_IOT_REPORT       =0xE,   // 14
    SERVER_CMD_IOT_EXTEND_REPORT=0x10,  // 16
    SERVER_CMD_REGISTER         =0x20,  // 32
    SERVER_CMD_ERR,                     // 33
    SERVER_CMD_OTA              =0xA0   // 160
}SERVER_CMD_TYPE;

typedef enum {
    REMOTE_CTRL_UNKNOWN=0,           // 0
    REMOTE_CTRL_LOCK,                // 1
    REMOTE_CTRL_UNLOCK,              // 2
    REMOTE_CTRL_REBOOT,              // 3
    REMOTE_CTRL_REPORT_LOCATION=0x8, // 8
    REMOTE_CTRL_USER_FIND,           // 9
    REMOTE_CTRL_FORCE_UNLOCK = 0xB,  // 11
    REMOTE_CTRL_FORCE_LOCK   = 0xC,  // 12
    REMOTE_CTRL_REPORT_BMS,          // 13
    REMOTE_CTRL_UNLOCK_BAT   = 0xF,  // 15
    REMOTE_CTRL_LOCK_BAT     = 0x10, // 16
    REMOTE_CTRL_UNLOCK_HELMET= 0x16, // 22
    REMOTE_CTRL_LOCK_HELMET,         // 23
    REMOTE_CTRL_DISABLE_ACC  = 0x1B, // 27
    REMOTE_CTRL_ENABLE_ACC   = 0x1C, // 28
    REMOTE_CTRL_TEMP_LOCK    = 0x30, // 48
    REMOTE_CTRL_TEMP_UNLOCK,         // 49
    REMOTE_CTRL_OPERATOR_FIND= 0x36  // 54
}REMOTE_CONTROL_CMD;

typedef enum {
    ALARM_TYPE_LOW_BACKUP_BAT,
    ALARM_TYPE_VIBRATE,
    ALARM_TYPE_ILLEGAL_LOCK,
    ALARM_TYPE_E_FENSE,
    ALARM_TYPE_POWER_DOWN=0x5,
    ALARM_TYPE_OVER_SPEED,
    ALARM_TYPE_WHEEL,
    ALARM_TYPE_MALFUNCTION,
    ALARM_TYPE_FALLEN,
    ALARM_TYPE_FALLEN_RECOVER
}ALARM_TYPE;

int ComposeLoginPackage(uint8_t* pBuf);
int ComposeRegisterPackage(uint8_t* pBuf);
int ComposeReportLocationPackage(uint8_t* pBuf);
int ComposeHeatbeatPackage(uint8_t* pBuf);
int ComposeRemoteControlAckPackage(uint8_t* pBuf, uint8_t Result, char *pMsgId, int msgLen);
int ComposePlayVoiceAckPackage(uint8_t* pBuf, uint8_t Result, uint8_t Voice, char *pMsgId, int msgLen);
int ComposeAlarmPackage(uint8_t* pBuf, ALARM_TYPE Alarm);
int ComposeRemoteSetAckPackage(uint8_t* pBuf, char* pResultStr, int ResultStrLen, char *pMsgId, int msgLen);
int ComposeCMD(uint8_t Cmd, unsigned char* pPayload, int nPayloadLen, unsigned char* pCmdString);
int ComposeOtaAckPackage(uint8_t *pBuf, int rc, char *pMsgId);

int ParsePackage(uint8_t* pBuf, int BufLen, uint8_t* pPayload, int MaxPayloadLen, uint32_t* PayloadLen);
void ParseLoginAckPackage(uint8_t* pBuf, int BufLen);
void ParseRegisterAckPackage(uint8_t* pBuf, int BufLen);
void ParseRemoteControlCmd(uint8_t* pBuf, int BufLen);
void ParseRemotePlayPromptCmd(uint8_t* pBuf, int BufLen);
void ParseRemoteSetPackage(uint8_t* pBuf, int BufLen);
void ParseOtaCmd(uint8_t* pBuf, uint32_t BufLen);


uint16_t GetVechicleStatus(void);
#ifdef __cplusplus
}
#endif

#endif  /**/
