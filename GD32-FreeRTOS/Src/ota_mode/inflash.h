#ifndef _IN_FLASH_H_
#define _IN_FLASH_H_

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

void fmc_flash_write(uint32_t Address, uint32_t *pData, uint16_t Size );
void fmc_flash_read(uint32_t Address, uint8_t *pData, uint16_t Size );
void fmc_erase_page(uint32_t Page_Address);
void fmc_erase_pages(uint32_t Page_Address, uint8_t page_num);
void erase_app(uint8_t ab);
int ota_write_allbin(void);

#ifdef __cplusplus
}
#endif

#endif /**/
