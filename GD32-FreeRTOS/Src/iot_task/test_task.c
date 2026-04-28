/**
 * @file test_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-05
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "co_debug.h"

#include "gd32f30x.h"
#include "test_task.h"
#include "utility.h"

#include "bsp_dr_io_control.h"
#include "hal_dr_adc.h"
#include "hal_dr_iic.h"

#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "bsp_dr_rs485_uart.h"
#include "mir3da_standard.h"

#include "hal_dr_io_control.h"
#include "..\iot_driver\interface_driver.h"

TaskHandle_t TestTaskHandle;

#define TEST_IO_CONTROL_ON 0
#define TEST_ADC_ON 0
#define TEST_IIC_GSENSOR_ON 0
#define TEST_cJSON_ON 0
#define TEST_RTC_ON 0
#define TEST_WHEEL_ON 0
#define TEST_RS485_ON 0

#define TEST_LOWPOWER_ON 0
#define TEST_LOCK_STATUS 0

#if TEST_LOWPOWER_ON
void EXTI0_IRQHandler(void)
{
    if(exti_interrupt_flag_get(EXTI_0) != RESET)
    {
        exti_interrupt_flag_clear(EXTI_0);
    }
}

void lowpower_init()
{
    /* 配置PA0为唤醒引脚，使用EXTI唤醒模式 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);
    
    gpio_init(GPIOA, GPIO_MODE_IPD, GPIO_OSPEED_50MHZ, GPIO_PIN_0);
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOA, GPIO_PIN_SOURCE_0);
    exti_init(EXTI_0, EXTI_INTERRUPT, EXTI_TRIG_BOTH);
    nvic_irq_enable(EXTI0_IRQn, 5, 0);
}

void lowpower_leave()
{
    log_debug_t("lowpower_leave()");
}

void lowpower_entry()
{
    log_debug_t("lowpower_entry After 10s...");
    vTaskDelay(10000); // 5s
    log_debug_t("lowpower_entry shut down ble lte...");
    hal_lte_reset_en(0);
    hal_ble_sleep_en(1);

    hal_led_r(0);
    hal_led_g(0);
    //hal_led_b(0);

    lowpower_init();

    // log_debug_t("\r\nMCU pmu_to_standbymode start...\r\n");
    // vTaskDelay(1000);
    // pmu_to_standbymode(PMU_LDO_LOWPOWER);
    // log_debug_t("\r\nMCU pmu_to_standbymode exit...\r\n");

    log_debug_t("\r\nMCU pmu_to_deepsleepmode start...\r\n");
    vTaskDelay(1000);
    pmu_to_deepsleepmode(PMU_LDO_LOWPOWER, WFI_CMD);
    log_debug_t("\r\nMCU pmu_to_deepsleepmode exit...\r\n");

    lowpower_leave();

}

#endif

#if TEST_RS485_ON
static uint8_t rs485_buf_s[100] = {0};
void test_rs485()
{
    for (int i = 0; i < 20; i++)
        rs485_buf_s[i] = 'A';
    // log_debug_t("485 s: [%s]\r\n",rs485_buf_s);
    hal_rs485_uart_send(rs485_buf_s, strlen(rs485_buf_s));
}
#endif

#if TEST_WHEEL_ON
#define COUNT_INTERVAL_MS 1000  // 脉冲计数时间间隔，单位毫秒
#define DETECT_INTERVAL_MS 3000 // 脉冲检测时间间隔，单位毫秒

volatile uint32_t g_pulse_count = 0;

void EXTI1_IRQHandler(void)
{
    if (RESET != exti_interrupt_flag_get(EXTI_1))
    {
        g_pulse_count++;
        exti_interrupt_flag_clear(EXTI_1);
    }
}
enum
{
    E_WHEEL_IDLE,
    E_WHEEL_RUNNING
};
uint8_t g_wheel_status = E_WHEEL_IDLE;
uint32_t last_Tick_idle, last_Tick_run;

#if 0
void pulse_count_task(void *pvParameters)
{
    TickType_t xLastWakeTime;

    last_Tick_idle = xTaskGetTickCount();
    last_Tick_run = xTaskGetTickCount();
    // while (1) {
    //     log_debug_t("Pulse count in last %dms: %d\n", COUNT_INTERVAL_MS,g_pulse_count);
    //     g_pulse_count = 0;
    //     vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(COUNT_INTERVAL_MS));
    // }

    while (1)
    {
        if (g_wheel_status == E_WHEEL_IDLE)
        {
            if (TRUE == BeTimeOutMN(last_Tick_idle, COUNT_INTERVAL_MS))
            {
                last_Tick_idle = (uint32_t)xTaskGetTickCount();

                if (g_pulse_count >= 3)
                {
                    g_wheel_status = E_WHEEL_RUNNING;
                    log_debug_t("WHEEL is running... count %d\r\n", g_pulse_count);
                }
                else
                {
                    log_debug_t("count2 %d\r\n", g_pulse_count);
                }
                g_pulse_count = 0;
            }
        }
        else if (g_wheel_status == E_WHEEL_RUNNING)
        {
            /* 3s */
            if (TRUE == BeTimeOutMN(last_Tick_run, DETECT_INTERVAL_MS))
            {
                last_Tick_run = (uint32_t)xTaskGetTickCount();
                log_debug_t("runing... reload...count %d\r\n",g_pulse_count);
                last_Tick_idle = (uint32_t)xTaskGetTickCount();
                g_wheel_status = E_WHEEL_IDLE;
                g_pulse_count = 0;
            }
        }

        vTaskDelay(100);
    }
}
#endif

void wheel_init()
{
    /* GPIOPB1 */
    gpio_init(GPIOB, GPIO_MODE_IPD, GPIO_OSPEED_50MHZ, GPIO_PIN_1);
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOB, GPIO_PIN_SOURCE_1);

    // 配置PB1中断线为上升沿触发
    exti_init(EXTI_1, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    exti_interrupt_flag_clear(EXTI_1);
    nvic_irq_enable(EXTI1_IRQn, 0, 0);

    xTaskCreate(pulse_count_task, "Pulse Task", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, NULL);
}

#endif

/**
 * @brief
 *
 */
/*static void test_io_control()
{
    BAT_EN(OFF);
    ACC_EN(OFF);
    SENSOR_EN(OFF);
}*/
//static uint32_t last_Tick_adc = 0;
/*static void test_adc()
{
    if (TRUE == BeTimeOutMN(last_Tick_adc, 2000))
    {
        // task_adc_smothing_event();
		s_adc_value AdcValue;
		get_voltage(&AdcValue);
        last_Tick_adc = (uint32_t)xTaskGetTickCount();
    }
*/

/**
 * @brief
 *
 */
//extern int iic_error_flag;
//static uint32_t last_Tick_BM283 = 0;
/*static void test_G_sensor()
{
    if (TRUE == BeTimeOutMN(last_Tick_BM283, 2000))
    {
        task_G_sensor();
        last_Tick_BM283 = (uint32_t)xTaskGetTickCount();

        // if(iic_error_flag)
        if (0)
        {
            hal_IIC_reinit();
            hal_IIC_init(); //重新初始化iic
            iic_error_flag = 0;
        }
    }
}*/

#if TEST_RTC_ON
#include "hal_dr_rtc.h"
rtc_time_t time;
void test_rtc()
{
    // rtc_time_get();
    xc_rtc_get(&time);
    log_debug_t("test_rtc : %0.2d:%0.2d:%0.2d\r\n", time.hour, time.min, time.sec);
}
#endif

/**
 * @brief
 *
 * @param argument
 */
void Test_Task(void *argument)
{    
    while (1)
    {
        /* code */
#if TEST_LOCK_STATUS
        test_lock_status();
#endif

#if TEST_LOWPOWER_ON
        lowpower_entry();
#endif

#if TEST_RS485_ON
        test_rs485();
#endif

#if TEST_RTC_ON
        test_rtc();
#endif

#if TEST_ADC_ON
        test_adc();
#endif

#if TEST_IIC_GSENSOR_ON
        test_G_sensor();
#endif

#if TEST_cJSON_ON
        test_cJSON();
#endif

        vTaskDelay(100);
    }
}
