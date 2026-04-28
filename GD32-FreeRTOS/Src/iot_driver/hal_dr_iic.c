/**
 * @file hal_dr_iic.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-05
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "hal_dr_iic.h"
#include "bsp_dr_io_control.h"
#include "hal_dr_io_control.h"
#include "bsp_dr_lsm6d.h"
#include "interface_driver.h"
#include "lsm6dsrx_reg.h"
#include "co_debug.h"


// #define LSM6DSRX_WHO_AM_I 0x0FU // 0x6B
uint8_t buffer[6] = {0};
int16_t angular[3] = {0};
int16_t acceleration[3] = {0};
uint8_t ndata[4] = {0};
void task_G_sensor()
{
}

// IICπ“À¿æÕ∏¥ŒªIC
void hal_sensor_reset()
{
    gpio_bit_reset(SENSOR_ON_PIN_PORT, SENSOR_ON_PIN_GPIO);
}

static void gpio_config(void)
{
    /* connect I2C_SCL_PIN to I2C_SCL */
    /* connect I2C_SDA_PIN to I2C_SDA */
    gpio_init(I2C_SCL_PORT, GPIO_MODE_AF_OD, GPIO_OSPEED_50MHZ, I2C_SCL_PIN);
    gpio_init(I2C_SDA_PORT, GPIO_MODE_AF_OD, GPIO_OSPEED_50MHZ, I2C_SDA_PIN);

    gpio_pin_remap_config(GPIO_I2C0_REMAP,ENABLE);
}

static void i2c_config(void)
{
    /* enable I2C clock */
    rcu_periph_clock_enable(RCU_I2C);
    /* configure I2C clock */
    i2c_clock_config(I2CX, I2C_SPEED, I2C_DTCY_2);
    /* configure I2C address */
    i2c_mode_addr_config(I2CX, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, I2CX_SLAVE_ADDRESS7);
    /* enable I2CX */
    i2c_enable(I2CX);
    /* enable acknowledge */
    i2c_ack_config(I2CX, I2C_ACK_ENABLE);
    // i2c_ack_config(I2CX, I2C_ACK_DISABLE);
}

void hal_IIC_init()
{
    gpio_config();

    i2c_config();

    
    // XXX
    // lsm6d_init();
}

void hal_IIC_reinit()
{
    gpio_init(I2C_SCL_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, I2C_SCL_PIN | I2C_SDA_PIN);
    gpio_bit_set(I2C_SCL_PORT, I2C_SCL_PIN);
    gpio_bit_set(I2C_SCL_PORT, I2C_SDA_PIN);
}

