#ifndef _VIBR_TASK_H_
#define _VIBR_TASK_H_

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

extern TaskHandle_t VibrTaskHandle;

void Vibr_Task(void *argument);

#ifdef __cplusplus
}
#endif

#endif  /**/

