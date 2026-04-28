/*********************************************************************
 * @file co_debug.h
 * @brief
 * @version 1.0
 * @date
 * @author
 *
 * @note
 */

#ifndef __CO_DEBUG_H__
#define __CO_DEBUG_H__

#include "..\iot_driver\bsp_dr_rs485_uart.h"
#include "..\iot_driver\bsp_dr_ble_uart.h"
#include "..\iot_app\at_cli.h"

//#define AT_FORWARD_BLE 1
//#define AT_FORWARD_485 1

#ifdef __cplusplus
extern "C"
{
#endif

/*
EXAMPLE
    SEGGER_RTT_SetTerminal(0);
    SEGGER_RTT_printf(0,"rtt test \r\n");
    SEGGER_RTT_SetTerminal(1);
    SEGGER_RTT_printf(0,"rtt 1111 test\r\n");
    SEGGER_RTT_SetTerminal(2);
    SEGGER_RTT_printf(0,RTT_CTRL_TEXT_YELLOW"rtt terminal 2\r\n");
    log_debug("log_debug output\r\n");
    log_error("log_error output\r\n");
*/

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <stdio.h>

#include "systick.h"

#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "SEGGER_RTT.h"

/*********************************************************************
 * MACROS
 */
#define CONFIG_LOG_OUTPUT  // log control
#define printf SEGGER_RTT_printf  //RTT

#ifdef CONFIG_LOG_OUTPUT

#ifndef CONFIG_LOG_LEVEL
#define CONFIG_LOG_LEVEL                        4
#endif

#define TIMESTAMP (uint32_t)xTaskGetTickCount()

static char OutputBuf[100] = { 0 };
// debug output
#define LogToBleAnd485(format, ...)                 do{memset(OutputBuf,0,sizeof(OutputBuf));sprintf(OutputBuf,format,  ## __VA_ARGS__);hal_ble_uart_send(OutputBuf,strlen(OutputBuf));HALRS485Send(OutputBuf,strlen(OutputBuf));}while(0)
//#define LogToBleAnd485(format, ...)   

#if CONFIG_LOG_LEVEL >= 1
// error terminal 1  red
#define log_error(format, ...)                  do{printf(0,format,  ## __VA_ARGS__);}while(0) // level-1 Error conditions
#define log_error_t(format, ...)                do{log_error("[%d] ",TIMESTAMP);printf(0,format,  ## __VA_ARGS__);}while(0)
#define log_error_array(array, len)             do{int __i; for(__i=0;__i<(len);++__i)log_error("%02X ",((uint8_t *)(array))[__i]);}while(0)
#define log_error_array_ex(note, array, len)    do{log_error("%s: ",note); log_error_array(array,len); log_error("[%dbytes]\r\n",len);}while(0)
#else
#define log_error(format, ...)
#define log_error_t(format, ...)
#define log_error_array(array, len)
#define log_error_array_ex(note, array, len)
#endif
#if CONFIG_LOG_LEVEL >= 2
#define log_warn(format, ...)                   printf(0,format,  ## __VA_ARGS__) // level-2 Warning conditions
#define log_warn_array(array, len)              do{int __i; for(__i=0;__i<(len);++__i)log_warn("%02X ",((uint8_t *)(array))[__i]);}while(0)
#define log_warn_array_ex(note, array, len)     do{log_warn("%s: ",note); log_warn_array(array,len); log_warn("[%dbytes]\r\n",len);}while(0)
#else
#define log_warn(format, ...)
#define log_warn_array(array, len)
#define log_warn_array_ex(note, array, len)
#endif
#if CONFIG_LOG_LEVEL >= 3
#define log_info(format, ...)                   printf(0,format,  ## __VA_ARGS__) // level-3 informational
#define log_info_t(format, ...)                 do{log_info("[%d] ",TIMESTAMP); printf(0,format,  ## __VA_ARGS__);}while(0)
#define log_info_array(array, len)              do{int __i; for(__i=0;__i<(len);++__i)log_info("%02X ",((uint8_t *)(array))[__i]);}while(0)
#define log_info_array_ex(note, array, len)     do{log_info("%s: ",note); log_info_array(array,len); log_info("[%dbytes]\r\n",len);}while(0)
#else
#define log_info(format, ...)
#define log_info_t(format, ...)
#define log_info_array(array, len)
#define log_info_array_ex(note, array, len)
#endif
#if CONFIG_LOG_LEVEL >= 4
#define log_debug(format, ...)                  printf(0,format,  ## __VA_ARGS__) // level-4 debug level message
#define log_debug_t(format, ...)                do{log_debug("[%d:] ",TIMESTAMP);printf(0,format,  ## __VA_ARGS__);}while(0)
#define log_debug_array(array, len)             do{log_debug("[%d] ",len);int __i; for(__i=0;__i<(len);++__i)log_debug("%02X ",((uint8_t *)(array))[__i]);}while(0)
#define log_debug_array_ex(note, array, len)    do{log_debug("%s: ",note); log_debug_array(array,len); log_debug("[%dbytes]\r\n",len);}while(0)
#define log_debug_string(array, len)            do{log_debug("[%d] ",len);int __i; for(__i=0;__i<(len);++__i)log_debug("%c",((uint8_t *)(array))[__i]);}while(0)
#define log_debug_string_ex(note, array, len)   do{log_debug("%s: ",note);log_debug("[%d] ",len);int __i; for(__i=0;__i<(len);++__i)log_debug("%c",((uint8_t *)(array))[__i]);}while(0)
#else
#define log_debug(format, ...)
#define log_debug_t(format, ...)
#define log_debug_array(array, len)
#define log_debug_array_ex(note, array, len)
#define log_debug_string(array, len)
#endif
#else   //not define CONFIG_LOG_OUTPUT
#define log_error(format, ...)
#define log_warn(format, ...)
#define log_info(format, ...)
#define log_debug(format, ...)
#define log_error_array(array, len)
#define log_error_array_ex(note, array, len)
#define log_warn_array(array, len)
#define log_warn_array_ex(note, array, len)
#define log_info_array(array, len)
#define log_info_array_ex(note, array, len)
#define log_debug_array(array, len)
#define log_debug_array_ex(note, array, len)
#endif

#ifdef CONFIG_ASSERT
// Run Time Asserts, It is important for DEBUG
#define co_assert(exp)                  ((void)( (exp) || (__co_assert(#exp, __FILE__, __FUNCTION__, __LINE__), 0)))
#define co_verify(exp)                  ((void)( (exp) || (__co_assert(#exp, __FILE__, __FUNCTION__, __LINE__), 0)))
#else
#define co_assert(exp)
#define co_verify(exp)                  (exp)
#endif

// Compile Time Asserts
#define co_static_assert(exp)           extern char co_static_assert_failed[(exp)?1:-1]

/*********************************************************************
 * TYPEDEFS
 */


/*********************************************************************
 * EXTERN VARIABLES
 */


/*********************************************************************
 * EXTERN FUNCTIONS
 */

/**
 * @brief __co_assert()
 *
 * @param[in] exp
 * @param[in] file
 * @param[in] func
 * @param[in] line
 *
 * @return
 **/
int __co_assert(const char *exp, const char *file, const char *func, int line);

#ifdef __cplusplus
}
#endif

#endif

