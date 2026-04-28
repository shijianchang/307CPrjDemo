#ifndef _CONFIG_OP_H_
#define _CONFIG_OP_H_

/**
 * Includes
 */

#include "gd32f30x.h"
#include "boot_flash.h"
#include "..\iot_app\app_common.h"
#ifdef __cplusplus
extern "C"
{
#endif

/**
 * Macros
 */

void SaveBootConfig(const s_boot_flash cfg);
void ReadBootConfig(s_boot_flash *cfg);
void EraseBootConfig(void);
void EraseIOTConfig(void);
void ReadIOTConfig(IOT_Info *cfg);
void SaveIOTConfig(IOT_Info *cfg);

#ifdef __cplusplus
}
#endif

#endif /**/
