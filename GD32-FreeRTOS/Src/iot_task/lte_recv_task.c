/**
 * @file lte_recv_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */
#include "gd32f30x.h"
#include "lte_recv_task.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "co_debug.h"
#include "bsp_dr_lte_uart.h"
#include "c_defs.h"
#include "bsp_dr_ble_uart.h"
#include "..\iot_app\app_common.h"
#include "..\iot_app\app_sm.h"
#include "app_ota.h"
#include "..\iot_driver\hal_dr_rtc.h"

TaskHandle_t LTE_RECV_TaskHandle;


/**
 * @brief
 *
 * @param argument
 */
void LTE_RECV_Task(void *argument)
{
    BaseType_t xReturn = pdFALSE;
    static dma_idx Receive_DMA_Idx;
    char *lte_info;
    char * pPackageStart = NULL;
    int PackageLen = 0;
    char* pNewStart = NULL;
    LTE_SM_AT_CMD ATCmd = NONE, NextATCmd=NONE;
    while (1)
    {
//        int FreeStack = uxTaskGetStackHighWaterMark(NULL);
//        log_debug_t("+++++++FreeStack in LTE_RECV_Task=%d++++++++++++++++\n", FreeStack); //to do, do not use the scanf, write the parse code by ourselves
        xReturn = xQueueReceive(modemQueueHandle, /* 消息队列的句柄 */
                                &Receive_DMA_Idx, /* 发送的消息内容 */
                                portMAX_DELAY);   /* 等待时间 一直等 */
        if (pdTRUE == xReturn)
        {
            gTaskAliveMonitor.LteRecvTaskTime= rtc_time_get();
            lte_info = lte_uart_dma[Receive_DMA_Idx.index]; //to do, add ring buffer, in case the data break up

            if (rgu_state == OTA_PROCESS)
            {
                if (Receive_DMA_Idx.buff_len > 0)
                    lte_ota_process(lte_info, Receive_DMA_Idx.buff_len);
            }
            else if (rgu_state == NORMAL)
            {
                if (Receive_DMA_Idx.buff_len > 0)
                {
                    pPackageStart = lte_info;
                    PackageLen = Receive_DMA_Idx.buff_len;

                    if (PackageLen < 1000) //the GPS data sometimes are too long, log_debug_t will cause the gLteCurrentState.LteState corruption
                    {
                        log_debug_t("datalen=%d:{Recv info: ", Receive_DMA_Idx.buff_len);
                        dump_context((uint8_t *)lte_info, Receive_DMA_Idx.buff_len);
                    }
                    else
                        log_debug_t("Received datalen=%d\r\n", Receive_DMA_Idx.buff_len);

                   
                    while ((ATCmd=ParseATRecvPackage(pPackageStart, PackageLen,&pNewStart)) != NONE)
                    {
                        //find next package
                        NextATCmd = ParseATRecvPackage(pNewStart + 3, PackageLen - (pNewStart + 3 - pPackageStart), &pNewStart);
                        if (NextATCmd != NONE    &&
                            NextATCmd != RESP_OK &&
                            NextATCmd != RESP_ERR
                            )
                        {
                            log_debug_t("ATCmd=%d, start pos=%d, length=%d \r\n", ATCmd, pPackageStart - lte_info, pNewStart - pPackageStart);
                            lte_sm_process(ATCmd,pPackageStart, pNewStart - pPackageStart);
                            
                            PackageLen = PackageLen - (pNewStart - pPackageStart);
                            pPackageStart = pNewStart;
                            log_debug_t("new start pos=%d, new length=%d \r\n", pPackageStart- lte_info, PackageLen);
                        }
                        else
                        {
                            log_debug_t("ATCmd=%d, start pos=%d, length=%d \r\n", ATCmd, pPackageStart - lte_info, PackageLen);
                            lte_sm_process(ATCmd,pPackageStart, PackageLen);
                           
                            break;
                        }
                        vTaskDelay(200);
                    }
                    
                }
            }

            memset(lte_uart_dma[Receive_DMA_Idx.index], 0, LTE_UART_MAXLEN); // mark it as free.
            gTaskAliveMonitor.LteRecvTaskTime = 0;
        }
        else
        {
            log_error_t("\r\n\r\nLTE_RECV_Task error 0x%lx\r\n\r\n", xReturn);
        }

        vTaskDelay(10);
    }
}

