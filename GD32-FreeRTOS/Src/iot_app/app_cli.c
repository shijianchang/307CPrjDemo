#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "mqtt_protocol.h"
#include "..\utils\co_debug.h"
#include "..\utils\utility.h"
#include "..\iot_app\app_sm.h"
#include "..\utils\c_defs.h"
#include "..\iot_driver\hal_dr_rtc.h"
#include "..\iot_driver\interface_driver.h"
#include "..\ota_mode\config_op.h"
#include "..\iot_task\rs485_task.h"


extern LTE_STATE    gLteCurrentState;
extern GPS_INFO     gGPSInfo;
extern IOT_Info     gIOTInfo;
extern MC_INFO      gMCInfo;
extern OTA_Info     gOtaStat;
extern bool         gbInTest;


static void echo_at_cmd(int argc, char **argv)
{
    uint8_t i = 0;
    for (i = 0; i < argc; i++)
    {
        log_debug("[echo]argv[%d]=%s\r\n", i, argv[i]);
    }
}


void At_RMTLOCK(int argc, char **argv)
{
    log_debug_t("[At_RMTLOCK]>%d\r\n", argc);
    echo_at_cmd(argc, argv);
    if (!gbInTest)
        return;
    if (NULL != strstr(argv[0], "1"))
    {
        if (gIOTInfo.IotState != DEVICE_STATE_LOCK)
        {
            gIOTInfo.IotState = DEVICE_STATE_UNLOCK2LOCK;
        }
    }
    else if (NULL != strstr(argv[0], "0"))
    {
        //gIOTInfo.IotState = DEVICE_STATE_UNLOCK_POWER_OFF;
        if (gIOTInfo.IotState != DEVICE_STATE_UNLOCK )
        {
            gIOTInfo.IotState = DEVICE_STATE_LOCK2UNLOCK;
        }
    }
    else
    {
        LogToBleAnd485("CMD MISS!\r\n");
    }
}


void At_RMTLOC(int argc, char **argv)
{
    log_debug_t("[At_RMTLOC]>%d\r\n", argc);
    echo_at_cmd(argc, argv);

    TriggerGPSReport();
}


void At_RMTLOCKBAT(int argc, char **argv)
{
    log_debug_t("[At_RMTLOCKBAT]>%d\r\n", argc);
    echo_at_cmd(argc, argv);

    if (NULL != strstr(argv[0], "1"))
    {
        hal_motor_forward();
        vTaskDelay(pdMS_TO_TICKS(500));

        hal_motor_stop();
        gIOTInfo.BatLockState = BAT_LOCK;
    }
    else if (NULL != strstr(argv[0], "0"))
    {
        if(gpio_input_bit_get(GPIOC, GPIO_PIN_14) == SET)
        {
            hal_motor_reverse();
            //vTaskDelay(pdMS_TO_TICKS(500));

            while(gpio_input_bit_get(GPIOC, GPIO_PIN_14) == RESET);
            vTaskDelay(pdMS_TO_TICKS(200));
            hal_motor_stop();

            vTaskDelay(pdMS_TO_TICKS(500));
            hal_motor_forward();
            vTaskDelay(pdMS_TO_TICKS(500));
            hal_motor_stop();
            vTaskDelay(pdMS_TO_TICKS(200));
        }

        if (GetLockSwitchState(1) == 1)//still locked
        {
            gIOTInfo.Warning |= 1 << DEVICE_WARNING_BAT_LOCK;
        }
        else
        {
            gIOTInfo.Warning &= ~(1 << DEVICE_WARNING_BAT_LOCK);
        }
    }
    else
    {
        LogToBleAnd485("CMD MISS!\r\n");
    }
}


void At_RMTUFIND(int argc, char **argv)
{
    log_debug_t("[At_RMTUFIND]>%d\r\n", argc);
    echo_at_cmd(argc, argv);

    PlayVoiceTTS("车辆在这里，车辆在这里", 1);
}


void At_RMTOFIND(int argc, char **argv)
{
    log_debug_t("[At_RMTOFIND]>%d\r\n", argc);
    echo_at_cmd(argc, argv);

    PlayVoiceTTS("车辆在这里，车辆在这里", 1);
}


