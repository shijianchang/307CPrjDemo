#ifndef _APP_OTA_H_
#define _APP_OTA_H_

/**
 * Includes
 */
#include "gd32f30x.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

#define  FTP_URL             "\"111.231.250.105\""
#define  FTP_PORT            21
#define  FTP_USERNAME        "\"ftpuser1\""
#define  FTP_PASSWORD        "\"test\""
    
typedef struct _ota_parameter {
    char        Url[32];
    char        UserName[32];
    char        Password[16];
    char        Path[128];
    char        FileName[32];
    uint16_t    CrcA;
    uint16_t    CrcB;
    uint16_t    Port;
}OTA_PARAM;

void InitOTA(void);

void lte_ota_process(const char *info, int length);
void ota_reboot(void);

#ifdef __cplusplus
}
#endif

#endif  /**/
