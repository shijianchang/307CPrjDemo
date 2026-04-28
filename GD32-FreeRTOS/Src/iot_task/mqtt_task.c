/**
 * @file mqtt_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */
#include "gd32f30x.h"
#include "mqtt_task.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "co_debug.h"
#include "bsp_dr_lte_uart.h"
#include "c_defs.h"
#include "bsp_dr_ble_uart.h"
#include "..\iot_app\app_common.h"
#include "app_sm.h"
#include "app_ota.h"
#include "..\iot_driver\hal_dr_rtc.h"

TaskHandle_t MQTT_TaskHandle;
mqtt_msg                gMqttMsg[MQTT_QUEUE_LEN];

/**
 * @brief
 *
 * @param argument
 */
void HANDLE_MQTT_Task(void *argument)
{
    BaseType_t xReturn = pdFALSE;

  //  static mqtt_msg mqttMsg = {0};
    uint8_t Slot = 0;
    while (1)
    {
        xReturn = xQueueReceive(MqttQueueHandle,  /* 消息队列的句柄 */
                                &Slot,         /* 发送的消息内容 */
                                portMAX_DELAY);   /* 等待时间 一直等 */
        if (pdTRUE == xReturn)
        {
            gTaskAliveMonitor.MQTTRecvTaskTime = rtc_time_get();
            //log_error_t("[HANDLE_MQTT_Task]recv msg: len=%d, slot=%d.============================\n", gMqttMsg[Slot].len,Slot);

            HandleMqttMsg((uint8_t*)gMqttMsg[Slot].msg, gMqttMsg[Slot].len);
            gMqttMsg[Slot].bUsed = false;

            //log_debug_t("MQTT Msg queue %d freed!!!!!\r\n", Slot);

            gTaskAliveMonitor.MQTTRecvTaskTime = 0;
        }
        else
        {
            log_error_t("[HANDLE_MQTT_Task]error 0x%lx\n", xReturn);
        }

        vTaskDelay(10);
    }

}

