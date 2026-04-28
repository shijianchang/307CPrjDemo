/**
 * @file hal_dr_rtc.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-31
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include <stdio.h>
#include "hal_dr_rtc.h"
#include "..\iot_app\app_sm.h"
#include "..\utils\co_debug.h"
#include "hal_lowpower.h"


#define RTC_CLOCK_SOURCE_IRC40K

extern LTE_STATE gLteCurrentState;

uint32_t hal_get_unix_time()
{
    return rtc_time_get();
}
void hal_rtc_set(uint32_t UnixTime)
{
    rtc_time_set(UnixTime);
}

/*!
    \brief      set rtc time
    \param[in]  none
    \param[out] none
    \retval     none
*/
void rtc_time_set(uint32_t UnixTime)
{
    /* wait until last write operation on RTC registers has finished */
    rtc_lwoff_wait();
    /* change the current time */
    rtc_counter_set(UnixTime);
    /* wait until last write operation on RTC registers has finished */
    rtc_lwoff_wait();
}

/*!
    \brief      get rtc time
    \param[in]  none
    \param[out] none
    \retval     none
*/
uint32_t rtc_time_get(void)
{
    return rtc_counter_get();
}

/*!
    \brief      configure the RTC
    \param[in]  config: 1 RTC not yet configured
                        0 RTC configured
                        interrupt:  RTC_INT_SECOND   second interrupt enable
                        RTC_INT_ALARM    alarm interrupt enable
                        RTC_INT_OVERFLOW overflow interrupt enable
                        NULL                         not config interrupt
    \param[out] none
    \retval     none
*/
void rtc_config(uint8_t config, uint32_t interrupt)
{
    /* enable PMU and BKPI clocks */
    if (config == 1)
        rcu_periph_clock_enable(RCU_BKPI);

    rcu_periph_clock_enable(RCU_PMU);
    /* allow access to BKP domain */
    pmu_backup_write_enable();

    if (config == 1)
    {
        /* reset backup domain */
        bkp_deinit();

#if defined RTC_CLOCK_SOURCE_IRC40K
        /* enable RCU_IRC40K */
        rcu_osci_on(RCU_IRC40K);
        /* wait till LXTAL is ready */
        rcu_osci_stab_wait(RCU_IRC40K);

        /* select RCU_RTCSRC_IRC40K as RTC clock source */
        rcu_rtc_clock_config(RCU_RTCSRC_IRC40K);
#else
        // OK
        /* enable LXTAL */
        rcu_osci_on(RCU_LXTAL);
        /* wait till LXTAL is ready */
        rcu_osci_stab_wait(RCU_LXTAL);

        /* select RCU_LXTAL as RTC clock source */
        rcu_rtc_clock_config(RCU_RTCSRC_LXTAL);
#endif
        /* enable RTC Clock */
        rcu_periph_clock_enable(RCU_RTC);

        /* wait for RTC registers synchronization */
        // rtc_register_sync_wait();
    }

    /* wait for RTC registers synchronization */
    rtc_register_sync_wait();

    /* wait until last write operation on RTC registers has finished */
    rtc_lwoff_wait();

    if (interrupt != NULL)
    {
        nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
        nvic_irq_enable(RTC_IRQn, 1, 0);

        /* enable the RTC second interrupt*/
        rtc_interrupt_enable(interrupt);

        /* wait until last write operation on RTC registers has finished */
        rtc_lwoff_wait();
    }
    if (config == 1)
    {
        /* set RTC prescaler: set RTC period to 1s */
        #if defined RTC_CLOCK_SOURCE_IRC40K
        rtc_prescaler_set(0xA000);
        #else
        rtc_prescaler_set(32767);
        #endif

        /* wait until last write operation on RTC registers has finished */
        rtc_lwoff_wait();
    }
}

// void dr_rtc_init(void)
// {
//     if (bkp_read_data(BKP_DATA_0) != 0xA5A5)
//     {
//         log_error_t("RTC not yet configured ...\r\n");

//         rtc_config(1,NULL);

//         rtc_time_set(gLteCurrentState.SystemTimeUnix);
//         bkp_write_data(BKP_DATA_0, 0xA5A5);
//     }
//     else
//     {
//         log_info_t("RTC configured ... \r\n");
//         rtc_config(1, NULL);//RTC_INT_SECOND
//     }
// }

static void rtc_configuration(uint8_t bkp_deint)
{
    /* enable PMU and BKPI clocks */
    rcu_periph_clock_enable(RCU_BKPI);
    rcu_periph_clock_enable(RCU_PMU);
    /* allow access to backup domain */
    pmu_backup_write_enable();
    /* reset backup domain */
    if(bkp_deint)
        bkp_deinit();

    /* enable IRC40K */
    rcu_osci_on(RCU_IRC40K);
    /* wait till IRC40K is ready */
    rcu_osci_stab_wait(RCU_IRC40K);
    /* select RCU_IRC40K as RTC clock source */
    rcu_rtc_clock_config(RCU_RTCSRC_IRC40K);
    /* enable RTC Clock */
    rcu_periph_clock_enable(RCU_RTC);

    /* wait for RTC registers synchronization */
    rtc_register_sync_wait();
    /* wait until last write operation on RTC registers has finished */
    rtc_lwoff_wait();

    /* enable the RTC alarm interrupt */
    rtc_interrupt_enable(RTC_INT_ALARM);
    /* wait until last write operation on RTC registers has finished */
    rtc_lwoff_wait();
    /* set RTC prescaler: set RTC period to 1s */
    rtc_prescaler_set(40000);

    rtc_lwoff_wait();
    // rtc_counter_set(rtc_counter_get());
    // /* wait until last write operation on RTC registers has finished */
    // rtc_lwoff_wait();
    // rtc_alarm_config(rtc_counter_get()+ALARM_TIME_INTERVAL);
    // /* wait until last write operation on RTC registers has finished */
    // rtc_lwoff_wait();

    /* EXTI configuration */
    exti_deinit();
    exti_init(EXTI_17, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    rtc_flag_clear(RTC_FLAG_ALARM);
    exti_interrupt_flag_clear(EXTI_17);
    exti_interrupt_enable(EXTI_17);
}

uint32_t RTCSRC_FLAG = 0;
void dr_rtc_init(void)
{
    /* get RTC clock entry selection */
    RTCSRC_FLAG = GET_BITS(RCU_BDCTL, 8, 9);

    if ((0xA5A5 != bkp_read_data(BKP_DATA_0)) || (0x00 == RTCSRC_FLAG))
    {
        /* backup data register value is not correct or not yet programmed
        or RTC clock source is not configured (when the first time the program
        is executed or data in RCU_BDCTL is lost due to Vbat feeding) */

        log_debug_t("\r\n\n RTC not yet configured....");

        /* RTC configuration */
        rtc_configuration(1);

        // rtc_time_t time_set;
        // time_set.hour = 12;
        // time_set.min = 0;
        // time_set.sec = 0;
        // rtc_time_set(time_set);
        rtc_time_set(gLteCurrentState.SystemTimeUnix);
        log_debug_t("\r\n RTC time set 12:00:00....");

        bkp_write_data(BKP_DATA_0, 0xA5A5);
    }
    else
    {
        /* check if the power on reset flag is set */
        if (rcu_flag_get(RCU_FLAG_PORRST) != RESET)
        {
            log_debug_t("\r\n\n Power On Reset occurred....");
        }
        else if (rcu_flag_get(RCU_FLAG_SWRST) != RESET)
        {
            /* check if the pin reset flag is set */
            log_debug_t("\r\n\n External Reset occurred....");
        }

        log_debug_t("\r\n No need to configure RTC....\r\n");
        rtc_configuration(0);
    }

    // SET ALARM
    rtc_lwoff_wait();
    rtc_counter_set(rtc_counter_get());
    /* wait until last write operation on RTC registers has finished */
    rtc_lwoff_wait();
    rtc_alarm_config(rtc_counter_get()+ALARM_TIME_INTERVAL);
    /* wait until last write operation on RTC registers has finished */
    rtc_lwoff_wait();



    rtc_time_get();
}

static void nvic_configuration(void)
{
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);
    nvic_irq_enable(RTC_Alarm_IRQn, 7, 0); 
}

void hal_rtc_init()
{
    nvic_configuration();
    dr_rtc_init();
}
