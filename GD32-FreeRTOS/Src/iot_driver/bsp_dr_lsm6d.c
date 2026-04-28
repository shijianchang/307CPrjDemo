/**
 * @file bsp_dr_lsm6d.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-17
 *
 * @copyright Copyright (c) 2023
 *
 */


#include "gd32f30x.h"
#include "bsp_dr_lsm6d.h"
#include "lsm6dsrx_reg.h"

#define CONFIG_LOG_LEVEL 4
#include "co_debug.h"


stmdev_ctx_t dev_ctx;


float convertAccelData(int16_t accelRawData) {
    float accelActualData = ((float) accelRawData * 0.061f) / 1000.0f;
    return accelActualData;
}

float convertGyroData(int16_t gyroRawData) {
    float gyroActualData = ((float) gyroRawData * 4.375f) / 1000.0f;
    return gyroActualData;
}

// https://blog.csdn.net/billjiang2008/article/details/124146622
int32_t port_lsm6d_write(void *handle, uint8_t reg, uint8_t *bufp,uint16_t len)
{
     return lsm6d_write(I2C0,ADDRESS_SLAVE,reg,(uint8_t *)bufp,len,1000);
}

int32_t port_lsm6d_read(void *handle, uint8_t reg, uint8_t *bufp,uint16_t len)
{
    return lsm6d_read(I2C0,ADDRESS_SLAVE,reg,bufp,len,1000);
}

//static int iic_error_flag = 0;
static void iic_error_handler()
{
    log_debug_t("iic_error_handler()\r\n");
//    iic_error_flag = 1;
}

int lsm6d_write(uint32_t i2c_periph,uint8_t DevAddress,uint8_t MemAddress,uint8_t* ndata,uint8_t size,uint32_t Timeout)
{
    uint32_t Timeout_t=0;
    uint8_t i=0;

    Timeout_t = Timeout;

    /* wait until I2C bus is idle */
    while(i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }
    /* send a start condition to I2C bus */
    i2c_start_on_bus(i2c_periph);

    Timeout_t = Timeout;
    /* wait until SBSEND bit is set */
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_SBSEND))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }

    /* send slave address to I2C bus*/
    i2c_master_addressing(i2c_periph, DevAddress, I2C_TRANSMITTER);

    Timeout_t = Timeout;
    /* wait until ADDSEND bit is set*/
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_ADDSEND))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            iic_error_handler();
            return -1;
        }
    }
    /* clear ADDSEND bit */
    i2c_flag_clear(i2c_periph, I2C_FLAG_ADDSEND);

    /* send a data byte */
    i2c_data_transmit(i2c_periph,MemAddress);

    Timeout_t = Timeout;
    /* wait until the transmission data register is empty*/
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_TBE))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }

    for(i=0;i<size;i++)
    {
        /* send a data byte */
        i2c_data_transmit(i2c_periph, (*ndata));

        Timeout_t = Timeout;
        /* wait until the transmission data register is empty*/
        while(!i2c_flag_get(i2c_periph, I2C_FLAG_TBE))
        {
            if(Timeout_t --<= 0)
            {
                log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
                return -1;
            }
        }

        ndata++;
    }
    /* send a stop condition to I2C bus*/
    i2c_stop_on_bus(i2c_periph);

    Timeout_t = Timeout;
    /* wait until stop condition generate */
    while(I2C_CTL0(i2c_periph)&0x0200)
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }
    return 0;
}

int lsm6d_read(uint32_t i2c_periph,uint8_t DevAddress,uint8_t MemAddress,uint8_t* ndata,uint8_t size,uint32_t Timeout)
{
    uint32_t Timeout_t=0;

    Timeout_t = Timeout;
    /******************************************************/
    /*  Send Slave address and Specified Register Address */
    /******************************************************/

    /* wait until I2C bus is idle */
    while(i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }
    /* send a start condition to I2C bus */
    i2c_start_on_bus(i2c_periph);

    Timeout_t = Timeout;
    /* wait until SBSEND bit is set */
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_SBSEND))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }

    /* send slave address to I2C bus*/
    i2c_master_addressing(i2c_periph, DevAddress, I2C_TRANSMITTER);//I2C_RECEIVER       I2C_TRANSMITTER

    Timeout_t = Timeout;
    /* wait until ADDSEND bit is set*/
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_ADDSEND))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__); //BMA...
            iic_error_handler();
            return -1;
        }
    }
    /* clear ADDSEND bit */
    i2c_flag_clear(i2c_periph, I2C_FLAG_ADDSEND);

    /* send a data byte */
    i2c_data_transmit(i2c_periph,MemAddress);

    Timeout_t = Timeout;
    /* wait until the transmission data register is empty*/
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_TBE))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }

    /* send a stop condition to I2C bus*/
    i2c_stop_on_bus(i2c_periph);

    Timeout_t = Timeout;
    /* wait until stop condition generate */
    while(I2C_CTL0(i2c_periph)&0x0200)
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }

    /* enable acknowledge */
    i2c_ack_config(i2c_periph, I2C_ACK_ENABLE);

    /******************************************************/
    /*      Send Slave address and Read Data              */
    /******************************************************/

    Timeout_t = Timeout;
    /* wait until I2C bus is idle */
    while(i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }
    /* send a start condition to I2C bus */
    i2c_start_on_bus(i2c_periph);

    Timeout_t = Timeout;
    /* wait until SBSEND bit is set */
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_SBSEND))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }

    /* send slave address to I2C bus*/
    i2c_master_addressing(i2c_periph, DevAddress, I2C_RECEIVER);

    Timeout_t = Timeout;
    /* wait until ADDSEND bit is set*/
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_ADDSEND))
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
            return -1;
        }
    }
    /* clear ADDSEND bit */
    i2c_flag_clear(i2c_periph, I2C_FLAG_ADDSEND);

    for(int i = 0; i < size; i++)
    {
        /* wait for data received */
        Timeout_t = Timeout;
        while(!i2c_flag_get(i2c_periph, I2C_FLAG_RBNE))
        {
            if(Timeout_t --<= 0)
            {
                log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);//
                return -1;
            }
        }
        /* read data */
        (*ndata) = i2c_data_receive(i2c_periph);
        ndata++;

        /* send NACK for last byte */
        if(i == size - 1)
        {
            i2c_ackpos_config(i2c_periph, I2C_ACKPOS_CURRENT);
            i2c_ack_config(i2c_periph, I2C_ACK_DISABLE);
        }
    }

    /* send a stop condition to I2C bus*/
    i2c_stop_on_bus(i2c_periph);

    Timeout_t = Timeout;
    /* wait until stop condition generate */
    while(I2C_CTL0(i2c_periph)&0x0200)
    {
        if(Timeout_t --<= 0)
        {
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__); //第一次挂在这里 之后锁死了总线
            return -1;
        }
    }

    /* enable acknowledge */
    i2c_ack_config(i2c_periph, I2C_ACK_ENABLE);
    return 0;
}

static void lsm6d_work_init()
{
    uint8_t data;

    data = 0x44;
    lsm6d_write(I2CX, ADDRESS_SLAVE, 0x12, &data, 1, 10000);

    data = 0x4c;
    lsm6d_write(I2CX, ADDRESS_SLAVE, 0x11, &data, 1, 10000);
    data = 0x50;
    lsm6d_write(I2CX, ADDRESS_SLAVE, 0x10, &data, 1, 10000);

    data = 0x90;
    lsm6d_write(I2CX, ADDRESS_SLAVE, 0x10, &data, 1, 10000);
    data = 0x10;
    lsm6d_write(I2CX, ADDRESS_SLAVE, 0x15, &data, 1, 10000);
}

void lsm6d_init()
{
    //stmdev_ctx_t dev_ctx;
    dev_ctx.write_reg = port_lsm6d_write;
    dev_ctx.read_reg  = port_lsm6d_read;
    //dev_ctx.handle = &SENSOR_BUS;

    uint8_t whoamI = 0;

    lsm6dsrx_device_id_get(&dev_ctx, &whoamI);
    log_debug("whoamI 0x%02x\r\n",whoamI);

    lsm6d_work_init();
}
