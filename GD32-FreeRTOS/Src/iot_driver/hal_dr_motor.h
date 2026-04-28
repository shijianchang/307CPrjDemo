#ifndef _HAL_DR_MOTOR_H_
#define _HAL_DR_MOTOR_H_

/**
 * Includes
 */
#include "gd32f30x.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

void hal_motor_stop(void);
void hal_motor_forward(void);
void hal_motor_reverse(void);
void hal_motor1_stop(void);
void hal_motor1_forward(void);
void hal_motor1_reverse(void);

void hal_motor_init(void);

#ifdef __cplusplus
}
#endif

#endif  /**/

