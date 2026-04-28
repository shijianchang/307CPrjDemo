#ifndef _LED_TASK_H_
#define _LED_TASK_H_

/**
 * Includes
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

extern TaskHandle_t LEDTaskHandle;

void Task_LED(void *argument);

#ifdef __cplusplus
}
#endif

#endif  /**/

