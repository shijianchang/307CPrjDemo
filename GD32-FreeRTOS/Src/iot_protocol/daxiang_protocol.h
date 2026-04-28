#ifndef _DAXIANG_PROTOCOL_H
#define _DAXIANG_PROTOCOL_H

#include "gd32f30x.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "c_defs.h"
#include "..\iot_task\rs485_task.h"
#define DAXIANG_CMD_FIX_LEN 7 //6
#define DAXIANG_CMD_HEAD    0x4F
#define DAXIANG_MC_ADDR     0x2A

typedef enum {
    DAXIANG_CMD_LASTERR=0x0,
    DAXIANG_CMD_GET_INFO=0x08,
    DAXIANG_CMD_SET_SPEED_LIMIT,
    DAXIANG_CMD_SET_UNDERVOL_PROTECTION,
    DAXIANG_CMD_SET_CURRENT_LIMIT,
    DAXIANG_CMD_SWITCH_SOFT_START,
    DAXIANG_CMD_SWITCH_HEAD_LIGHT,
    DAXIANG_CMD_SWITCH_ACC,
    DAXIANG_CMD_SET_DETECT_IOT,
    DAXIANG_CMD_SWITCH_MOTOR_LOCK = 0X7D,
    DAXIANG_CMD_START_OTA,
    DAXIANG_CMD_SEND_OTA_DATA,
    DAXIANG_CMD_END_OTA,
    DAXIANG_CMD_ERR,
    DAXIANG_CMD_NONE
}DAXIANG_CMD_TYPE;


int ComposeSwitchMotorLock_Daxiang(uint8_t* pBuf, uint8_t bLock);

#define WHELL_LOCK_BIT (1 << 1)

#if 0
typedef enum {
    DAXIANG_FAULT_STALL,
    DAXIANG_FAULT_THROTTLE,
    DAXIANG_FAULT_UNDERVOL,
    DAXIANG_FAULT_OVERVOL,
    DAXIANG_FAULT_BREAK,
    DAXIANG_FAULT_HALL,
    DAXIANG_FAULT_SOFTSTART_STATUS,
    DAXIANG_FAULT_HEADLIGHT_STATUS,
}DAXIANG_FAULT;

typedef enum {
    DAXIANG_FUN_SOFTSTART,
    DAXIANG_FUN_MOTOR_LOCK,
    DAXIANG_FUN_HEADLIGHT
}DAXIANG_FUNCTION_STATE;

#endif

uint8_t CrcSum(uint8_t* pStart, uint8_t Len);
int ComposeSantrollCMD(uint8_t Cmd, unsigned char* pPayload, uint8_t nPayloadLen, unsigned char* pCmdString);
int ComposeGetMCInfo_Daxiang(uint8_t* pBuf);
int ComposeSetSpeedLimit(uint8_t* pBuf, uint8_t SpeedPercentage);
int ComposeSetUnderVolProtection(uint8_t* pBuf, uint16_t Vol);
int ComposeSetCurrentLimit(uint8_t* pBuf, uint16_t Current);
int ComposeSetSoftStart(uint8_t* pBuf, uint8_t bSoftStart);
int ComposeSwithHeadLight(uint8_t* pBuf, uint8_t bOn);
int ComposeAccOn(uint8_t* pBuf);
int ComposeConfigIOTDetection_Daxiang(uint8_t* pBuf, uint8_t bDetect);
int ComposeSwitchMotorLock_Daxiang(uint8_t* pBuf, uint8_t bLock);
int ParseDaxiangPackage(uint8_t* pBuf, int BufLen, uint8_t* pPayload, int MaxPayloadLen, uint8_t* PayloadLen);
int ParseDaxiangMCInfoPackage(uint8_t *pPayload, int PayloadLen);

#endif


