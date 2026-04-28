#ifndef _BSP_DR_BLE_UART_H_
#define _BSP_DR_BLE_UART_H_

/**
 * Includes
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */
#define BSP_BLE_RX_BUF_SIZE 128

void hal_ble_uart_send(const char *buffer,uint16_t len);
void hal_ble_uart_init(void);

#ifdef __cplusplus
}
#endif

#endif  /**/

