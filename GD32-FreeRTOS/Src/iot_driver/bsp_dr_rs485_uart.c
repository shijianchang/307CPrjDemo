/**
 * @file bsp_dr_rs485_uart.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-03
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "bsp_dr_io_control.h"
#include "bsp_dr_rs485_uart.h"
#include "..\utils\ringbuf.h"
#include "..\iot_app\app_common.h"
#include <limits.h>
#include "co_debug.h"
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core
/**
 * @brief Macros
 *
 */


#define USART2_DATA_ADDRESS       ((uint32_t)&USART_DATA(USART2))
#define ARRAYNUM(arr_name)     (uint32_t)(sizeof(arr_name) / sizeof(*(arr_name)))


static uint8_t RS485DMABuf[RS485_RX_BUF_SIZE];
uint8_t RxBufferTmp[RS485_RX_BUF_SIZE];//can not operate ringbuffer in ISR

__IO uint32_t rs485_rx_count = 0;
__IO uint32_t rs485_tx_count = 0;

//static void dma_config_tx(void);
//static void dma_config_rx(void);
static void nvic_config(void);



extern struct ringbuf_t* RxBuffer485;
extern struct ringbuf_t* TxBuffer485;
extern TaskHandle_t RS485TaskHandle;

void hal_enable_rs485_send()
{
    gpio_bit_set(RS485_EN_PIN_PORT,RS485_EN_PIN_GPIO);
}

void hal_disable_rs485_send()
{
    gpio_bit_reset(RS485_EN_PIN_PORT,RS485_EN_PIN_GPIO);
}

void rs485_uart_send_block(const char *buffer, uint16_t len)
{
    if (buffer == NULL)
        return;

    hal_enable_rs485_send();
    for (int i = 0; i < len; i++)
    {
        usart_data_transmit(USART2, (uint8_t)buffer[i]);
        while (RESET == usart_flag_get(USART2, USART_FLAG_TBE))
            ;
    }

    while(usart_flag_get(USART2, USART_FLAG_TC) == RESET)
        ;

    hal_disable_rs485_send();
}



//TODO FIXBUG
/*static void dma_config_tx(void)
{
    dma_parameter_struct dma_init_struct;
    // deinitialize DMA channel3(USART0 tx)
    dma_deinit(DMA0, DMA_CH1);
    dma_struct_para_init(&dma_init_struct);
    dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;
    dma_init_struct.memory_addr = (uint32_t)rs485Txbuffer;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_init_struct.number = ARRAYNUM(rs485Txbuffer);
    dma_init_struct.periph_addr = USART2_DATA_ADDRESS;
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_init(DMA0, DMA_CH1, &dma_init_struct);
    //configure DMA mode
    dma_circulation_disable(DMA0, DMA_CH1);
    // enable DMA channel3
    dma_channel_enable(DMA0, DMA_CH1);

    //enable USART DMA for transmission
    usart_dma_transmit_config(USART2, USART_DENT_ENABLE);

}*/

/*!
    \brief      configure USART DMA
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void dma_config_rx(void)
{
    dma_parameter_struct dma_init_struct;

    // rcu_periph_clock_enable(RCU_DMA0);

    /* deinitialize DMA channel4 (USART0 rx) */
    dma_deinit(DMA0, DMA_CH2);
    dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;
    dma_init_struct.memory_addr = (uint32_t)RS485DMABuf;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_init_struct.number = RS485_RX_BUF_SIZE;
    dma_init_struct.periph_addr = USART2_DATA_ADDRESS;
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_init(DMA0, DMA_CH2, &dma_init_struct);
    /* configure DMA mode */
    dma_circulation_disable(DMA0, DMA_CH2);
    /* enable DMA channel4 */
    dma_channel_enable(DMA0, DMA_CH2);
}

/*!
    \brief      configure NVIC
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void nvic_config(void)
{
    nvic_irq_enable(USART2_IRQn, 7, 0);
}

static void rs485_uart_cfg_init(unsigned int baudrate)
{
    /* configure USART */
    usart_deinit(USART2);
    usart_baudrate_set(USART2, baudrate);
    usart_receive_config(USART2, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART2, USART_TRANSMIT_ENABLE);
    usart_dma_receive_config(USART2, USART_DENR_ENABLE); //USART_RECEIVE_DMA_ENABLE lib variance
    usart_enable(USART2);

    usart_flag_clear(USART2, USART_FLAG_IDLE);      //清除IDLE空闲标志，防止上电即误触发空闲。
    usart_interrupt_enable(USART2, USART_INT_IDLE);
}

static void rs485_uart_gpio_init(void)
{
    /* connect port to USARTx_Tx */
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
    /* connect port to USARTx_Rx */
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_11);

    gpio_init(RS485_EN_PIN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RS485_EN_PIN_GPIO);
    hal_disable_rs485_send();
}

// ref https://blog.csdn.net/weixin_43940932/article/details/128129428
/**
 * @brief init uart lte
 *
 */
void hal_rs485_uart_init()
{
    nvic_config();
    // dma_config_tx();
    dma_config_rx();
    rs485_uart_gpio_init();
    rs485_uart_cfg_init(9600); //--115200);
    RxBuffer485 = ringbuf_new(0);//use the 1st ring buffer in the ring buffer pool
    TxBuffer485 = ringbuf_new(1);//use the 1st ring buffer in the ring buffer pool
}

/*!
    \brief      this function handles USART interrupt request
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART2_IRQHandler(void)
{
    // BaseType_t  pxHigherPriorityTaskWoken = pdFALSE;

    if(RESET != usart_interrupt_flag_get(USART2, USART_INT_FLAG_IDLE))
    {
        /* clear IDLE flag */
        usart_data_receive(USART2);

        /* number of data received */
        rs485_rx_count = RS485_RX_BUF_SIZE - (dma_transfer_number_get(DMA0, DMA_CH2));
        // receive_flag = 1;

        // 直接放入 ringbuf
        //sometimes, after sending the data, the IRQ triggered , workaround
        //log_info_t("rs485_rx_count=%d, RS485DMABuf[0]=%d\n", rs485_rx_count, RS485DMABuf[0]);

        if ((rs485_rx_count > 1 && rs485_rx_count < RS485_RX_BUF_SIZE)|| (RS485DMABuf[0] != 0xFF && RS485DMABuf[0] != 0x0))
        {
            memcpy(RxBufferTmp, RS485DMABuf, rs485_rx_count); //must copy to RxBufferTmp,since the DMA will resume in the end of this ISR
            memset(RS485DMABuf, 0, sizeof(RS485DMABuf));//can not operate ringbuf in ISR directly

            if (RS485QueueHandle)
                xQueueSendFromISR(RS485QueueHandle, (void*)&rs485_rx_count, NULL);

            //xTaskNotifyFromISR(RS485TaskHandle, rs485_rx_count, eSetValueWithOverwrite,&pxHigherPriorityTaskWoken);
            //portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);
        }
        else
        {
            log_debug_t("[usart2-irq]RS485 received invalid data \r\n");
        }


        /* disable DMA and reconfigure */
        dma_channel_disable(DMA0, DMA_CH2);
        dma_transfer_number_config(DMA0, DMA_CH2, RS485_RX_BUF_SIZE);
        dma_channel_enable(DMA0, DMA_CH2);
    }
}
