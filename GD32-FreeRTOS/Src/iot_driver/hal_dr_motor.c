/**
 * @file hal_dr_motor.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-05
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "hal_dr_motor.h"
#include "bsp_dr_io_control.h"


#define INA_H gpio_bit_set(HR_INA_PIN_PORT,HR_INA_PIN_GPIO)
#define INA_L gpio_bit_reset(HR_INA_PIN_PORT,HR_INA_PIN_GPIO)
#define INB_H gpio_bit_set(HR_INB_PIN_PORT,HR_INB_PIN_GPIO)
#define INB_L gpio_bit_reset(HR_INB_PIN_PORT,HR_INB_PIN_GPIO)

#define INA1_H gpio_bit_set(HR_INA1_PIN_PORT,HR_INA1_PIN_GPIO)
#define INA1_L gpio_bit_reset(HR_INA1_PIN_PORT,HR_INA1_PIN_GPIO)
#define INB1_H gpio_bit_set(HR_INB1_PIN_PORT,HR_INB1_PIN_GPIO)
#define INB1_L gpio_bit_reset(HR_INB1_PIN_PORT,HR_INB1_PIN_GPIO)

void hal_motor_stop()
{
    INA_L;
    INB_L;
}

void hal_motor_break()
{
    INA_H;
    INB_H;
}

void hal_motor_forward()
{
    INA_H;
    INB_L;
}

void hal_motor_reverse()
{
    INA_L;
    INB_H;
}
// TODO 电平持续时间需要计算
// motor 1
void hal_motor1_stop()
{
    INA1_L;
    INB1_L;
}

void hal_motor1_break()
{
    INA1_H;
    INB1_H;
}

void hal_motor1_forward()
{
    INA1_H;
    INB1_L;
}

void hal_motor1_reverse()
{
    INA1_L;
    INB1_H;
}

void hal_motor_init()
{
    gpio_init(HR_INA_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, HR_INA_PIN_GPIO);
    gpio_init(HR_INB_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, HR_INB_PIN_GPIO);

    gpio_init(HR_INA1_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, HR_INA1_PIN_GPIO);
    gpio_init(HR_INB1_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, HR_INB1_PIN_GPIO);

    hal_motor_stop();
    hal_motor1_stop();
}

