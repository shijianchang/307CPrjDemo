#ifndef _APP_COMMON_H_
#define _APP_COMMON_H_

/**
 * Includes
 */
#include "gd32f30x.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core
#include "queue.h"
#include "c_defs.h"
#include "timers.h"
#include "..\iot_driver\bsp_dr_lte_uart.h"
#include "..\iot_app\app_mqtt.h"
#include "..\iot_app\app_ota.h"
#ifdef __cplusplus
extern "C" {
#endif

#define MAJOR_VERSION 1
#define MINOR_VERSION 23
#define VERSION_STRING "Commit 152\n"

#define DEFAULT_GPS_LOCK_QUERY_INTERVAL     600     //S  > 1s
#define DEFAULT_GPS_UNLOCK_QUERY_INTERVAL   5

#define MIN_GPS_QUERY_INTERVAL              2       //
#define DEFAULT_GPS_WAKEUP_INTERVAL         1800    //30MIN
#define MIN_HB_INTERVAL                     5
#define DEFAULT_HB_UNLOCK_INTERVAL          10       //5S
#define DEFAULT_HB_LOCK_INTERVAL            180       //60S
#define GPS_CYCLE_DELAY_TIME                100     //100MS
#define MAX_IOT_CONFIG_SIZE                 500

#define CHECKSUMPOS                         (MAX_IOT_CONFIG_SIZE)
#define CHECKSUMNUM                         2

#define MAIN_BAT_PROTECTION_LOW_VOL         30      ///30v
#define BACKUP_BAT_PROTECTION_LOW_VOL       3.35    ///
#define BACKUP_BAT_PROTECTION_LOW_TEMP      -10     //
#define BACKUP_BAT_PROTECTION_HIGH_TEMP     60
#define BACKUP_BAT_PROTECTION_OTA_VOL       3.6
#define OTA_RSSI_MIN                        -65

#define MQTT_MAX_LEN 500
#define MQTT_QUEUE_LEN 4
/**
 * Macros
 */

#pragma pack(1)

typedef enum _lte_sm_status {
        START = 0,                  // 0
        BOOT_UP,                    // 1
        READ_SIM_ID,                // 2
        CHECK_SIGNAL,               // 3
        CHECK_OPERATOR,             // 4
        CHECK_REG,                  // 5
        /*START_GPS,*/
        ASSIGN_IP,                  // 6
        LTE_MQTT_USER,              // 7
        LTE_MQTT_OPEN,              // 8
        LTE_MQTT_SUB_TOPIC,         // 9
        SERVER_CONNECTED,           // 10
        SERVER_REGISTERED,          // 11
        SERVER_LOGIN                // 12
} LTE_SM_STATUS;



typedef struct _lte_state {
    LTE_SM_STATUS   LteState;
    char            IMEI[32];
    char            CCID[32];
    char            MAC[64];
    int             LAC;
    int             CellId;
    int             Csq;
    //yy/mm/dd,hh/mm/ss from GPS
    Date            SystemTime;
    uint32_t        SystemTimeUnix;
    unsigned        char IP[4];
    int             NetRegState;
    bool            bSimReady;
    bool            bWill;
    int             LoginReason; //0 初始开机或者未知原因重启
                                 //1 连续10次未登陆系统时，重启系统  TODO
                                 //2 GPS连续10分钟输出错误，重启系统   TODO
}LTE_STATE;


typedef enum _device_state
{
        DEVICE_STATE_UNKNOWN = 0      , // 0
        DEVICE_STATE_UNLOCK           , // 1
        DEVICE_STATE_UNLOCK_POWER_OFF , // 2
        DEVICE_STATE_LOCK             , // 3
        DEVICE_STATE_SLEEP            , // 4
        DEVICE_STATE_LOCK2UNLOCK      , // 5
        DEVICE_STATE_UNLOCK2LOCK      , // 6
        DEVICE_STATE_FORCE_LOCK2UNLOCK, // 7
        DEVICE_STATE_FORCE_UNLOCK2LOCK, // 8
        DEVICE_STATE_LOCK2UNLOCK_TEMP , // 9
        DEVICE_STATE_UNLOCK2LOCK_TEMP   // 10

} DeviceState;

typedef enum _ota_state
{
    OTA_STATE_UNKNOWN = 0,  // 0
    OTA_STATE_FTPOPEN    ,  // 1
    OTA_STATE_FTPGET     ,  // 2
    OTA_STATE_FTPRCV     ,  // 3
    OTA_STATE_FTPTRAN    ,  // 4
    OTA_STATE_FTPEOF     ,  // 5
    OTA_STATE_FTPCLOSE      // 6
} OTA_STATE;

typedef enum _warning_type {
    DEVICE_WARNING_NORMAL = 0,          // 0
    DEVICE_WARNING_SHAKE,               // 1
    DEVICE_WARNING_FALL,                // 2
    DEVICE_WARNING_WHEEL,               // 3
    DEVICE_WARNING_OUTOFRANGE,          // 4
    DEVICE_WARNING_LOW_BAT,             // 5
    DEVICE_WARNING_LOW_BACKUP_BAT,      // 6
    DEVICE_WARNING_TEMP_BACKUP_BAT,     // 7
    DEVICE_WARNING_BAT_LOCK,            // 8
    DEVICE_WARNING_FALLEN               // 9
} WARNING_TYPE;

typedef enum _viechle_model { VIECHLE_C5, VIECHLE_C7, VIECHLE_MOPED ,VIECHLE_DAXIANG }VIECHLE_MODEL;

typedef enum _acc_stat { VIECHLE_OFF, VIECHLE_ON } ACC_STAT;

typedef enum _bat_lock_stat { BAT_LOCK_UNKNOWN, BAT_LOCK, BAT_UNLOCK } BAT_LOCK_STAT;


typedef enum { E_BLE_MODE_TR = 0, E_BLE_MODE_AT } E_BLE_MODE_TR_AT;
typedef enum { E_WAKEUP = 0, E_SLEEP } E_BLE_STATUS;
typedef enum _ble_status { BLE_STATUS_CONNECTED, BLE_STATUS_DISCONNECTED }BLE_STATUS;

typedef struct _iot_info {
    DeviceState IotState;
    uint32_t  Warning;   //can be combined by WARNING_TYPE
    //uint8_t BackupBatteryLevel;
    uint16_t  UnlockQueryInterval;      //单位秒，正常工作时的定位查询间隔，可以通过后台配置
    uint16_t  LockQueryInterval;        //单位秒，锁车时的定位查询间隔，可以通过后台配置
    uint16_t  WakeupInterval;           //单位秒，休眠唤醒的定位查询间隔，可以通过后台配置
    uint16_t  LockHeatBeatInterval;
    uint16_t  UnLockHeatBeatInterval;
    uint8_t   AccStat;
    VIECHLE_MODEL ViechleModel;
    BAT_LOCK_STAT BatLockState;
    float     MainBatCalib;
    float     BakBatCalib;
}IOT_Info;

typedef struct _cfg_info {
    DeviceState     IotState;
    MQTT_STATE      MQTTConfig;
    OTA_PARAM       OTAConfig;
    uint16_t        Warning;
    uint16_t        UnlockQueryInterval;      //单位秒，正常工作时的定位查询间隔，可以通过后台配置
    uint16_t        LockQueryInterval;        //单位秒，锁车时的定位查询间隔，可以通过后台配置
    uint16_t        WakeupInterval;           //单位秒，休眠唤醒的定位查询间隔，可以通过后台配置
    uint16_t        UnlockHeatBeatInterval;
    uint16_t        LockHeatBeatInterval;
    VIECHLE_MODEL   ViechleModel;
    BAT_LOCK_STAT   BatLockStat;
    uint16_t        AccStat;
    uint8_t         SpeedLimit;
    uint8_t         FaultRecord[10];
    uint8_t         CurFaultIndex;
    uint8_t         RebootCount;
    float           MainBatCalib;
    float           BakBatCalib;
    uint16_t        CheckSum;
}CFG_Info;

typedef struct _MC_info
{
    //santroll part
    //version 1 and 2
    uint8_t Ver;
    uint16_t Vol;  //0.1v
    uint16_t Cur; //0.1A
    uint16_t Pulse; //in 500ms
    int Speed; //km/h, for santroll, it is percentage of max speed,should be translated
    uint16_t UnderVol;
    uint16_t CurrentLimit;
    uint8_t Fault; //Combine of SANTROLL_FAULT
    ///verison 3
    uint8_t Manufacturer;
    uint8_t Model;
    uint8_t SwVer;
    uint8_t FunctionState;

    //C5 specific part
    uint32_t Mileage; //Unit meter
    uint32_t SingleRideMileage; //Unit meter
    uint8_t  SpeedLimit;

    //common
    uint8_t bWheelLock;
}MC_INFO;

typedef enum _swtimer //SW TIMER ID
{
    E_HW_TEST_ID =1,
    E_HW_MT1_ID,
    E_HW_MT2_ID,
    E_DELAY_AT_ID,
    E_AT_GPS_ID,
    E_AT_OTA_ID,
    //...
}e_swtimer;


typedef struct _ota_info {
    OTA_STATE OtaState;
    uint16_t  LastATCmd;
    uint16_t  AtStat;
    uint32_t  Count;
}OTA_Info;
// typedef enum _lte_sm_status{START = 0, START_GPS, DETECT_SIM_CARD, CONFIG, CONNECT_TCP, LOGINNING, LOGIN_SUCCESS} lte_sm_status;


typedef __packed struct __dma_idx{ //queue item size of rs232Queue is uint32_t so we can use 2 uint16_t here.
    uint16_t    buff_len;
    uint16_t    index;
}dma_idx;

typedef struct _timer_param{
    int param; //0 - need to execute at command in timeout handler; 1 - means need to check why last at command timeout.
    int repeat_count;
    int repeat_timeout;
    char at_cmd[LTE_SEND_CMD_LEN];
}timer_param;
extern timer_param g_timer_param;

typedef __packed struct __mqtt_msg{ //queue item size of rs232Queue is uint32_t so we can use 2 uint16_t here.
    uint16_t    len;
    char        msg[MQTT_MAX_LEN];
    bool        bUsed;
}mqtt_msg;

typedef struct _task_alive {
    uint32_t BgTaskCount;
    uint32_t VechicleStateTaskCount;
    uint32_t LteRecvTaskTime;
    uint32_t LteStateTaskCount;
    uint32_t GPSStateTaskCount;
    uint32_t BleTaskCount;
    uint32_t RS485TaskTime;
    uint32_t MQTTRecvTaskTime;
    uint32_t OTATaskCount;
    uint32_t VibrTaskCount;
}TASK_ALIVE;
#pragma pack()



extern QueueHandle_t modemQueueHandle;
extern QueueHandle_t RS485QueueHandle;
extern QueueHandle_t MqttQueueHandle;


extern TimerHandle_t Swtmr1_Handle;
extern TimerHandle_t SwtmrMT_Handle;
extern TimerHandle_t SwtmrMT2_Handle;
extern TimerHandle_t SwtmrAT_Send_Handle;
extern TimerHandle_t SwtmrAT_GPS_Handle;
extern TimerHandle_t SwtmrAT_OTA_Handle;

extern TASK_ALIVE gTaskAliveMonitor;  //monitor each task if alive
void app_common(void);
void AbnormalRebootDetection(void);

#ifdef __cplusplus
}
#endif

#endif  /**/
