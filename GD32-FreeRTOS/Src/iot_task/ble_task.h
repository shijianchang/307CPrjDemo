#ifndef _BLE_TASK_H_
#define _BLE_TASK_H_

/**
 * Includes
 */
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

extern TaskHandle_t BleTaskHandle;

void BLE_Task(void *argument);

#ifdef __cplusplus
}
#endif

#endif  /**/
