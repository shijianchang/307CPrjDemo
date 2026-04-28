#ifndef _RS485_TASK_H_
#define _RS485_TASK_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "c_defs.h"
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core
#include "..\utils\ringbuf.h"
#include "..\iot_protocol\modbus_protocol.h"
#include "..\iot_protocol\santroll_protocol.h"
#include "..\iot_protocol\daxiang_protocol.h"
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */
#define RS485_ACK_EVENT_BIT 1
#define RS485_TIMEOUT_MS 200



extern TaskHandle_t RS485TaskHandle;

void RS485_Task(void *argument);
void ProcessRxData(pringbuf_t RxBuf);
//char* Recv485Msg(int* pLen, int timeout);
void Send485Cmd(uint8_t *CmdStr, uint8_t Len, bool bLog);
uint8_t RS485ReadWriteReg(ModbusRWHead* Head, uint8_t* pReadReg, uint8_t* pWriteReg, uint8_t MaxWriteDataLen);
int SetStartModeToMC(StartMode Mode);
int LockMotorC5(bool bLock);
int QuerySpeedC5(void);
void MCInit(void);


#ifdef __cplusplus
}
#endif

#endif  /**/
