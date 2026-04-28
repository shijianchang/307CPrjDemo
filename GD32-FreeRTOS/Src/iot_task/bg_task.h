#ifndef _BG_H_
#define _BG_H_

/**
 * Includes
 */
#include "c_defs.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

#define ALERT_INTERVAL_MS 10000
#define OTA_TIMEOUT       320


extern TaskHandle_t BGTaskHandle;
extern TaskHandle_t VehicleTaskHandle;
extern TaskHandle_t OtaTaskHandle;

void Task_BG(void *argument);
void VEHICLE_STATE_MACHINE_TASK(void *argument);
void OTA_STATE_MACHINE_TASK(void *argument);
int UpdateSystemTime(void);
int LockCheck(void);
int UnLockCheck(void);
int LockVehicle(void);
int UnLockVehicle(void);
bool CheckIllegalMovement(void);
int CheckMovement(void);
#ifdef __cplusplus
}
#endif

#endif  /**/
