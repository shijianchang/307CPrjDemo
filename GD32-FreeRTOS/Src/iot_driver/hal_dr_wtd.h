#ifndef _HAL_WTD_H_
#define _HAL_WTD_H_

/**
 * Includes
 */
#include "..\iot_app\app_common.h"
#ifdef __cplusplus
extern "C" {
#endif


/**
 * Macros
 */

void FWDGT_Reload(void);
void FWDGT_Init(void);
uint16_t CheckTaskAlive(TASK_ALIVE* pTaskAlive);

#ifdef __cplusplus
}
#endif

#endif  /**/

