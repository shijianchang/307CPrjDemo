/**
 * @file bsp_dr_bm253.c
 * @author kaka (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2023-03-17
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include "bsp_dr_bm253.h"


#define	BM253_I2C_ADD			((uint8_t)0x18) 
//#define ADDRESS_SLAVE			((uint8_t)BM253_I2C_ADD) 

/*!
    \file    main.c
    \brief   software_iic_at24c02

    \version 2022-03-18, V2.1.3, firmware for GD32F10x
	
	\author  广州市元芯电子有限公司
	\site    www.meta-mcu.cn
*/

/*
    Copyright (c) 2022, META-MCU Inc.

    Redistribution and use in source and binary forms, with or without modification, 
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this 
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice, 
       this list of conditions and the following disclaimer in the documentation 
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors 
       may be used to endorse or promote products derived from this software without 
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" 
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED 
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, 
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT 
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR 
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) 
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY 
OF SUCH DAMAGE.
*/


#include "gd32f30x.h"
#include <stdio.h>
#include "systick.h"
//#include "soft_iic.h"
//#include "at24cxx.h"

//void USART0_Init(void)
//{
//    rcu_periph_clock_enable(RCU_GPIOA); // 使能GPIOA时钟，串口0对应的PA9引脚在GPIOA
//    rcu_periph_clock_enable(RCU_USART0); // 使能串口0时钟
//
//    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9); // 将PA9初始化为：复用推挽输出、IO速率最高50MHz
//
//    usart_deinit(USART0); //将串口0恢复为默认配置
//    usart_baudrate_set(USART0, 115200); //将串口0配置 波特率 为 115200
//    usart_word_length_set(USART0, USART_WL_8BIT); //将串口0配置 字长 为 8BITS
//    usart_stop_bit_set(USART0, USART_STB_1BIT); //将串口0配置 停止位 为 1BIT
//    usart_parity_config(USART0, USART_PM_NONE); //将串口0配置 校验位 为 不校验
//    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE); // 串口0 配置为 不使能RTS
//    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE); // 串口0 配置为 不使能CTS
//    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE); // 使能串口0的发送功能
//    usart_enable(USART0); // 使能串口0
//}

#include "co_debug.h"

//uint16_t i;
#define I2CX I2C0
#define IIC1_PORT           GPIOB
#define IIC1_SCL_PIN        GPIO_PIN_8
#define IIC1_SDA_PIN        GPIO_PIN_9
#define IIC1_TIMEOUT        (0xFFFFU)

#define DA217E_SLAVE_ADDR   (0x27)
#define DA217E_CHIP_ID      (0x13)

#define REG_WHO_AM_I        (0x01)

void GPIO_init(void)
{
    // rcu_periph_clock_enable(RCU_GPIOC);
    // gpio_init(GPIOC, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_13);
    // gpio_bit_reset(GPIOC, GPIO_PIN_13);	

    rcu_periph_clock_enable(RCU_AF);
    rcu_periph_clock_enable(RCU_GPIOB);
    gpio_init(IIC1_PORT, GPIO_MODE_AF_OD, GPIO_OSPEED_50MHZ, IIC1_SCL_PIN | IIC1_SDA_PIN);
}

void IICx_Init(void)
{
    rcu_periph_clock_enable(RCU_I2C0);
    i2c_clock_config(I2CX, 1000000, I2C_DTCY_2);
    i2c_mode_addr_config(I2CX, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, DA217E_SLAVE_ADDR);//0x64);
    
    i2c_enable(I2CX);
    i2c_ack_config(I2CX, I2C_ACK_ENABLE);
}

void IICx_Write(uint32_t i2c_periph, uint8_t DevAddress, uint8_t MemAddress, uint8_t *ndata, uint8_t size, uint32_t Timeout)
{
    uint32_t Timeout_t = 0;
    uint8_t i = 0;
    
    Timeout_t = Timeout;
    
    while(i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }
    }
    
    i2c_start_on_bus(i2c_periph);
    
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_SBSEND))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }        
    }
    
    i2c_master_addressing(i2c_periph, DevAddress << 1, I2C_TRANSMITTER);
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_ADDSEND))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }        
    }
    
    i2c_flag_clear(i2c_periph, I2C_FLAG_ADDSEND);
    i2c_data_transmit(i2c_periph, MemAddress);
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_TBE))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }        
    }
    
    for(i = 0; i< size; i++)
    {
        i2c_data_transmit(i2c_periph, (*ndata));
        Timeout_t = Timeout;
        while(!i2c_flag_get(i2c_periph, I2C_FLAG_TBE))
        {
            if(Timeout_t > 0)
            {
                Timeout_t--;
            }
            else
            {
                break;
            }               
        }
        ndata++;
    }
    
    i2c_stop_on_bus(i2c_periph);
    Timeout_t = Timeout;
    while(I2C_CTL0(i2c_periph)&0x0200)
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }       
    }
}

void IICx_Read(uint32_t i2c_periph, uint8_t DevAddress, uint8_t MemAddress, uint8_t *ndata, uint8_t size, uint32_t Timeout)
{
    uint32_t Timeout_t = 0;
    uint8_t i = 0;
    
    Timeout_t = Timeout;
    while(i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }
    }
    
    i2c_start_on_bus(i2c_periph);
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_SBSEND))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }       
    }
    
    i2c_master_addressing(i2c_periph, (DevAddress << 1), I2C_TRANSMITTER);
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_ADDSEND))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }       
    }
    
    i2c_flag_clear(i2c_periph, I2C_FLAG_ADDSEND);
    i2c_data_transmit(i2c_periph, MemAddress);
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_TBE))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }          
    }
    
    i2c_stop_on_bus(i2c_periph);
    Timeout_t = Timeout;
    while(I2C_CTL0(i2c_periph) & 0x0200)
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }    
    }
    
    i2c_ack_config(i2c_periph, I2C_ACK_ENABLE);
    Timeout_t = Timeout;
    while(i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }         
    }
    
    i2c_start_on_bus(i2c_periph);
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_SBSEND))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }  
    }
    
    i2c_master_addressing(i2c_periph, (DevAddress << 1), I2C_RECEIVER);
    Timeout_t = Timeout;
    while(!i2c_flag_get(i2c_periph, I2C_FLAG_ADDSEND))
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        } 
    }
    
    i2c_flag_clear(i2c_periph, I2C_FLAG_ADDSEND);
    for(i = 0; i < size; i++)
    {
        if(i == (size-3))
        {
            Timeout_t = Timeout;
            while(!i2c_flag_get(i2c_periph, I2C_FLAG_BTC))
            {
                if(Timeout_t > 0)
                {
                    Timeout_t--;
                }
                else
                {
                    break;
                }                
            }
            i2c_ack_config(i2c_periph, I2C_ACK_DISABLE);
        }
        
        Timeout_t = Timeout;
        while(!i2c_flag_get(i2c_periph, I2C_FLAG_RBNE))
        {
            if(Timeout_t > 0)
            {
                Timeout_t--;
            }
            else
            {
                break;
            }             
        }
        (*ndata) = i2c_data_receive(i2c_periph);
        ndata++;
    }
    
    i2c_stop_on_bus(i2c_periph);
    Timeout_t = Timeout;
    while(I2C_CTL0(i2c_periph) & 0x0200)
    {
        if(Timeout_t > 0)
        {
            Timeout_t--;
        }
        else
        {
            break;
        }   
    }
    
    i2c_ack_config(i2c_periph, I2C_ACK_ENABLE);
}

#define LSM6DSR_I2C_ADD_H 0xD7U                    //用这个
#define ADDRESS_SLAVE ((uint8_t)LSM6DSR_I2C_ADD_H) // ADDRESS_LSM6DSR
#define LSM6DSR_WHO_AM_I 0x0FU // 0x69

int test_da217(void)
{
    uint8_t WhoAmI[3] = {0x0};
    // systick_config();
    GPIO_init();
    IICx_Init();

    IICx_Read(I2CX, DA217E_SLAVE_ADDR, REG_WHO_AM_I, WhoAmI, sizeof(WhoAmI), IIC1_TIMEOUT);
    // IICx_Read(I2CX, ADDRESS_SLAVE, LSM6DSR_WHO_AM_I, WhoAmI, sizeof(WhoAmI), IIC1_TIMEOUT);
    log_debug("ID=[0x%02x]\r\n",WhoAmI[0]);
    while(0)
    {
        //gpio_bit_write(GPIOC, GPIO_PIN_13, SET);
        //delay_1ms(500);
        //gpio_bit_write(GPIOC, GPIO_PIN_13, RESET);
        //delay_1ms(500);
        IICx_Read(I2CX, DA217E_SLAVE_ADDR, REG_WHO_AM_I, WhoAmI, sizeof(WhoAmI), IIC1_TIMEOUT);
        // if(WhoAmI[0] == DA217E_CHIP_ID)
        // {
        //     gpio_bit_write(GPIOC, GPIO_PIN_13, RESET);
        // }
        // else
        // {
        //     gpio_bit_write(GPIOC, GPIO_PIN_13, SET);
        //     delay_1ms(200);
        //     gpio_bit_write(GPIOC, GPIO_PIN_13, RESET);
        //     delay_1ms(200);           
        // }
        vTaskDelay(5000);
    }
    return 0;
}
#define	BM253_I2C_ADD			((uint8_t)0x18) 
//#define ADDRESS_SLAVE			((uint8_t)BM253_I2C_ADD) 
