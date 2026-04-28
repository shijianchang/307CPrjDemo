/**
 * @file debug_uart.c
 * @author eason (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2023-03-02
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include <stdio.h>
#include "gd32f30x.h"

// printf 重定义 复用蓝牙通讯接口
/* for MicroLIB */
int fputc(int ch, FILE *f)
{
    /* Place your implementation of fputc here */
    /* e.g. write a character to the USART3 and Loop until the end of transmission */
    usart_data_transmit(USART1, (uint8_t)ch);
    while (RESET == usart_flag_get(USART1, USART_FLAG_TBE))
        ;
    return ch;
}

/* for GNU */
int _write(int fd, char *pBuffer, int size)
{
    for (int i = 0; i < size; i++)
    {
        usart_data_transmit(USART2, (uint8_t)pBuffer[i]);
        while (RESET == usart_flag_get(USART2, USART_FLAG_TBE))
            ;
    }
    return size;
}

/**
 * @brief debug uart config
 *
 */
//void debug_uart_config(void)
//{
//    // /* connect port to USARTx_Tx */
//    // gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);  //USART0
//
//    // /* connect port to USARTx_Rx */
//    // gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
//
//    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2); // USART1
//    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
//
//    /* USART configure */
//    usart_deinit(USART1);
//    usart_baudrate_set(USART1, 115200U);
//    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
//    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
//
//    // nvic_irq_enable(USART0_IRQn, 1,0);                // 使能中断，配置中断的优先级
//    // usart_interrupt_enable(USART0, USART_INT_RBNE); // 使能“读数据缓冲区非空中断和过载错误中断”
//    // usart_interrupt_enable(USART0, USART_INT_IDLE); // 使能“IDLE线检测中断”
//
//    // 原文链接：https://blog.csdn.net/zhrjyl/article/details/116490394
//
//    usart_enable(USART1);
//}
//void debug_uart_config(void)
//{
//    // /* connect port to USARTx_Tx */
//    // gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);  //USART0
//
//    // /* connect port to USARTx_Rx */
//    // gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
//
//    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2); // USART1
//    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
//
//    /* USART configure */
//    usart_deinit(USART1);
//    usart_baudrate_set(USART1, 115200U);
//    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
//    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
//
//    // nvic_irq_enable(USART0_IRQn, 1,0);                // 使能中断，配置中断的优先级
//    // usart_interrupt_enable(USART0, USART_INT_RBNE); // 使能“读数据缓冲区非空中断和过载错误中断”
//    // usart_interrupt_enable(USART0, USART_INT_IDLE); // 使能“IDLE线检测中断”
//
//    // 原文链接：https://blog.csdn.net/zhrjyl/article/details/116490394
//
//    usart_enable(USART1);
//}
