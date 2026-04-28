/**
 * @file ble_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-03
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core
#include "co_debug.h"

#include "gd32f30x.h"
#include "..\iot_driver\hal_dr_io_control.h"
#include "..\iot_driver\bsp_dr_io_control.h"
#include "..\iot_driver\bsp_dr_ble_uart.h"
#include "..\iot_driver\hal_dr_rtc.h"
#include "..\utils\utility.h"
#include "..\iot_driver\bsp_dr_lte_uart.h"
#include "..\iot_driver\hal_dr_motor.h"
#include "..\iot_app\at_cli.h"
#include "..\iot_app\app_common.h"
#include  "..\utils\utility.h"

TaskHandle_t BleTaskHandle;
uint32_t gToken = 0;


#define BLE_TX_BUF_SIZE  128
static uint8_t ble_tx_buf[BLE_TX_BUF_SIZE];  //lte AT指令的最大长度

extern IOT_Info         gIOTInfo;
extern LTE_STATE        gLteCurrentState;
static void ble_wakeup(E_BLE_STATUS mode)
{
    if(mode == E_WAKEUP)
    {
        //退出休眠 SLEEP 低
        // gpio_bit_reset(B40_SLEEP_PIN_PORT,B40_SLEEP_PIN_GPIO);
        hal_ble_reset_en(0);
    }
    else
    {
        // gpio_bit_set(B40_SLEEP_PIN_PORT,B40_SLEEP_PIN_GPIO);
        hal_ble_reset_en(1);
    }
}

/**
 * @brief 复位ble 上电不需要复位
 *
 */
//static void ble_reset()
//{
    // gpio_bit_reset(B40_RST_BT_PIN_PORT,B40_RST_BT_PIN_GPIO);
    // vTaskDelay(10);
    // gpio_bit_set(B40_RST_BT_PIN_PORT,B40_RST_BT_PIN_GPIO);
    // vTaskDelay(10);
//}
/**
 * @brief
 * ble_wakeup
 * @param mode 0-TR 1-AT
 */
static void ble_mode_init(uint8_t mode)
{
    ble_wakeup(E_WAKEUP);

    // 模块启动时，默认为透传模式。透传模式下，将第18引脚PC5 MODE输入短暂低电平(0.5～3s)，模块将退出透传切换到AT命令模式。
    // 配置蓝牙工作模式 AT OR TR  mode 1000ms low
    if(E_BLE_MODE_TR == mode)
    {
        log_info_t("BLE_MODE_TR\r\n");
    }
    else if(E_BLE_MODE_AT == mode)
    {
        log_info_t("B40 MODE LOW\r\n");
        gpio_bit_reset(B40_MODE_PIN_PORT,B40_MODE_PIN_GPIO);
        vTaskDelay(1000);
        log_info_t("B40 MODE HIGH\r\n");
        gpio_bit_set(B40_MODE_PIN_PORT,B40_MODE_PIN_GPIO);
        log_info_t("BLE_MODE_AT\r\n");
    }
}

extern __IO uint8_t ble_rx_count;
extern uint8_t blerxbuffer[BSP_BLE_RX_BUF_SIZE];
bool motor_flag = false;
bool bGetMac = true, bSetName= true,bSetManufactory= true,bSetTR= true;
/**
 * @brief background task
 *
 * @param argument
 */
void BLE_Task(void *argument)
{
    char buff[32] = {0};
    
   // uint32_t last_tick = 0;
    ble_mode_init(E_BLE_MODE_AT);
    vTaskDelay(1000);
    strcpy(buff, "AT+MAC=?\r\n");
    hal_ble_uart_send(buff, strlen(buff));
    char TokenStr[20] = { 0 };
    static char Section[50] = { 0 };
    int  SectionLen=0;
    //ble_mode_init(E_BLE_MODE_TR);

    memset(ble_tx_buf, 0x0, BLE_TX_BUF_SIZE);
    // memcpy(ble_tx_buf, "AT+VER?\r\n",BLE_TX_BUF_SIZE);

    while (1)
    {
        /* code */
        gTaskAliveMonitor.BleTaskCount++;
        
        if (ble_rx_count > 0)
        {
            // memcpy(sgCmdBuffer,blerxbuffer,ble_rx_count);
            log_debug_t("=====ble_rx_count=%d=======\r\n", ble_rx_count);
            dump_hex(blerxbuffer, ble_rx_count);
            sprintf(TokenStr, "TOKEN=%2x", gToken);

            if (bSetTR || strstr(blerxbuffer,"AT+TOKEN")!=NULL) //AT mode
            {
                if (AT_cmd_parse((char*)blerxbuffer)) //debug AT
                {
                    log_debug_t("cmd match\r\n");
                }
                else //TR BLE->LTE
                {
                    /* blerxbuffer[ble_rx_count++] = '\r';
                     blerxbuffer[ble_rx_count] = '\n';
                     hal_lte_uart_send(blerxbuffer, ble_rx_count+2);
                     log_debug_array_ex("send to lte: ",blerxbuffer,ble_rx_count+2);          */
                }
            }
            else if ((SectionLen = GetSection((char*)blerxbuffer, Section, sizeof(Section)-1, 0, ";", true)) > 0)//TR mode
            {
                if (memstrstr(Section, SectionLen, TokenStr, strlen(TokenStr)) != NULL)
                {
                    log_debug_t("~~~~~~~Token match, %s == %s~~~~~~~~~\r\n", Section, TokenStr);
                    memset(Section, 0, sizeof(Section));
                    if ((SectionLen = GetSection((char*)blerxbuffer, Section, sizeof(Section)-1, 1, ";", true)) > 0)
                    {
                        if (AT_cmd_parse(Section)) //debug AT
                        {
                            log_debug_t("cmd match\r\n");
                        }
                        else //TR BLE->LTE
                        {
                            /* blerxbuffer[ble_rx_count++] = '\r';
                             blerxbuffer[ble_rx_count] = '\n';
                             hal_lte_uart_send(blerxbuffer, ble_rx_count+2);
                             log_debug_array_ex("send to lte: ",blerxbuffer,ble_rx_count+2);          */
                        }
                    }
                }
                else
                {
                    log_debug_t("~~~~~~~Token not match, %s != %s~~~~~~~~~\r\n", Section, TokenStr);
                }
            }


            ble_rx_count = 0;
            memset(blerxbuffer, 0, sizeof(blerxbuffer));
        }
        
        if (bGetMac == false)
        {
            if (bSetName == true)
            {
                memset(buff, 0, sizeof(buff));
                if (gIOTInfo.ViechleModel == VIECHLE_C5)
                    sprintf(buff, "AT+NAME=XC_C5_%s\r\n", gLteCurrentState.MAC + 6);//skip the previous 3 bytes
                else if (gIOTInfo.ViechleModel == VIECHLE_C7)
                    sprintf(buff, "AT+NAME=XC_C7_%s\r\n", gLteCurrentState.MAC + 6);//skip the previous 3 bytes
                else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
                    sprintf(buff, "AT+NAME=XC_MOPED_%s\r\n", gLteCurrentState.MAC + 6);//skip the previous 3 bytes
								else if(gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
									  sprintf(buff, "AT+NAME=XC_DAXIANG_%s\r\n", gLteCurrentState.MAC + 6); //skop the previous 3 bytes
                hal_ble_uart_send(buff, strlen(buff));
                log_debug_t("\r\n set ble name %s\r\n", buff);
            }
            else if (bSetManufactory == true)
            {
                memset(buff, 0, sizeof(buff));
                sprintf(buff, "AT+ADVDATA=%s\r\n", gLteCurrentState.MAC);//set the manufactory data
                hal_ble_uart_send(buff, strlen(buff));
                log_debug_t("\r\n set ble manufactory data %s\r\n", buff);
                vTaskDelay(100);
            }
            else if (bSetTR == true)
            {
                memset(buff, 0, sizeof(buff));
                strncpy(buff, "AT+TS=1\r\n", 9); //enter transparent mode
                hal_ble_uart_send(buff, strlen(buff));
                log_debug_t("\r\n Enter BLE transparent mode\r\n");
            }
        }

        //check if BLE connected
        if (hal_ble_get_status() == BLE_STATUS_CONNECTED )
        {
            if (gToken == 0)
            {
                gToken = rtc_time_get()* rand();
                log_debug_t("~~~~~~~~~~~~new token is %2x~~~~~~~~~~\r\n", gToken);
            }
           
        }
        else
        {
            gToken = 0;
            //log_debug_t("~~~~~~~~~~~~Token released~~~~~~~~~~\r\n");
        }
        vTaskDelay(200);
    }
}

