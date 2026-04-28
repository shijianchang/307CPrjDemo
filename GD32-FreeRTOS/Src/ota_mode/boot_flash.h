#ifndef _BOOT_FLASH_H_
#define _BOOT_FLASH_H_

/**
 * Includes
 */
#include "gd32f30x.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * Macros
     */

#define BOOT_INFO_FLAG  0x12345678
#define CURRENT_RUN_A   0X0A
#define CURRENT_RUN_B   0X0B

typedef struct BOOT_FLASH
{
    uint32_t    m_flag;         // 0x12345678
    char        m_sw[16];       // SWS1V001  //后面3位做版本 每次升级+1
    char        m_hw[16];
    uint8_t     m_need_update;  //是否需要升级 0-不需要 1-需要
    uint8_t     m_current_app;  //当前运行的AB区  0X0A 0X0B
    uint16_t    m_crc;          //这个结构体数据的校验值 不包括自身 验证读取的数据是否完整
} s_boot_flash;


#define FMC_PAGE_SIZE ((uint16_t)0x800U)                         // BANK0 PAGE=2048
#define ADDRESS_GD32_BASE        0X8000000
#define ADDRESS_CONFIG           0X8005000                       // config 从20K开始 1 page
#define ADDRESS_IOT_CONFIG       0X8006000                       // config 从24K开始 1 page
#define ADDRESS_CONFIG_SIZE      FMC_PAGE_SIZE
#define ADDRESS_APP_OFFSET       0X8000                          // APP区中断向量 预留前面32K  20K boot 12Kconfig
#define ADDRESS_APP_OFFSET_B     0X21000                         // B 区中断向量
#define APP_SIZE                 0X19000                         // 100K  最大112K  这个可以调整
#define APP_PAGE_COUNT (APP_SIZE / FMC_PAGE_SIZE)                // APP 占用页数 擦除的总页数
#define ADDRESS_APP_A  (ADDRESS_GD32_BASE + ADDRESS_APP_OFFSET)  // 0X8008000
#define ADDRESS_APP_B  (ADDRESS_APP_A + APP_SIZE)                // AB区相邻    //0X8021000


#ifdef __cplusplus
}
#endif

#endif /**/
