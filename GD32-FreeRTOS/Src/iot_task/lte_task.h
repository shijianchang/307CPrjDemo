#ifndef _LTE_TASK_H_
#define _LTE_TASK_H_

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


//extern TaskHandle_t LTETaskHandle;
extern TaskHandle_t LTE_STATE_MACHINE_TaskHandle;


//void Task_LTE(void *argument);
void LTE_STATE_MACHINE_TASK(void *argument);
#ifdef __cplusplus
}
#endif

#endif /* _VERSION_H_ */
