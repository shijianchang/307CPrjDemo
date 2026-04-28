#ifndef _BSP_DR_RS485_UART_H_
#define _BSP_DR_RS485_UART_H_

/**
 * Includes
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */
#define RS485_RX_BUF_SIZE 256

void hal_enable_rs485_send(void);
void hal_disable_rs485_send(void);
void rs485_uart_send_block(const char *buffer, uint16_t len);
void hal_rs485_uart_init(void);

#ifdef __cplusplus
}
#endif

#endif  /**/

