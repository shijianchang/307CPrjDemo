#ifndef _BSP_DR_IO_CONTROL_H_
#define _BSP_DR_IO_CONTROL_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "c_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

// ADC
#define ADC4_PIN_PORT GPIOA
#define ADC4_PIN_GPIO GPIO_PIN_4
#define ADC5_PIN_PORT GPIOA
#define ADC5_PIN_GPIO GPIO_PIN_5

#define LED1_PIN_PORT GPIOA
#define LED1_PIN_GPIO GPIO_PIN_11
#define LED2_PIN_PORT GPIOC
#define LED2_PIN_GPIO GPIO_PIN_13

//TTS PA control
#define PA_PIN_PORT GPIOC
#define PA_PIN_GPIO GPIO_PIN_15

//MC665 poweron 拉高
#define MC665_RST_PIN_PORT GPIOA
#define MC665_RST_PIN_GPIO GPIO_PIN_1
#define MC665_WAKE_PIN_PORT GPIOB
#define MC665_WAKE_PIN_GPIO GPIO_PIN_0

//ACC EN
#define ACC_EN_PIN_PORT GPIOA
#define ACC_EN_PIN_GPIO GPIO_PIN_15

//BAT EN
#define BAT_EN_PIN_PORT GPIOB
#define BAT_EN_PIN_GPIO GPIO_PIN_5

//485 EN
#define RS485_EN_PIN_PORT GPIOB
#define RS485_EN_PIN_GPIO GPIO_PIN_2

//SENSOR ON
#define SENSOR_ON_PIN_PORT GPIOA
#define SENSOR_ON_PIN_GPIO GPIO_PIN_7

//LOCK wheel   output
#define LOCK_PIN_PORT GPIOA
#define LOCK_PIN_GPIO GPIO_PIN_12

//Battery LOCK switch
#define SWA_PIN_PORT GPIOC
#define SWA1_PIN_GPIO GPIO_PIN_14

//Helmet LOCK switch
#define SWB_PIN_PORT GPIOD
#define SWB1_PIN_GPIO GPIO_PIN_0
#define SWB2_PIN_GPIO GPIO_PIN_1

//HLK-B40
//复位蓝牙 拉低复位
#define B40_RST_BT_PIN_PORT GPIOB
#define B40_RST_BT_PIN_GPIO GPIO_PIN_12
//input
// STATUS 蓝牙连接状态输出 高电平：未连接，低电平：已连接
#define B40_STATUS_PIN_PORT GPIOA
#define B40_STATUS_PIN_GPIO GPIO_PIN_8
// 模块休眠状态输出， 高电平：全速；低电平：休眠
#define B40_SLEEPOK_PIN_PORT GPIOB
#define B40_SLEEPOK_PIN_GPIO GPIO_PIN_13
//output
// 功能按键 低电平有效
#define B40_MODE_PIN_PORT GPIOB
#define B40_MODE_PIN_GPIO GPIO_PIN_15
// 休眠控制，高电平 进入休眠 ；低电平 退出休眠
#define B40_SLEEP_PIN_PORT GPIOB
#define B40_SLEEP_PIN_GPIO GPIO_PIN_14
//end

//HR9110S 马达
//OUTPUT
#define HR_INA_PIN_PORT GPIOB
#define HR_INA_PIN_GPIO GPIO_PIN_3
#define HR_INB_PIN_PORT GPIOB
#define HR_INB_PIN_GPIO GPIO_PIN_4

#define HR_INA1_PIN_PORT GPIOB
#define HR_INA1_PIN_GPIO GPIO_PIN_6
#define HR_INB1_PIN_PORT GPIOB
#define HR_INB1_PIN_GPIO GPIO_PIN_3  //7 sjc
//END


//0-拉低点亮
//BLUE
#define LED1(a)	if (a)	\
					gpio_bit_set(LED1_PIN_PORT,LED1_PIN_GPIO);\
					else		\
					gpio_bit_reset(LED1_PIN_PORT,LED1_PIN_GPIO);

//RED
#define LED2(a)	if (a)	\
					gpio_bit_set(LED2_PIN_PORT,LED2_PIN_GPIO);\
					else		\
					gpio_bit_reset(LED2_PIN_PORT,LED2_PIN_GPIO);

#define BLE_EN(a)	if (a)	\
					gpio_bit_set(B40_RST_BT_PIN_PORT,B40_RST_BT_PIN_GPIO);\
					else		\
					gpio_bit_reset(B40_RST_BT_PIN_PORT,B40_RST_BT_PIN_GPIO);

#define BLE_SLEEP_EN(a)	if (a)	\
					gpio_bit_set(B40_SLEEP_PIN_PORT,B40_SLEEP_PIN_GPIO);\
					else		\
					gpio_bit_reset(B40_SLEEP_PIN_PORT,B40_SLEEP_PIN_GPIO);
      
#define LTE_EN(a)	if (a)	\
					gpio_bit_set(MC665_RST_PIN_PORT,MC665_RST_PIN_GPIO);\
					else		\
					;//sjc gpio_bit_reset(MC665_RST_PIN_PORT,MC665_RST_PIN_GPIO);
                    
#define BAT_EN(a)	if (a)	\
					gpio_bit_set(BAT_EN_PIN_PORT,BAT_EN_PIN_GPIO);\
					else		\
					gpio_bit_reset(BAT_EN_PIN_PORT,BAT_EN_PIN_GPIO);

#define ACC_EN(a)	if (a)	\
					gpio_bit_set(ACC_EN_PIN_PORT,ACC_EN_PIN_GPIO);\
					else		\
					gpio_bit_reset(ACC_EN_PIN_PORT,ACC_EN_PIN_GPIO);					

#define WHEEL_LOCK_EN(a)	if (a)	\
					gpio_bit_set(LOCK_PIN_PORT,LOCK_PIN_GPIO);\
					else		\
					gpio_bit_reset(LOCK_PIN_PORT,LOCK_PIN_GPIO);					

#define TTS_PA_EN(a)	if (a)	\
					gpio_bit_set(PA_PIN_PORT,PA_PIN_GPIO);\
					else		\
					gpio_bit_reset(PA_PIN_PORT,PA_PIN_GPIO);	

#define SENSOR_EN(a)	if (a)	\
						gpio_bit_set(SENSOR_ON_PIN_PORT,SENSOR_ON_PIN_GPIO);\
						else		\
						gpio_bit_reset(SENSOR_ON_PIN_PORT,SENSOR_ON_PIN_GPIO);					


#ifdef __cplusplus
}
#endif

#endif  /**/

