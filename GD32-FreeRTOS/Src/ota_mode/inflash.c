/**
 * @file inflash.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-15
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "inflash.h"
#include "boot_flash.h"
#include "gd32f30x.h"
#include "co_debug.h"

/*!
    \brief      FLASH写
    @Address    操作地址
    @pData      数据指针
    @Size       数据长度
*/
void fmc_flash_write(uint32_t Address, uint32_t *pData, uint16_t Size)
{
    uint32_t wAddr = Address;

    /* unlock the flash program/erase controller */
    fmc_unlock();

    wAddr = Address;

    /* program flash */
    while (wAddr < (Address + Size))
    {
        fmc_word_program(wAddr, *pData);
        wAddr += 4;

        pData++;

        fmc_flag_clear(FMC_FLAG_BANK0_END);
        fmc_flag_clear(FMC_FLAG_BANK0_WPERR);
        fmc_flag_clear(FMC_FLAG_BANK0_PGERR);
    }

    /* lock the main FMC after the program operation */
    fmc_lock();

}

/*!
    \brief      FLASH读
    @Address    操作地址
    @pData      数据指针
    @Size       数据长度
*/
void fmc_flash_read(uint32_t Address, uint8_t *pData, uint16_t Size)
{
    uint32_t rdAddr = Address;

    for (uint16_t dataIndex = 0; dataIndex < Size; dataIndex++)
    {
        pData[dataIndex] = *(__IO uint8_t *)rdAddr;
        rdAddr += 1; //地址累加
    }

}

void fmc_erase_page(uint32_t Page_Address)
{
    // TODO 检测参数是否合理
    fmc_unlock(); // fmc解锁
    /* clear all pending flags */
    fmc_flag_clear(FMC_FLAG_BANK0_END);
    fmc_flag_clear(FMC_FLAG_BANK0_WPERR);
    fmc_flag_clear(FMC_FLAG_BANK0_PGERR);

    /* erase the flash pages */
    fmc_page_erase(Page_Address);

    /* clear all pending flags */
    fmc_flag_clear(FMC_FLAG_BANK0_END);
    fmc_flag_clear(FMC_FLAG_BANK0_WPERR);
    fmc_flag_clear(FMC_FLAG_BANK0_PGERR);

    fmc_lock(); // fmc上锁
}

//连续擦几页 直接擦除AB
void fmc_erase_pages(uint32_t Page_Address, uint8_t page_num)
{
    uint32_t erase_counter = 0;
    uint8_t rtn = 0;
    /* unlock the flash program/erase controller */
    // log_debug_t("fmc_page_erase(-1)\r\n");
    fmc_unlock();
    // log_debug_t("fmc_page_erase(-0)\r\n");
    /* clear all pending flags */
    fmc_flag_clear(FMC_FLAG_BANK0_END);
    fmc_flag_clear(FMC_FLAG_BANK0_WPERR);
    fmc_flag_clear(FMC_FLAG_BANK0_PGERR);

    // log_debug_t("fmc_page_erase(1)\r\n");
    /* erase the flash pages */
    for (erase_counter = 0; erase_counter < page_num; erase_counter++)
    {
        rtn =fmc_page_erase(Page_Address + (FMC_PAGE_SIZE * erase_counter));
        // 出错，返回错误码与地址
        if (rtn != FMC_READY)
        {
            log_debug_t("state erase(%d) erase_counter(%d) address(0x%08x)\r\n",rtn, erase_counter, Page_Address + (FMC_PAGE_SIZE * erase_counter));
            break;
        }
        fmc_flag_clear(FMC_FLAG_BANK0_END);
        fmc_flag_clear(FMC_FLAG_BANK0_WPERR);
        fmc_flag_clear(FMC_FLAG_BANK0_PGERR);
    }

    /* lock the main FMC after the erase operation */
    fmc_lock();
}

void erase_app(uint8_t ab)
{
    if(CURRENT_RUN_A == ab)
    {
        fmc_erase_pages(ADDRESS_APP_A,APP_PAGE_COUNT);
    }
    else if(CURRENT_RUN_B == ab)
    {
        fmc_erase_pages(ADDRESS_APP_B,APP_PAGE_COUNT);
    }
}
