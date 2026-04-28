/**
 * @file main.c
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */

// # include <stdio.h>
// # include <stdlib.h>

#include "gd32f30x.h"
#include <stdio.h>
#include "systick.h"

#include "hal_dr_clock.h"
#include "hal_dr_hw.h"
#include "debug_uart.h"

#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>

#include "lte_task.h"
#include "led_task.h"
#include "io_control_task.h"
#include "bg_task.h"
#include "lte_recv_task.h"
#include "ble_task.h"
#include "rs485_task.h"
#include "test_task.h"
#include "tts_task.h"
#include "mqtt_task.h"
#include "app_sm.h"
#include "..\Src\iot_driver\interface_driver.h"
#include "co_debug.h"
#include "vibr_task.h"

TaskHandle_t APPMain_TaskHandle;
void app_main(void *argument);
extern void app_common(void);

/*----------------------------------------------------------------------------
 *      Main: Initialize and start the application
 *---------------------------------------------------------------------------*/
void app_main(void *argument)
{
    // TODO 优先级设置 值越小 优先级越低 任务名字字符串最大长度10
    FWDGT_Init();
    if (xTaskCreate(Task_BG, " BGTask", 256, NULL, tskIDLE_PRIORITY + 3, &BGTaskHandle) != pdPASS)
    {
        /* The task created failed.*/
        log_error("xTaskCreate BGTask failed\r\n");
    }

    if (xTaskCreate(VEHICLE_STATE_MACHINE_TASK, "VehicleStateTask", 512, NULL, tskIDLE_PRIORITY + 4, &VehicleTaskHandle) != pdPASS)
    {
        /* The task created failed.*/
        log_error("xTaskCreate BGTask failed\r\n");
    }

    if (xTaskCreate(LTE_RECV_Task, "LTERTask", 256, NULL, tskIDLE_PRIORITY + 5, &LTE_RECV_TaskHandle) != pdPASS)
    {
        log_error("xTaskCreate LTERecvTask failed\r\n");
    }

      if (xTaskCreate(LTE_STATE_MACHINE_TASK, "LTESTATETask", 384, NULL, tskIDLE_PRIORITY + 4, &LTE_STATE_MACHINE_TaskHandle) != pdPASS)
    {

        log_error("xTaskCreate LTESTATETask failed\r\n");
    }

    if (xTaskCreate(GPS_STATE_MACHINE_TASK, "GPSSTATETask", 384, NULL, tskIDLE_PRIORITY + 3, &GPS_STATE_MACHINE_TaskHandle) != pdPASS)
    {
        /* The task created failed.*/
        log_error("xTaskCreate GPESTATETask failed\r\n");
    }

    if (xTaskCreate(BLE_Task, "BLETask", 256, NULL, tskIDLE_PRIORITY + 2, &BleTaskHandle) != pdPASS)
    {
        /* The task created failed.*/
        log_error("xTaskCreate BLETask failed\r\n");
    }

    if (xTaskCreate(RS485_Task, "485Task", 256, NULL, tskIDLE_PRIORITY + 3, &RS485TaskHandle) != pdPASS)
    {
        /* The task created failed.*/
        log_error("xTaskCreate 485Task failed\r\n");
    }

    if (xTaskCreate(HANDLE_MQTT_Task, "MQTTTask", 512, NULL, tskIDLE_PRIORITY + 4, &MQTT_TaskHandle) != pdPASS)
    {
       //The task created failed.
       log_error("xTaskCreate MQTTTask failed\r\n");
    }

    if (xTaskCreate(OTA_STATE_MACHINE_TASK, "OtaStateTask", 256, NULL, tskIDLE_PRIORITY + 5, &OtaTaskHandle) != pdPASS)
    {
        /* The task created failed.*/
        log_error("xTaskCreate OTATask failed\r\n");
    }

    //if (xTaskCreate(Vibr_Task, "VirbTask", 256, NULL, tskIDLE_PRIORITY + 2, &VibrTaskHandle) != pdPASS)
    //{
    //    /* The task created failed.*/
    //    log_error("xTaskCreate VirbTask failed\r\n");
    //}

    // vTaskDelay (portMAX_DELAY);
    /* delete self task */
   // vTaskDelete(NULL);
    
    uint16_t Interval = 0;
    static TASK_ALIVE LastTaskAlive = { 0 };
    uint16_t Result = 0;
    static char Prompt[30] = { 0 };
    memset(&gTaskAliveMonitor,0,sizeof(TASK_ALIVE));
    while (1)
    {
        if (Interval++ > 300) //15s
        {
            Interval = 0;
            
            if ((Result = CheckTaskAlive(&LastTaskAlive)) != 0)
            {
                sprintf(Prompt, "编号%d任务阻塞", Result);
                log_debug_t("Task block, Result=%d\n",Result);
                log_debug(Prompt);
                PlayVoiceTTS(Prompt,1);
                for (int i = 0; i < 3; i++) //feed the dog, delay 3s
                {
                    FWDGT_Reload();
                    vTaskDelay(1000);
                }
                
                RebootSystem(4);
            }
            memcpy(&LastTaskAlive, &gTaskAliveMonitor, sizeof(TASK_ALIVE));
        }
        //log_debug_t("+++++++Interval = %d +++++++++++=\n",Interval);
        FWDGT_Reload();
        vTaskDelay(100);

    }
}

#define HID_IAP
#define HID_IAP_A

/**
 * @brief main
 *
 * @return int
 */
int main(void)
{
#ifdef HID_IAP
    /* Soft :GD32 MCU HID IAP Programmer, Bootloader Size :8KB */
    /* if use HID bootloader ,set ROM start addr 0x8002000 && set vector */
    /* if not use HID bootloader ,set ROM start addr 0x8000000 && Comment out the following code */
#ifdef HID_IAP_A
    nvic_vector_table_set(NVIC_VECTTAB_FLASH, 0x8000);
#else
    nvic_vector_table_set(NVIC_VECTTAB_FLASH, 0x21000);
#endif

#endif
    

    SystemCoreClockUpdate();

    hal_system_peripheral_clock_enable();

    hal_hw_init(); // 硬件初始化
    lte_init();
    //debug_uart_config(); // FOR DEBUG uart1 这里重新配置了uart1...导致UART1接收失败...

    // app_init(); //TODO 初始化一些全局变量 配置等

    SEGGER_RTT_SetTerminal(1);
    log_info("/****************************************/\r\n");
    log_info("version : %d.%d\r\n", MAJOR_VERSION, MINOR_VERSION);
    log_info(VERSION_STRING);
    log_info("/****************************************/\r\n");
    
    if (xTaskCreate(app_main, "app_main", 384, NULL, tskIDLE_PRIORITY + 1, &APPMain_TaskHandle) != pdPASS)
    {
        /* The task created failed.*/
        log_error("xTaskCreate app_main failed!\r\n");
    }

    app_common();

    vTaskStartScheduler();

    while (1)
    {
    }
}

void vApplicationStackOverflowHook( TaskHandle_t xTask, char * pcTaskName )
{
	 log_debug_t("++++++++++++++++++++++++++++++++++Stack Overflow, task=%d, %s+++++++++++++\n",xTask,pcTaskName);
}

