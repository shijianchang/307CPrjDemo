/******************** (C) COPYRIGHT 2021 MiraMEMS *****************************
* File Name     : mir3da.c
* Author        : dhzhou@miramems.com
* Version       : V1.0
* Date          : 15/01/2021
* Description   : Demo for configuring mir3da
*******************************************************************************/
#include "mir3da_standard.h"
#include "gd32f30x.h"
#include "co_debug.h"

#include "hal_dr_iic.h"
#define I2CX                    I2C0

u8_m i2c_addr = I2CX_SLAVE_ADDRESS7;
s16_m offset_x=0, offset_y=0, offset_z=0;


#include "gd32f30x.h"

#define DA217_ADDR i2c_addr //0x64

void iic_write_byte(uint8_t reg, uint8_t byte)
{
    /* send start condition */
    // i2c_start_on_bus(I2C0, I2C_WRITE);
    i2c_start_on_bus(I2C0);

    /* wait for start condition sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_SBSEND));

    /* send device address */
    i2c_master_addressing(I2C0, DA217_ADDR, I2C_TRANSMITTER);

    /* wait for address sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_ADDSEND));

    /* clear ADDSEND flag */
    i2c_flag_clear(I2C0, I2C_FLAG_ADDSEND);

    /* send register address */
    i2c_data_transmit(I2C0, reg);

    /* wait for data sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));

    /* send data byte */
    i2c_data_transmit(I2C0, byte);

    /* wait for data sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));

    /* send stop condition */
    i2c_stop_on_bus(I2C0);
}

#if 0
uint8_t iic_read_byte(uint8_t reg)
{
    uint8_t byte;

    /* send start condition */
    i2c_start_on_bus(I2C0, I2C_WRITE);

    /* wait for start condition sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_SBSEND));

    /* send device address */
    i2c_master_addressing(I2C0, DA217_ADDR, I2C_TRANSMITTER);

    /* wait for address sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_ADDSEND));

    /* clear ADDSEND flag */
    i2c_flag_clear(I2C0, I2C_FLAG_ADDSEND);

    /* send register address */
    i2c_data_transmit(I2C0, reg);

    /* wait for data sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));

    /* send repeated start condition */
    i2c_start_on_bus(I2C0, I2C_READ);

    /* wait for start condition sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_SBSEND));

    /* send device address */
    i2c_master_addressing(I2C0, DA217_ADDR, I2C_RECEIVER);

    /* wait for address sent */
    while(!i2c_flag_get(I2C0, I2C_FLAG_ADDSEND));

    /* clear ADDSEND flag */
    i2c_flag_clear(I2C0, I2C_FLAG_ADDSEND);

    /* disable ACK */
    i2c_ack_config(I2C0, I2C_ACK_DISABLE);

    /* wait for data received */
    while(!i2c_flag_get(I2C0, I2C_FLAG_RBNE));

    /* read data byte */
    byte = i2c_data_receive(I2C0);

    /* send stop condition */
    i2c_stop_on_bus(I2C0);

    return byte;
}
#endif

int da217e_read(uint32_t i2c_periph,uint8_t DevAddress,uint8_t MemAddress,uint8_t* ndata,uint8_t size,uint32_t Timeout)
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
            log_debug_t("%d line %d\r\n",Timeout_t, __LINE__); //BM253 挂死这里  设备地址不对？
            // iic_error_handler();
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
    /* disable acknowledge */
    i2c_ack_config(i2c_periph, I2C_ACK_DISABLE);

    #if 1
    /* read data */
    for(int i = 0; i < size; i++)
    {
        /* wait for data received */
        // while(!i2c_flag_get(I2C0, I2C_FLAG_RBNE));
        Timeout_t = Timeout;
        while(!i2c_flag_get(i2c_periph, I2C_FLAG_RBNE))
        {
            if(Timeout_t --<= 0)
            {
                log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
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
    #else
    for(i=0;i<size;i++)
    {
        Timeout_t = Timeout;
        /* wait until the RBNE bit is set */
        while(!i2c_flag_get(i2c_periph, I2C_FLAG_RBNE))
        {
            if(Timeout_t --<= 0)
            {
                log_debug_t("%d line %d\r\n",Timeout_t, __LINE__);
                return -1;
            }
        }
        /* read data from I2C_DATA */
        (*ndata) = i2c_data_receive(i2c_periph);
        ndata++;
    }
    #endif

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

s8_m mir3da_register_read(u8_m addr, u8_m *data_m, u8_m len)
{
    //To do i2c read api
    da217e_read(I2CX, i2c_addr, addr,  (uint8_t *)data_m, len, 1000);
    return 0;
}

s8_m mir3da_register_write(u8_m addr, u8_m data_m)
{
    //To do i2c write api
    iic_write_byte(addr, data_m);
    return 0;
}

s8_m mir3da_register_mask_write(u8_m addr, u8_m mask, u8_m data)
{
    unsigned char tmp_data=0;

    mir3da_register_read(addr, &tmp_data, 1);
    tmp_data &= ~mask;
    tmp_data |= data & mask;
    mir3da_register_write(addr, tmp_data);

    return 0;
}

//Initialization
s8_m mir3da_init(){
    u8_m data_m = 0;
    int i;

    for(i=0; i<3; i++){
        // mir3da_register_read(REG_CHIP_ID, &data_m, 1);
        mir3da_register_read(0, &data_m, 1);
        log_debug_t("------mir3da chip id = 0x%x-----\r\n",data_m);
        if(data_m != 0x13){
            log_debug_t("mir3da_init(%d) return -1\r\n", data_m);
            return -1;
        }

    }
    log_debug_t("------mir3da chip id = 0x%x-----\r\n",data_m);

#if 0
    //softreset
    mir3da_register_write(REG_SPI_CONFIG, 0x24);
    delayms(20);

    mir3da_register_write(REG_RESOLUTION_RANGE, 0x00);  //0x0F; +/-2G,14bit
    mir3da_register_write(REG_ODR_AXIS, 0x05);          //0x10; ODR=125hz
    mir3da_register_write(REG_MODE_BW, 0xB2);           //0x11; suspend mode, osr=8x, bw=1/4odr, autosleep disable

    //load_offset_from_filesystem(offset_x, offset_y, offset_z);    //pseudo-code

    //private register, just do it.
    mir3da_register_write(0x7F, 0x83);
    mir3da_register_write(0x7F, 0x69);
    mir3da_register_write(0x7F, 0xBD);

    //don't pull up sd0 pin
    if(i2c_addr == 0x26){
        mir3da_register_mask_write(0x8C, 0x40, 0x00);
    }
#endif

    return 0;
}

//enable/disable the chip
void mir3da_set_enable(int enable)
{
    if(enable)
        mir3da_register_mask_write(REG_MODE_BW, 0x80, 0x00);    //power on
    else
        mir3da_register_mask_write(REG_MODE_BW, 0x80, 0x80);

    // delayms(100);
    vTaskDelay(100);
}

//Read three axis data, 2g range, counting 12bit, 1G=1000mg=1024lsb
void mir3da_read_raw_data(short *x, short *y, short *z)
{
    u8_m tmp_data[6] = {0};

    mir3da_register_read(REG_ACC_X_LSB, tmp_data, 6);

    *x = ((short)(tmp_data[1] << 8 | tmp_data[0]))>> 4;
    *y = ((short)(tmp_data[3] << 8 | tmp_data[2]))>> 4;
    *z = ((short)(tmp_data[5] << 8 | tmp_data[4]))>> 4;
}


void mir3da_set_fifo_interrupt_enable(int enable)
{
    if(enable){
        mir3da_register_write(REG_FIFO_CTRL, 0x80|0x0A);    //0x14; stream mode, 11 samples
        mir3da_register_write(REG_INT_SET0, 0x08);
        mir3da_register_write(REG_INT_MAP2, 0x02);
    }
    else{
        mir3da_register_write(REG_INT_SET0, 0x00);
        mir3da_register_write(REG_INT_MAP2, 0x00);
    }
}


void mir3da_read_fifo_data_lsb(short *x, short *y, short *z)
{
    u8_m tmp_data[6] = {0};
    u8_m data;
    int fifo_length;

    mir3da_register_read(REG_FIFO_STATUS, &data, 1);
    if( 1 == (data&0x80) )
        log_debug_t("watermark int");
    if( 1 == (data&0x40) )
        log_debug_t("fifo full int");

    fifo_length = data&0x3F;

    for(int i=0; i<fifo_length; i++){
        mir3da_register_read(REG_ACC_X_LSB, tmp_data, 6);

        *(x+i) = ((short)(tmp_data[1] << 8 | tmp_data[0]))>> 4;
        *(y+i) = ((short)(tmp_data[3] << 8 | tmp_data[2]))>> 4;
        *(z+i) = ((short)(tmp_data[5] << 8 | tmp_data[4]))>> 4;
    }
}

//open active interrupt
void mir3da_set_active_interrupt_enable(int enable)
{
    if(enable){
        mir3da_register_write(REG_ACTIVE_DUR, 0x00);
        mir3da_register_write(REG_ACTIVE_THS, 0x14);
        mir3da_register_write(REG_INT_MAP1, 0x04 );
        mir3da_register_write(REG_INT_SET1, 0x87);
    }
    else{
        mir3da_register_write(REG_INT_SET1,0x00 );
        mir3da_register_write(REG_INT_MAP1,0x00 );
    }
}


