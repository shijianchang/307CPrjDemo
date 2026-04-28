#ifndef _IO_CON_TASK_H_
#define _IO_CON_TASK_H_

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


extern TaskHandle_t KEYTaskHandle;

void Task_KEY(void *argument);

#ifdef __cplusplus
}
#endif

#endif  /**/
