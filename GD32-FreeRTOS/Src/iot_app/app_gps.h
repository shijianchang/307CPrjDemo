#ifndef _APP_GPS_H_
#define _APP_GPS_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "app_common.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef enum _gps_state { GPS_NOT_START, GPS_RESTART, GPS_NORMAL,GPS_FAIL } GPS_STATE;
typedef enum _gps_error { GPS_NO_ERR, GPS_START_FAIL, GPS_STOP_FAIL, GPS_QUERY_FAIL, GPS_AGPS_FAIL, GPS_SET_FAIL, GPS_CFG_FAIL, GPS_QUERY_WRONG_AT_FORMAT, GPS_QUERY_FAIL_BAD_SIGNAL, GPS_QUERY_WRONG_DATE} GPS_ERROR;

/* GNRMC*/
typedef struct _GPS_INFO_STRU
{
    Date date;                      // UTC时间，hhmmss(时分秒)格式
    int ms;
    char        status;             // 状态A-有效,V为非有效接收警告，即当前天线视野上方的卫星个数少于3颗。
    float       latitude_value;     // 纬度ddmm.mmmm(度分)格式(前面的0也将被传输)
    char        latitude;           // 纬度半球N(北半球)或S(南半球)
    float       longtitude_value;   // 经度dddmm.mmmm(度分)格式(前面的0也将被传输)
    char        longtitude;         // 经度半球E(东经)或W(西经)
    float       speed;              // 地面速率(000.0~999.9节，前面的0也将被传输)
    float       azimuth_angle;      // 方位角 
    GPS_STATE   GPSState;
    GPS_ERROR   GPSErr;
    char        bGPSOnOff;
    char        StarNum;
} GPS_INFO;

extern TaskHandle_t GPS_STATE_MACHINE_TaskHandle;
void GPS_STATE_MACHINE_TASK(void *argument);
void QueryGPSInfo(void);
GPS_ERROR ColdStartGPS(void);
GPS_ERROR WarmStartGPS(void);
void gps_init(void);
GPS_ERROR StopGPS(void);
GPS_ERROR StartGPS(void);
void TriggerGPSReport(void);

#ifdef __cplusplus
}
#endif

#endif  /**/
