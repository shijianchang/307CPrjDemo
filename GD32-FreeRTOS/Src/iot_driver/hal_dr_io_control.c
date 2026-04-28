/**
 * @file bsp_dr_io_control.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-03
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "..\iot_driver\bsp_dr_io_control.h"
#include "..\iot_driver\hal_dr_io_control.h"
#include "c_defs.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "..\utils\co_debug.h"
#include "..\iot_app\app_common.h"
#include "..\ota_mode\config_op.h"
bool gbInTest=false;
extern IOT_Info gIOTInfo;

FlagStatus hal_get_led_b()
{
    return gpio_output_bit_get(LED1_PIN_PORT, LED1_PIN_GPIO);
}

FlagStatus hal_get_led_r()
{
    return gpio_output_bit_get(LED2_PIN_PORT, LED2_PIN_GPIO);
}

FlagStatus hal_get_acc()
{
    return gpio_output_bit_get(ACC_EN_PIN_PORT, ACC_EN_PIN_GPIO);
}

void hal_led_b(bool sta)
{
    if (ON == sta)
    {
        LED1(OFF); //拉低点亮
    }
    else
    {
        LED1(ON);
    }
}

void hal_led_r(bool sta)
{
    if (ON == sta)
    {
        LED2(OFF); //拉低点亮
    }
    else
    {
        LED2(ON);
    }
}

void hal_wheel_lock_en(bool sta)
{
    if (ON == sta)
    {
        WHEEL_LOCK_EN(1);
    }
    else
    {
        WHEEL_LOCK_EN(0);
    }
}

void hal_acc_en(bool sta)
{
    if (sta)
    {
        ACC_EN(ON);
    }
    else
    {
        ACC_EN(OFF);
    }
    //log_debug_t("hal_acc_en~~~~~~\r\n");
    //no need to store this state, read the hw gpio to get the state directly
    ////avoid to call SaveIOTConfig unless necessary
    //if (sta&& gIOTInfo.AccStat == 0)
    //{
    //    gIOTInfo.AccStat = 1;
    //    SaveIOTConfig(&gIOTInfo);
    //}
    //else if (!sta && gIOTInfo.AccStat == 1)
    //{
    //    gIOTInfo.AccStat = 0;
    //    SaveIOTConfig(&gIOTInfo);
    //}


}

void hal_tts_pa_en(bool sta)
{
    if (ON == sta)
    {
        TTS_PA_EN(1);
    }
    else
    {
        TTS_PA_EN(0);
    }
}

void hal_bat_en(bool sta)
{
    if (ON == sta)
    {
        BAT_EN(1);
    }
    else
    {
        BAT_EN(0);
    }
}

void hal_sensor_en(bool sta)
{
    if (ON == sta)
    {
        log_debug_t("Sensor GPIO Enable\n");
        SENSOR_EN(1);
    }
    else
    {
        SENSOR_EN(0);
    }
}


void hal_lte_reset_en(bool sta)
{
    if (ON == sta)
    {
        LTE_EN(1);
    }
    else
    {
        LTE_EN(0);
    }
}

void hal_lte_reset()
{  
    if (gbInTest)
        return;
    log_info_t("Reset LTE module~~~~~~~~~~~~~~~~~~~~~\r\n");
    LTE_EN(0);
    vTaskDelay(pdMS_TO_TICKS(3000));//3s
    LTE_EN(1);
    log_info_t("Reset LTE module exit~~~~~~~~~~~~~~~~~~~~~\r\n");
}


void hal_ble_reset_en(bool sta)
{
    if (ON == sta)
    {
        BLE_EN(1);
    }
    else
    {
        BLE_EN(0);
    }
}

/**
 * @brief 蓝牙休眠控制
 *
 * @param sta 1-休眠
 */
void hal_ble_sleep_en(bool sta)
{
    if (ON == sta)
    {
        BLE_SLEEP_EN(1);
    }
    else
    {
        BLE_SLEEP_EN(0);
    }
}

BLE_STATUS hal_ble_get_status()
{
    if(gpio_input_bit_get(B40_STATUS_PIN_PORT, B40_STATUS_PIN_GPIO)>0)
    {
        return BLE_STATUS_DISCONNECTED;
    }
    else
    {
        return BLE_STATUS_CONNECTED;
    }
}
/**
 * @brief
 *
 */
void lock_status_pin_init()
{
    gpio_init(SWA_PIN_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, SWA1_PIN_GPIO);
    gpio_init(SWB_PIN_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, SWB1_PIN_GPIO);
    gpio_init(SWB_PIN_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, SWB2_PIN_GPIO);
}

/**
 * @brief hal_all_io_init
 *
 */
void hal_all_io_init()
{
    /* JTAG-DP disabled and SW-DP enabled */
    gpio_pin_remap_config(GPIO_SWJ_SWDPENABLE_REMAP, ENABLE);

    // OUTPUT
    /* configure led pin as output */
    gpio_init(LED1_PIN_PORT, GPIO_MODE_IPD,    GPIO_OSPEED_50MHZ, LED1_PIN_GPIO);
    gpio_init(LED2_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LED2_PIN_GPIO);


    gpio_init(MC665_RST_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, MC665_RST_PIN_GPIO);
    gpio_init(MC665_WAKE_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, MC665_WAKE_PIN_GPIO);

    gpio_init(B40_RST_BT_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, B40_RST_BT_PIN_GPIO);
    gpio_init(B40_MODE_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, B40_MODE_PIN_GPIO);
    gpio_init(B40_SLEEP_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, B40_SLEEP_PIN_GPIO);

    // SWAB 12
    // gpio_init(SWA2_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, SWA2_PIN_GPIO);
    //BATTERY & Helmet lock
    lock_status_pin_init();

    //TTS PA CONTROL pin
     gpio_init(PA_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, PA_PIN_GPIO);

    // BAT_EN
    gpio_init(BAT_EN_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BAT_EN_PIN_GPIO);
    // hal_bat_en(ON); //TODO 拉高会复位主芯片
    // ACC EN
    gpio_init(ACC_EN_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, ACC_EN_PIN_GPIO);
    // lock
    gpio_init(LOCK_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LOCK_PIN_GPIO);
    // hal_lock_en(0);
    // sensor on
    gpio_init(SENSOR_ON_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, SENSOR_ON_PIN_GPIO);
    log_debug_t("Sensor GPIO Init\r\n");
    // INPUT floating
    gpio_init(B40_STATUS_PIN_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, B40_STATUS_PIN_GPIO);
    gpio_init(B40_SLEEPOK_PIN_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, B40_SLEEPOK_PIN_GPIO);

    //hal_led_b(OFF);
    hal_led_r(OFF);

}
