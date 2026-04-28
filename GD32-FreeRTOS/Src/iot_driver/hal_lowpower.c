
#include "gd32f30x.h"
#include "bsp_dr_io_control.h"
#include "hal_dr_io_control.h"
#include "hal_lowpower.h"
#include "bsp_dr_lsm6d.h"
#include "lsm6dsrx_reg.h"

#define CONFIG_LOG_LEVEL 4
#include "co_debug.h"

extern void hal_system_peripheral_clock_enable(void);

#define WAKEUP_KEY_PIN                   GPIO_PIN_0
#define WAKEUP_KEY_GPIO_PORT             GPIOA
#define WAKEUP_KEY_GPIO_CLK              RCU_GPIOA
#define WAKEUP_KEY_EXTI_LINE             EXTI_0
#define WAKEUP_KEY_EXTI_PORT_SOURCE      GPIO_PORT_SOURCE_GPIOA
#define WAKEUP_KEY_EXTI_PIN_SOURCE       GPIO_PIN_SOURCE_0
#define WAKEUP_KEY_EXTI_IRQn             EXTI0_IRQn  

// http://bbs.eeworld.com.cn/thread-649230-1-1.html
// INT1 配置为中断 中断产生高电平
static void lsm6d_int1_config(uint8_t reg, uint8_t val)
{
    uint8_t data = val;
    lsm6d_write(I2CX, ADDRESS_SLAVE, reg, &data, 1, 10000); 

    data = 0;
    lsm6d_read(I2CX, ADDRESS_SLAVE, reg, &data, 1, 10000); 
    log_debug_t("reg 0x%02X data=0x%02X\r\n", reg, data);
    if(data != val)
        log_debug_t("lsm6d int1 config error\r\n");
}

/**
 * @brief 配置INT1中断 目前还有问题...
 * 
 */
void lsm6d_int1_init()
{
    uint8_t data = 0;

    lsm6d_int1_config(LSM6DSRX_CTRL3_C, 0x30);
    lsm6d_int1_config(LSM6DSRX_EMB_FUNC_INT1, 0x38);
    // data = 0x40;
    // lsm6d_write(I2CX, ADDRESS_SLAVE, LSM6DSRX_CTRL1_XL, &data, 1, 10000); 
    lsm6d_int1_config(LSM6DSRX_CTRL1_XL, 0x40);

    data = 0x0E; // TAP_X_EN  0X90?  0F
    lsm6d_write(I2CX, ADDRESS_SLAVE, LSM6DSRX_TAP_CFG0, &data, 1, 10000); 
    data = 0;
    lsm6d_read(I2CX, ADDRESS_SLAVE, LSM6DSRX_TAP_CFG0, &data, 1, 10000); 
    log_debug_t("LSM6DSRX_TAP_CFG0 data=0x%02X\r\n",data);

    // lsm6d_int1_config(LSM6DSRX_WAKE_UP_DUR, 0x00);
    // lsm6d_int1_config(LSM6DSRX_WAKE_UP_THS, 0x02);

    data = 0x03;
    lsm6d_write(I2CX, ADDRESS_SLAVE, LSM6DSRX_INT1_CTRL, &data, 1, 10000); 
    data = 0;
    lsm6d_read(I2CX, ADDRESS_SLAVE, LSM6DSRX_INT1_CTRL, &data, 1, 10000); 
    log_debug_t("LSM6DSRX_INT1_CTRL data=0x%02X\r\n",data);

    data =0X6C; //route wake_up to int1 INT1_SINGLE_TAP
    lsm6d_write(I2CX, ADDRESS_SLAVE, LSM6DSRX_MD1_CFG, &data, 1, 10000); 
    data = 0;
    lsm6d_read(I2CX, ADDRESS_SLAVE, LSM6DSRX_MD1_CFG, &data, 1, 10000); 
    log_debug_t("LSM6DSRX_MD1_CFG data=0x%02X\r\n",data);

    lsm6d_int1_config(LSM6DSRX_TAP_THS_6D, 0x40);
    // lsm6d_int1_config(LSM6DSRX_CTRL8_XL, 0x01);
}

// void EXTI0_IRQHandler(void)
// {
//     log_debug_t("Enter EXTI0_IRQHandler...\r\n");
//     if(SET == exti_interrupt_flag_get(EXTI_0)){
//         log_debug_t("EXTI0_IRQHandler sensor int wakeup...\r\n");
//         exti_interrupt_flag_clear(EXTI_0);
//         lowpower_leave();
//     }
// }

void wakeup_init()
{
    /* enable the key clock */
    rcu_periph_clock_enable(WAKEUP_KEY_GPIO_CLK);
    rcu_periph_clock_enable(RCU_AF);

    /* configure button pin as input */
    gpio_init(WAKEUP_KEY_GPIO_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, WAKEUP_KEY_PIN);

    /* enable and set key EXTI interrupt to the lowest priority */
    nvic_irq_enable(WAKEUP_KEY_EXTI_IRQn, 2U, 0U);

    /* connect key EXTI line to key GPIO pin */
    gpio_exti_source_select(WAKEUP_KEY_EXTI_PORT_SOURCE, WAKEUP_KEY_EXTI_PIN_SOURCE);

    /* configure key EXTI line */
    exti_init(WAKEUP_KEY_EXTI_LINE, EXTI_INTERRUPT, EXTI_TRIG_BOTH); //EXTI_TRIG_BOTH
    exti_interrupt_flag_clear(WAKEUP_KEY_EXTI_LINE);
}


uint32_t lowpower_entry_flag = 0;
uint32_t lowpower_leave_flag = 0;
static uint32_t gflag = 0;
void RTC_Alarm_IRQHandler(void)
{
    log_debug_t("Enter RTC_Alarm_IRQHandler()\r\n");
    if(RESET != rtc_flag_get(RTC_FLAG_ALARM)){
        /* clear the RTC alarm and EXTI_17 interrupt flags */
        rtc_flag_clear(RTC_FLAG_ALARM);
        exti_interrupt_flag_clear(EXTI_17);
        /* update RTC alarm time */
        rtc_register_sync_wait();
        /* wait until last write operation on RTC registers has finished */
        rtc_lwoff_wait();
        rtc_counter_set(rtc_counter_get());
        /* wait until last write operation on RTC registers has finished */
        rtc_lwoff_wait();
        rtc_alarm_config(rtc_counter_get() + ALARM_TIME_INTERVAL);
        /* wait until last write operation on RTC registers has finished */
        rtc_lwoff_wait();

        // debug code here
        gflag++;
        if(gflag%2 == 0)
        {
            log_debug_t("flag=%d lowpower_entry\r\n",gflag);
            lowpower_entry_flag = 1;
        }
        else
        {
            log_debug_t("else flag=%d lowpower_leave\r\n",gflag);
            lowpower_leave_flag =1;
        }
        // end
    }
}

// MCU唤醒之后 必须重新初始化sysclk...
void lowpower_leave()
{
    log_debug_t("Enter lowpower_leave()\r\n");

    SystemInit();
    SystemCoreClockUpdate();

    hal_system_peripheral_clock_enable();
    // hal_hw_init(); // 硬件初始化
}

// MCU进入休眠之前的一些初始化
void lowpower_prepare()
{
    log_debug_t("Enter lowpower_prepare()\r\n");
    // PA0 SENSOR INT
    wakeup_init();
    pmu_wakeup_pin_enable();

    lsm6d_int1_init();
}

// 调用这个进入低功耗
void lowpower_entry()
{
    log_debug_t("Entry lowpower_entry...\r\n");
    vTaskDelay(5000);
    log_debug_t("shut down ble lte...\r\n");
    hal_lte_reset_en(0);  //ok

    //ble sleep
    /*hal_ble_sleep_en
    蓝牙模块的低功耗休眠功能的使能和禁用可通过AT命令来设置，默认是禁用的。
    如果使能了低功耗休眠功能，模块受控于休眠控制输入引脚的电平，根据输入电平来进入休眠或退出
    休眠，同时模块会通过休眠状态输出引脚来输出当前的休眠状态。
    */
    hal_ble_sleep_en(0);
    vTaskDelay(1000);  //0.5-3
    hal_ble_sleep_en(1);
    hal_ble_uart_send("AT+SLEEPEN=1\r\n",14);
    vTaskDelay(1000);  //0.5-3
    hal_ble_uart_send("AT+SLEEPEN=?\r\n",14);
    vTaskDelay(1000);  //0.5-3
    // hal_ble_uart_send("AT+ADVEN=1\r\n",12);  //0-禁止蓝牙广播 1-使能 掉电不恢复
    // vTaskDelay(1000);  //0.5-3

    hal_ble_sleep_en(1);  //蓝牙进入休眠 
    vTaskDelay(1000); 
    // reset ble then entery sleep
    hal_ble_reset_en(0);
    vTaskDelay(100); 
    hal_ble_reset_en(1);

    hal_led_r(0);
    // hal_led_g(0);
    hal_led_b(0);
    //end

    lowpower_prepare();

    #if 0
    log_debug_t("\r\nMCU pmu_to_standbymode start...\r\n");
    vTaskDelay(1000);
    pmu_to_standbymode(PMU_LDO_LOWPOWER);  //0.4ma
    // 待机模式 恢复之后是重启... 
    log_debug_t("\r\nMCU pmu_to_standbymode exit...\r\n");
    #else
    log_debug_t("\r\nMCU pmu_to_deepsleepmode start...\r\n");
    vTaskDelay(1000);
    pmu_to_deepsleepmode(PMU_LDO_LOWPOWER,WFE_CMD);  //3ma
    // 唤醒会从这里开始执行
    log_debug_t("\r\nMCU pmu_to_deepsleepmode exit...\r\n");
    #endif

    // lowpower_leave();
}

