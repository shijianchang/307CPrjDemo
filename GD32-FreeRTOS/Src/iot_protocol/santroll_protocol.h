#ifndef _SANTROLL_PROTOCOL_H
#define _SANTROLL_PROTOCOL_H

#include "gd32f30x.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "c_defs.h"
#include "..\iot_task\rs485_task.h"
#define SANTROLL_CMD_FIX_LEN 6
#define SANTROLL_CMD_HEAD  0xAA55
#define MC_ADDR 0x10

typedef enum {
    SANTROLL_CMD_LASTERR=0x0,
    SANTROLL_CMD_GET_INFO=0x11,
    SANTROLL_CMD_SET_SPEED_LIMIT,
    SANTROLL_CMD_SET_UNDERVOL_PROTECTION,
    SANTROLL_CMD_SET_CURRENT_LIMIT,
    SANTROLL_CMD_SWITCH_SOFT_START,
    SANTROLL_CMD_SWITCH_HEAD_LIGHT,
    SANTROLL_CMD_SWITCH_ACC,
    SANTROLL_CMD_SET_DETECT_IOT,
    SANTROLL_CMD_SWITCH_MOTOR_LOCK,
    SANTROLL_CMD_START_OTA,
    SANTROLL_CMD_SEND_OTA_DATA,
    SANTROLL_CMD_END_OTA,
    SANTROLL_CMD_ERR,
    SANTROLL_CMD_NONE
}SANTROLL_CMD_TYPE;


typedef enum {
    SANTROLL_FAULT_STALL,
    SANTROLL_FAULT_THROTTLE,
    SANTROLL_FAULT_UNDERVOL,
    SANTROLL_FAULT_OVERVOL,
    SANTROLL_FAULT_BREAK,
    SANTROLL_FAULT_HALL,
    SANTROLL_FAULT_SOFTSTART_STATUS,
    SANTROLL_FAULT_HEADLIGHT_STATUS,
}SANTROLL_FAULT;

typedef enum {
    SANTROLL_FUN_SOFTSTART,
    SANTROLL_FUN_MOTOR_LOCK,
    SANTROLL_FUN_HEADLIGHT
}SANTROLL_FUNCTION_STATE;

uint8_t CrcSum(uint8_t* pStart, uint8_t Len);
int ComposeSantrollCMD(uint8_t Cmd, unsigned char* pPayload, uint8_t nPayloadLen, unsigned char* pCmdString);
int ComposeGetMCInfo(uint8_t* pBuf);
int ComposeSetSpeedLimit(uint8_t* pBuf, uint8_t SpeedPercentage);
int ComposeSetUnderVolProtection(uint8_t* pBuf, uint16_t Vol);
int ComposeSetCurrentLimit(uint8_t* pBuf, uint16_t Current);
int ComposeSetSoftStart(uint8_t* pBuf, uint8_t bSoftStart);
int ComposeSwithHeadLight(uint8_t* pBuf, uint8_t bOn);
int ComposeAccOn(uint8_t* pBuf);
int ComposeConfigIOTDetection(uint8_t* pBuf, uint8_t bDetect);
int ComposeSwitchMotorLock(uint8_t* pBuf, uint8_t bLock);
int ParseSantrollPackage(uint8_t* pBuf, int BufLen, uint8_t* pPayload, int MaxPayloadLen, uint8_t* PayloadLen);
int ParseSantrollMCInfoPackage(uint8_t *pPayload, int PayloadLen);

#endif
