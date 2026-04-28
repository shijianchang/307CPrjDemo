#ifndef _APP_CLI_H_
#define _APP_CLI_H_

/**
 * Includes
 */
#include "gd32f30x.h"

#ifdef __cplusplus
extern "C" {
#endif



void At_RMTLOCK(int argc, char **argv);
void At_RMTLOC(int argc, char **argv);
void At_RMTLOCKBAT(int argc, char **argv);
void At_RMTUFIND(int argc, char **argv);
void At_RMTOFIND(int argc, char **argv);


#ifdef __cplusplus
}
#endif

#endif  /**/
