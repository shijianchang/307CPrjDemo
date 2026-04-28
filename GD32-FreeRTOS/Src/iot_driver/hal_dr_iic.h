#ifndef _HAL_DR_IIC_H_
#define _HAL_DR_IIC_H_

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

/** I2C Device Address 8 bit format  if SA0=0 -> D5 if SA0=1 -> D7 **/
#define LSM6DSR_I2C_ADD_L 0xD5U
#define LSM6DSR_I2C_ADD_H 0xD7U                    //”√’‚∏ˆ
#define ADDRESS_SLAVE ((uint8_t)LSM6DSR_I2C_ADD_H) // ADDRESS_LSM6DSR

#define I2CX_SLAVE_ADDRESS7 ADDRESS_SLAVE
#define I2C_SPEED 100000
#define I2CX I2C0
#define RCU_I2C RCU_I2C0
#define RCU_GPIO_I2C RCU_GPIOB

#define I2C_SCL_PORT GPIOB
#define I2C_SDA_PORT GPIOB
#define I2C_SCL_PIN GPIO_PIN_8
#define I2C_SDA_PIN GPIO_PIN_9
// #define I2C_SCL_PIN        GPIO_PIN_10
// #define I2C_SDA_PIN        GPIO_PIN_11

void task_G_sensor(void);

void hal_IIC_init(void);
void hal_IIC_reinit(void);

#ifdef __cplusplus
}
#endif

#endif  /**/

