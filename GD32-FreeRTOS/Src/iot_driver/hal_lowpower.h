#ifndef _HAL_LOWPOWER_H_
#define _HAL_LOWPOWER_H_

/**
 * Includes
 */

#ifdef __cplusplus
extern "C" {
#endif


#define ALARM_TIME_INTERVAL  (20U)  //20S

/**
 * Func
 */

void lowpower_leave(void);
void lowpower_prepare(void);
void lowpower_entry(void);


#ifdef __cplusplus
}
#endif

#endif  /**/

