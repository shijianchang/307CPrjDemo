/**
 * @file bsp_dr_lte_uart.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-02
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "bsp_dr_lte_uart.h"
#include "co_debug.h"
#include "app_common.h"
#include "utility.h"
/**
 * @brief Macros
 *
 */
// #define USART0_RDATA_ADDRESS      ((uint32_t)&USART_DATA(USART0))
#define USART0_DATA_ADDRESS       ((uint32_t)&USART_DATA(USART0))
#define ARRAYNUM(arr_name)     (uint32_t)(sizeof(arr_name) / sizeof(*(arr_name)))




uint8_t txbuffer[] = "\n\rUSART DMA receive and transmit example, please input 10 bytes:\n\r";

char lte_uart_dma[DMA_BUFFER_SIZE][LTE_UART_MAXLEN];
unsigned int lte_uart_dma_index = 0;

static uint8_t LteRxBuffer[BSP_LTE_RX_BUF_SIZE];//1200
__IO uint16_t LteRxCount = 0;



static void nvic_config(void);


////TODO 有待优化调试
//static void lte_uart_dma_send(uint8_t *buffer,uint16_t len)
//{
//	dma_channel_disable(DMA0, DMA_CH3);
//
//	dma_memory_address_config(DMA0, DMA_CH3,(uint32_t)buffer);//设置要发送数据的内存地址
//	dma_transfer_number_config(DMA0, DMA_CH3, len);//一共发送多少个数据
//
//	dma_channel_enable(DMA0, DMA_CH3);
//}

static void lte_uart_send_block(uint8_t *buffer,uint16_t len)
{
    for (int i = 0; i < len; i++)
    {
        usart_data_transmit(USART0, (uint8_t)buffer[i]);
        while (RESET == usart_flag_get(USART0, USART_FLAG_TBE))
            ;
    }
}

/**
 * @brief hal lte uart send
 *
 * @param buffer
 * @param len
 */
void hal_lte_uart_send(uint8_t *buffer, uint16_t len)
{
    //--log_debug_t("[hal_lte_uart_send]str=%s len=%d\r\n", buffer, len);

	lte_uart_send_block(buffer, len);
	// lte_uart_dma_send(buffer, len);
}

//static void dma_config_tx(void)
//{
//    dma_parameter_struct dma_init_struct;
//    /* deinitialize DMA channel3(USART0 tx) */
//    dma_deinit(DMA0, DMA_CH3);
//    dma_struct_para_init(&dma_init_struct);
//    dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;
//    dma_init_struct.memory_addr = (uint32_t)txbuffer;
//    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
//    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
//    dma_init_struct.number = ARRAYNUM(txbuffer);
//    dma_init_struct.periph_addr = USART0_DATA_ADDRESS;
//    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
//    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
//    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
//    dma_init(DMA0, DMA_CH3, &dma_init_struct);
//    /* configure DMA mode */
//    dma_circulation_disable(DMA0, DMA_CH3);
//    /* enable DMA channel3 */
//    dma_channel_enable(DMA0, DMA_CH3);
//
//    /* enable USART DMA for transmission */
//    usart_dma_transmit_config(USART0, USART_DENT_ENABLE);
//
//    //  /* wait DMA channel transfer complete */
//    // while(RESET == dma_flag_get(DMA0, DMA_CH3, DMA_INTF_FTFIF)){;
//    // }
//}
//
///*!
//    \brief      configure USART DMA
//    \param[in]  none
//    \param[out] none
//    \retval     none
//*/
static void dma_config_rx(void)
{
    dma_parameter_struct dma_init_struct;

    rcu_periph_clock_enable(RCU_DMA0);

    /* deinitialize DMA channel4 (USART0 rx) */
    dma_deinit(DMA0, DMA_CH4);
    dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;
    dma_init_struct.memory_addr = (uint32_t)LteRxBuffer;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_init_struct.number = BSP_LTE_RX_BUF_SIZE;
    dma_init_struct.periph_addr = USART0_DATA_ADDRESS;
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_init(DMA0, DMA_CH4, &dma_init_struct);
    /* configure DMA mode */
    dma_circulation_disable(DMA0, DMA_CH4);
    /* enable DMA channel4 */
    dma_channel_enable(DMA0, DMA_CH4);
}

/*!
    \brief      configure NVIC
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void nvic_config(void)
{
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);
    nvic_irq_enable(USART0_IRQn, 6, 0);  //freertos 优先级数值越高优先
    // nvic_irq_enable(USART0_IRQn,0, 1);
}

static void lte_uart_cfg_init(unsigned int baudrate)
{
    /* configure USART */
    usart_deinit(USART0);
    usart_baudrate_set(USART0, baudrate);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_dma_receive_config(USART0, USART_DENR_ENABLE); //USART_RECEIVE_DMA_ENABLE lib variance
    usart_enable(USART0);

    usart_word_length_set(USART0, USART_WL_8BIT); //将串口0配置 字长   为 8BITS
    usart_stop_bit_set(USART0, USART_STB_1BIT);   //将串口0配置 停止位 为 1BIT
    usart_parity_config(USART0, USART_PM_NONE);   //将串口0配置 校验位 为 不校验	
	
    usart_flag_clear(USART0, USART_FLAG_IDLE);      //清除IDLE空闲标志，防止上电即误触发空闲。
    usart_interrupt_enable(USART0, USART_INT_IDLE);
}

static void lte_uart_gpio_init(void)
{
    /* connect port to USARTx_Tx */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    /* connect port to USARTx_Rx */
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
}

// ref https://blog.csdn.net/weixin_43940932/article/details/128129428
/**
 * @brief init uart lte
 *
 */
void hal_lte_uart_init()
{
    nvic_config();
    // dma_config_tx();
    dma_config_rx();
    lte_uart_gpio_init();
    lte_uart_cfg_init(115200);
}

void USART0_IRQHandler(void)
{
    volatile unsigned int idx;
    dma_idx lte_dma_index;

    if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_IDLE))
    {
        /* clear IDLE flag */
        usart_data_receive(USART0);

        /* number of data received */

		LteRxCount = BSP_LTE_RX_BUF_SIZE - (dma_transfer_number_get(DMA0, DMA_CH4));

        idx = lte_uart_dma_index++;
        log_debug_t("\r\n\r\n\r\n===========================USART0_IRQHandler, received %d bytes,idx=%d ===========================\r\n\r\n\r\n", LteRxCount, idx);//debug code
        dump_context(LteRxBuffer,LteRxCount);//sjc
//			  dump_hex(LteRxBuffer,LteRxCount);//sjc
        if(lte_uart_dma_index >= DMA_BUFFER_SIZE)
            lte_uart_dma_index = 0;

        lte_dma_index.index = idx;
        lte_dma_index.buff_len = LteRxCount;

        memcpy(lte_uart_dma[lte_dma_index.index], LteRxBuffer, lte_dma_index.buff_len);

        memset(LteRxBuffer, 0, sizeof(LteRxBuffer));

        if(lte_dma_index.buff_len > 0)
        {
            if(modemQueueHandle)
            {
                uint8_t Ret = 0;
                if ((Ret = xQueueSendFromISR(modemQueueHandle, (void*)&lte_dma_index, NULL)) != pdPASS)
                {
                    log_debug_t("\r\n\r\n\r\n===========================USART0_IRQHandler, send to modem queue failed,ret=%d ===========================\r\n\r\n\r\n", Ret);
                }
            }
        }

        /* disable DMA and reconfigure */
        dma_channel_disable(DMA0, DMA_CH4);
        dma_transfer_number_config(DMA0, DMA_CH4, BSP_LTE_RX_BUF_SIZE);
        dma_channel_enable(DMA0, DMA_CH4);
    }
}
