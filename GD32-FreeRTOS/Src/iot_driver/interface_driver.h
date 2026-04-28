#ifndef _INTERFACE_DR_H_
#define _INTERFACE_DR_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "..\iot_driver\hal_dr_rtc.h"
#include "..\iot_driver\hal_dr_adc.h"
#include "..\iot_driver\hal_dr_io_control.h"
#include "..\iot_driver\hal_dr_motor.h"
#include "..\iot_driver\hal_dr_wtd.h"
#include "..\ota_mode\config_op.h"


#define MAX_TTS_LENGTH      60
#define COUNT_INTERVAL_MS   3000    // 脉冲计数时间间隔，单位毫秒
#define PULSE_THRESHOLD     5      //几个脉冲

#define LSM6DSRX_OUTX_L_G 0x22U
#define LSM6DSRX_OUTX_L_A 0x28U
typedef enum
{
    E_WHEEL_DISABLE,
    E_WHEEL_IDLE,
    E_WHEEL_RUNNING
}WheelState;
/*
1. 轮动信号，中断方式触发。 一旦出现高电平，开始计时1s，
如果期间高电平个数超过3个，认为轮动触发。
触发后，3s内不再重复触发。
*/
typedef enum
{
    E_TTS_INIT,
    E_TTS_READY,
    E_TTS_RUNNING
}TTSState;

typedef struct _TTS_INFO_STRU
{
    int         cmd;
    int         encoding;
    int         voiceId;
    int         stat;
    int         msgLen;
    char        msgid[40+1];
    char        tts[MAX_TTS_LENGTH+1];
}TTS_INFO;

extern TTS_INFO gTTSInfo;


#ifdef __cplusplus
extern "C" {
#endif


/**
 * Macros
 */
#define MAIN_BAT_CONNECT_MIN_VOL 28  //28v

int hal_lsm6d_actual_data(void);   //lsm6d
int hal_lsm6d_accel_data(float *accelXData, float *accelYData, float *accelZData);
uint8_t GetWheelState(void);
void hal_get_lsm6d_angular(int16_t *data);
void hal_get_lsm6d_acceleration(int16_t *data);
uint32_t GetSystemTime(void);
void SetSystemTime(uint32_t time);
uint8_t GetLockSwitchState(uint8_t index);
void get_voltage(s_adc_value* pAdcValue);
uint8_t BackupBatVol2SOC(float Vol);
int NTCVol2Temp(double Vol);
int GetBackupBatTemp(void);
void ResetLTE(void);
int PlayVoiceTTS(char* pContent, int Encoding);

void EnableWheelDetection(void);
void DisableWheelDetection(void);
void RebootSystem(uint8_t FaultCode);
void HWReboot(void);
bool isMainBatConnected(void);
void HALRS485Send(const char *buffer, uint16_t len);
void SensorInit(void);
void wheel_init(void);
uint8_t GetACCState(void);
#ifdef __cplusplus
}
#endif

#endif  /**/

