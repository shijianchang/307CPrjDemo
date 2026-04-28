#ifndef _HAL_DR_IO_CONTROL_H_
#define _HAL_DR_IO_CONTROL_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "c_defs.h"
#include "..\iot_app\app_common.h"
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

void hal_led_b(bool sta);
void hal_led_r(bool sta);
void hal_acc_en(bool sta);
void hal_bat_en(bool sta);
void hal_sensor_en(bool sta);
void hal_lte_reset_en(bool sta);
void hal_lte_reset(void);
void hal_ble_reset_en(bool sta);
BLE_STATUS hal_ble_get_status(void);
void hal_ble_sleep_en(bool sta);
void hal_all_io_init(void);
void hal_tts_pa_en(bool sta);
void hal_wheel_lock_en(bool sta);
FlagStatus hal_get_led_b(void);
FlagStatus hal_get_led_g(void);
FlagStatus hal_get_led_r(void);
FlagStatus hal_get_acc(void);
#ifdef __cplusplus
}
#endif

#endif  /**/

