/**
 * @file io_control_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core


TaskHandle_t KEYTaskHandle;


/**
 * @brief
 *
 * @param argument
 */
void Task_KEY(void *argument)
{

    while(1)
    {
        vTaskDelay(10);
    }
}
