#ifndef _LTE_RECV_TASK_H_
#define _LTE_RECV_TASK_H_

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
extern TaskHandle_t LTE_RECV_TaskHandle;


void LTE_RECV_Task(void *argument);


#ifdef __cplusplus
}
#endif

#endif  /**/


