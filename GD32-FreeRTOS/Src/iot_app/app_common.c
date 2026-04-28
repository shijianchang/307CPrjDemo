/**
 * @file app_common.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-16
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "app_common.h"
#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "queue.h"
#include "timers.h"
#include "co_debug.h"
#include "..\utils\utility.h"
#include "..\ota_mode\config_op.h"
#define QUEUE_LEN 10  /* 队列的长度，最大可包含多少个消息 */
#define QUEUE_SIZE 32 /* 队列中每个消息大小（字节） */

timer_param g_timer_param;

// MSG
QueueHandle_t modemQueueHandle;
QueueHandle_t MqttQueueHandle;
QueueHandle_t RS485QueueHandle;

// QueueHandle_t bleQueueHandle;
// QueueHandle_t rs485QueueHandle;
// QueueHandle_t gsensorQueueHandle;

// softtimer
TimerHandle_t Swtmr1_Handle = NULL;
TimerHandle_t SwtmrMT_Handle = NULL;
TimerHandle_t SwtmrMT2_Handle = NULL;
TimerHandle_t SwtmrAT_Send_Handle = NULL;
TimerHandle_t SwtmrAT_GPS_Handle = NULL;
TimerHandle_t SwtmrAT_OTA_Handle = NULL;

extern IOT_Info gIOTInfo;
extern uint8_t gRebootCount;
extern uint8_t gFaultRecords[10];
extern uint8_t gCurFaultIndex;

void AbnormalRebootDetection()
{
    ReadIOTConfig(&gIOTInfo);
    gRebootCount = gRebootCount + 1;
    if (gCurFaultIndex >= sizeof(gFaultRecords))
        gCurFaultIndex = 0;
    if (rcu_flag_get(RCU_FLAG_EPRST) == SET)
    {
        gFaultRecords[gCurFaultIndex++] = 0x21;
        dump_hex(gFaultRecords, sizeof(gFaultRecords));
        log_debug("+++++++++++++++++++++external PIN reset+++++++++++++++++\r\n");
    }


    if (rcu_flag_get(RCU_FLAG_PORRST) == SET)
    {
        gFaultRecords[gCurFaultIndex++] = 0x22;
        dump_hex(gFaultRecords, sizeof(gFaultRecords));
        log_debug("+++++++++++++++++++++power reset+++++++++++++++++++++ \r\n");
    }

    if (rcu_flag_get(RCU_FLAG_SWRST) == SET)
    {
        gFaultRecords[gCurFaultIndex++] = 0x23;
        dump_hex(gFaultRecords, sizeof(gFaultRecords));
        log_debug("+++++++++++++++++++++software reset reset+++++++++++++++++++++\r\n");
    }

    if (rcu_flag_get(RCU_FLAG_FWDGTRST) == SET)
    {
        gFaultRecords[gCurFaultIndex++] = 0x24;
        dump_hex(gFaultRecords, sizeof(gFaultRecords));
        log_debug("+++++++++++++++++++++FWDGT reset +++++++++++++++++++++\r\n");
    }

    if (rcu_flag_get(RCU_FLAG_WWDGTRST) == SET)
    {
        gFaultRecords[gCurFaultIndex++] = 0x25;
        dump_hex(gFaultRecords, sizeof(gFaultRecords));
        log_debug("+++++++++++++++++++++WWDGT reset+++++++++++++++++++++\r\n");
    }
    /* clear reset flags */
    rcu_all_reset_flag_clear();
    SaveIOTConfig(&gIOTInfo);
}


void app_common()
{
    taskENTER_CRITICAL(); //进入临界区

    /* 创建 Queue */
    modemQueueHandle = xQueueCreate((UBaseType_t)QUEUE_LEN, (UBaseType_t)sizeof(dma_idx));
    if (NULL == modemQueueHandle)
    {
        log_error_t("create modemQueueHandle failed!\r\n");
    }

    RS485QueueHandle = xQueueCreate((UBaseType_t)QUEUE_LEN, (UBaseType_t)sizeof(uint32_t));//rs485_rx_count
    if (NULL == RS485QueueHandle)
    {
        log_error_t("create RS485QueueHandle failed!\r\n");
    }

    MqttQueueHandle = xQueueCreate((UBaseType_t)MQTT_QUEUE_LEN, (UBaseType_t)sizeof(uint8_t));
    if (NULL == MqttQueueHandle)
    {
        log_error_t("create MqttQueueHandle failed!\r\n");
    }



    /* 创建 timer */
    //SwtmrAT_Send_Handle = xTimerCreate((const char *)"ATSTimer",
    //                                   (TickType_t)5000,      /*定时器周期 1000(tick) */
    //                                   (UBaseType_t)pdFALSE,  /* 周期模式 */
    //                                   (void *)E_DELAY_AT_ID, /*为每个计时器分配一个索引的唯一 ID */
    //                                   (TimerCallbackFunction_t)delay_send_at_timer_callback);
    //if (SwtmrAT_Send_Handle != NULL)
    //{
    //    // xTimerStart(SwtmrAT_Send_Handle, 0); //开启周期定时器
    //}
    //else
    //{
    //    log_error_t("SwtmrAT_Send_Handle create failed\r\n");
    //}

    //SwtmrAT_GPS_Handle = xTimerCreate((const char *)"GPSTimer",
    //                                  (TickType_t)10000,    /*定时器周期 1000(tick) */
    //                                  (UBaseType_t)pdTRUE, /* 周期模式 */
    //                                  (void *)E_AT_GPS_ID,  /*为每个计时器分配一个索引的唯一 ID */
    //                                  (TimerCallbackFunction_t)delay_send_at_timer_callback);
    //if (SwtmrAT_GPS_Handle != NULL)
    //{

    //}
    //else
    //{
    //    log_error_t("SwtmrAT_GPS_Handle create failed\r\n");
    //}

    //SwtmrAT_OTA_Handle = xTimerCreate((const char *)"GPSTimer",
    //                                  (TickType_t)10000,    /*定时器周期 1000(tick) */
    //                                  (UBaseType_t)pdTRUE, /* 周期模式 */
    //                                  (void *)E_AT_OTA_ID,  /*为每个计时器分配一个索引的唯一 ID */
    //                                  (TimerCallbackFunction_t)delay_send_at_timer_callback);
    //if (SwtmrAT_OTA_Handle != NULL)
    //{

    //}
    //else
    //{
    //    log_error_t("SwtmrAT_OTA_Handle create failed\r\n");
    //}

    taskEXIT_CRITICAL(); //退出临界区
}
