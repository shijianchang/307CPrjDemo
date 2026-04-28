/**
 * @file hal_dr_hw.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "hal_dr_hw.h"
#include "bsp_dr_io_control.h"
#include "hal_dr_io_control.h"
#include "bsp_dr_lte_uart.h"
#include "bsp_dr_ble_uart.h"
#include "bsp_dr_rs485_uart.h"
#include "hal_dr_motor.h"
#include "hal_dr_iic.h"
#include "hal_dr_adc.h"
#include "hal_dr_rtc.h"
#include "..\iot_driver\hal_dr_wtd.h"

/**
 * @brief
 *
 */
void hal_hw_init()
{
    hal_all_io_init();
    hal_lte_reset_en(1);
    hal_bat_en(1);
    hal_lte_uart_init();
    hal_ble_uart_init();
    hal_rs485_uart_init();

    hal_motor_init();
    hal_ADC_init();

    hal_sensor_en(1);

    //hal_IIC_init();

    hal_rtc_init();
}
