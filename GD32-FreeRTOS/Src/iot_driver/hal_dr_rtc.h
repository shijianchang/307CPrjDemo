#ifndef _HAL_DR_RTC_H_
#define _HAL_DR_RTC_H_

/**
 * Includes
 */
#include "..\utils\c_defs.h"
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */


// void rtc_config(uint8_t config,uint32_t interrupt);
void rtc_time_set(uint32_t rtc_time);
uint32_t rtc_time_get(void);
uint32_t hal_get_unix_time(void);
void hal_rtc_set(uint32_t UnixTime);
void hal_rtc_init(void);

#ifdef __cplusplus
}
#endif

#endif  /**/

