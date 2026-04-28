/**
 * @file bsp_dr_ble_uart.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-03
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "bsp_dr_ble_uart.h"
#include "co_debug.h"

/**
 * @brief Macros
 *
 */

#define USART1_DATA_ADDRESS       ((uint32_t)&USART_DATA(USART1))
#define ARRAYNUM(arr_name)         (uint32_t)(sizeof(arr_name) / sizeof(*(arr_name)))
uint8_t bleTxbuffer[] = "\n\rBLESENDABCDEFG\n\r";

static uint8_t BleDMABuffer[BSP_BLE_RX_BUF_SIZE];
uint8_t blerxbuffer[BSP_BLE_RX_BUF_SIZE];
__IO uint8_t ble_rx_count = 0;
// __IO uint8_t receive_flag = 0;

//static void dma_config_tx(void);
static void dma_config_rx(void);
static void nvic_config(void);

static void ble_uart_send_block(const char *buffer,uint16_t len)
{
    for (int i = 0; i < len; i++)
    {
        usart_data_transmit(USART1, (uint8_t)buffer[i]);
        while (RESET == usart_flag_get(USART1, USART_FLAG_TBE))
            ;
    }
}

void hal_ble_uart_send(const char *buffer,uint16_t len)
{
    ble_uart_send_block(buffer, len);
}

//TODO FIXBUG
//static void dma_config_tx(void)
//{
//    dma_parameter_struct dma_init_struct;
//    /* deinitialize DMA channel3(USART0 tx) */
//    dma_deinit(DMA0, DMA_CH6);
//    dma_struct_para_init(&dma_init_struct);
//    dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;
//    dma_init_struct.memory_addr = (uint32_t)bleTxbuffer;
//    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
//    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
//    dma_init_struct.number = ARRAYNUM(bleTxbuffer);
//    dma_init_struct.periph_addr = USART1_DATA_ADDRESS;
//    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
//    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
//    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
//    dma_init(DMA0, DMA_CH6, &dma_init_struct);
//    /* configure DMA mode */
//    dma_circulation_disable(DMA0, DMA_CH6);
//    /* enable DMA channel3 */
//    dma_channel_enable(DMA0, DMA_CH6);
//
//    /* enable USART DMA for transmission */
//    usart_dma_transmit_config(USART1, USART_DENT_ENABLE);
//
//    //  /* wait DMA channel transfer complete */
//    // while(RESET == dma_flag_get(DMA0, DMA_CH3, DMA_INTF_FTFIF)){;
//    // }
//}

/*!
    \brief      configure USART DMA
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void dma_config_rx(void)
{
    dma_parameter_struct dma_init_struct;

    /* deinitialize DMA channel4 (USART0 rx) */
    dma_deinit(DMA0, DMA_CH5);
    dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;
    dma_init_struct.memory_addr = (uint32_t)BleDMABuffer;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_init_struct.number = BSP_BLE_RX_BUF_SIZE;
    dma_init_struct.periph_addr = USART1_DATA_ADDRESS;
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_init(DMA0, DMA_CH5, &dma_init_struct);
    /* configure DMA mode */
    dma_circulation_disable(DMA0, DMA_CH5);
    /* enable DMA channel4 */
    dma_channel_enable(DMA0, DMA_CH5);
}

/*!
    \brief      configure NVIC
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void nvic_config(void)
{
    // TODO LTE
    nvic_irq_enable(USART1_IRQn, 1, 1);
    // nvic_irq_enable(USART1_IRQn,0, 1);
}

static void ble_uart_cfg_init(unsigned int baudrate)
{
    /* configure USART */
    usart_deinit(USART1);
    usart_baudrate_set(USART1, baudrate);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_dma_receive_config(USART1, USART_DENR_ENABLE); //USART_RECEIVE_DMA_ENABLE lib variance
    usart_enable(USART1);

    usart_flag_clear(USART1, USART_FLAG_IDLE);
    usart_interrupt_enable(USART1, USART_INT_IDLE);
}

static void ble_uart_gpio_init(void)
{
    /* connect port to USARTx_Tx */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
    /* connect port to USARTx_Rx */
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
}

// ref https://blog.csdn.net/weixin_43940932/article/details/128129428
/**
 * @brief init uart lte
 *
 */
void hal_ble_uart_init()
{
    nvic_config();
    // dma_config_tx();
    dma_config_rx();
    ble_uart_gpio_init();
    ble_uart_cfg_init(115200);
}

/*!
    \brief      this function handles USART interrupt request
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART1_IRQHandler(void)
{
    if(RESET != usart_interrupt_flag_get(USART1, USART_INT_FLAG_IDLE)){
        /* clear IDLE flag */
        usart_data_receive(USART1);
        /* number of data received */
        ble_rx_count = BSP_BLE_RX_BUF_SIZE - (dma_transfer_number_get(DMA0, DMA_CH5));
        //log_debug_string_ex("ble R<",BleDMABuffer,ble_rx_count);
        memcpy(blerxbuffer, BleDMABuffer, ble_rx_count);
        memset(BleDMABuffer, 0, sizeof(BleDMABuffer));
        /* disable DMA and reconfigure */
        dma_channel_disable(DMA0, DMA_CH5);
        dma_transfer_number_config(DMA0, DMA_CH5, BSP_BLE_RX_BUF_SIZE);
        dma_channel_enable(DMA0, DMA_CH5);
    }
}
