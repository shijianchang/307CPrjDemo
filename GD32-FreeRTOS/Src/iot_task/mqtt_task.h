#ifndef _MQTT_TASK_H_
#define _MQTT_TASK_H_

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
extern TaskHandle_t MQTT_TaskHandle;


void HANDLE_MQTT_Task(void *argument);


#ifdef __cplusplus
}
#endif

#endif  /**/
