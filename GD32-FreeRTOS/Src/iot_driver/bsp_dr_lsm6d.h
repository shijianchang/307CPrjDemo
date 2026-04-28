#ifndef _BSP_LSM6D_H_
#define _BSP_LSM6D_H_

/**
 * Includes
 */
#include "lsm6dsrx_reg.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */
// 定义原始数据变量
#define I2CX                    I2C0
/** I2C Device Address 8 bit format  if SA0=0 -> D5 if SA0=1 -> D7 **/
#define LSM6DSR_I2C_ADD_L                    0xD5U
#define LSM6DSR_I2C_ADD_H                    0xD7U  
#define ADDRESS_SLAVE			((uint8_t)LSM6DSR_I2C_ADD_H)  //ADDRESS_LSM6DSR 

#define LSM6DSR_WHO_AM_I                     0x0FU //Its value is fixed at 6Bh.
#define LSM6DSR_CTRL1_XL                     0x10U
/** Device Identification (Who am I) **/
#define LSM6DSR_ID                           0x6BU

// 定义LSM6DSR寄存器地址
#define LSM6DSR_ACC_REG_BASE 0x28
#define LSM6DSR_GYRO_REG_BASE 0x22

extern stmdev_ctx_t dev_ctx;


float convertAccelData(int16_t accelRawData);
float convertGyroData(int16_t gyroRawData);
void lsm6d_init(void);
int lsm6d_write(uint32_t i2c_periph,uint8_t DevAddress,uint8_t MemAddress,uint8_t* ndata,uint8_t size,uint32_t Timeout);
int lsm6d_read(uint32_t i2c_periph,uint8_t DevAddress,uint8_t MemAddress,uint8_t* ndata,uint8_t size,uint32_t Timeout);

#ifdef __cplusplus
}
#endif

#endif  /**/

