#ifndef _BSP_DR_LTE_UART_H_
#define _BSP_DR_LTE_UART_H_

/**
 * Includes
 */



#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

#define UART_MAXLEN	500
#define LTE_UART_MAXLEN 1600   //sjc  1200
#define LTE_SEND_CMD_LEN 200

#define DMA_BUFFER_SIZE 3

#define BSP_LTE_RX_BUF_SIZE LTE_UART_MAXLEN

extern char lte_uart_dma[DMA_BUFFER_SIZE][LTE_UART_MAXLEN];
extern unsigned int lte_uart_dma_index;

void hal_lte_uart_send(uint8_t *buffer,uint16_t len);
void hal_lte_uart_init(void);

#ifdef __cplusplus
}
#endif

#endif  /**/

