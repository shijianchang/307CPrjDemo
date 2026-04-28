/**
 * @file hal_dr_clock.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "hal_dr_clock.h"
#include "hal_dr_hw.h"



/**
 * @brief enable all peripheral clock
 *
 * @return * void
 */
void hal_system_peripheral_clock_enable()
{
	rcu_periph_clock_enable(RCU_AF);

    rcu_periph_clock_enable(RCU_GPIOA);
	rcu_periph_clock_enable(RCU_GPIOB);
	rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_GPIOD);

    /* enable USART clock */
    rcu_periph_clock_enable(RCU_USART0);
    rcu_periph_clock_enable(RCU_USART1);
    rcu_periph_clock_enable(RCU_USART2);

    /* dma*/
    rcu_periph_clock_enable(RCU_DMA0);

    rcu_periph_clock_enable(RCU_ADC0);
    rcu_periph_clock_enable(RCU_I2C0);
}

