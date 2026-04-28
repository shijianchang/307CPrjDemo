/**
 * @file config_op.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-16
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "config_op.h"
#include "inflash.h"
#include "boot_flash.h"
#include "gd32f30x.h"
#include "co_debug.h"
#include "utility.h"
#include "..\iot_app\app_mqtt.h"
#include "..\iot_app\app_ota.h"
#include "..\utils\utility.h"
extern IOT_Info        gIOTInfo;
extern MC_INFO         gMCInfo;
extern MQTT_STATE      gMQTTInfo;
extern OTA_PARAM       gOTAParam;
extern uint8_t gFaultRecords[10];
extern uint8_t gCurFaultIndex;
extern uint8_t gRebootCount;

void EraseBootConfig()
{
    fmc_erase_page(ADDRESS_CONFIG);
}

void ReadBootConfig(s_boot_flash *cfg)
{
    if(cfg!=NULL)
    {
        fmc_flash_read(ADDRESS_CONFIG, (uint8_t *)cfg, sizeof(s_boot_flash));
    }
}

void SaveBootConfig(const s_boot_flash cfg)
{
    int Size = sizeof(s_boot_flash);

    if (Size > MAX_IOT_CONFIG_SIZE)
    {
        return;
    }

    static uint8_t SavedConfig[MAX_IOT_CONFIG_SIZE] = { 0 };
    fmc_flash_read(ADDRESS_CONFIG, SavedConfig, Size);

    if (memcmp(&cfg, SavedConfig, Size) != 0)
    {
        // erase
        EraseBootConfig();
        fmc_flash_write(ADDRESS_CONFIG, (uint32_t *)&cfg, Size);
    }
}

void EraseIOTConfig()
{
    fmc_erase_page(ADDRESS_IOT_CONFIG);
}


void ReadIOTConfig(IOT_Info *cfg)
{
    UINT16   checksum, crc;
    static CFG_Info SavedInfo;
    int Size = sizeof(CFG_Info);

    if (cfg != NULL)
    {
        memset(&SavedInfo, 0, sizeof(SavedInfo));

        fmc_flash_read(ADDRESS_IOT_CONFIG, (uint8_t*)&SavedInfo, Size);
        //only overwrite the configuration and IOT state
        log_debug_t("ReadIOTConfig: size=%d\r\n",Size);

        checksum = SavedInfo.CheckSum;

        log_debug_t("[RdIOTCfg]url=%s port=%d usr=%s:%s file=%s crc:A=0x%0x B=0x%0x.\r\n",
            SavedInfo.OTAConfig.Url, SavedInfo.OTAConfig.Port, SavedInfo.OTAConfig.UserName, SavedInfo.OTAConfig.Password,
            SavedInfo.OTAConfig.FileName, SavedInfo.OTAConfig.CrcA, SavedInfo.OTAConfig.CrcB);

        log_debug_t("[RdIOTCfg]RebootCount=%d,iot=%d war=%d unlockTm=%d lockTm=%d wakeTm=%d HBTm=%d vicMod=%d batlock=%d acc=%d batcalib=%f maincalib=%f, speedlimit=%d chkSum=0x%0x\r\n",
            SavedInfo.RebootCount,
            SavedInfo.IotState,
            SavedInfo.Warning,
            SavedInfo.UnlockQueryInterval,
            SavedInfo.LockQueryInterval,
            SavedInfo.WakeupInterval,
            SavedInfo.UnlockHeatBeatInterval,
            SavedInfo.ViechleModel,
            SavedInfo.BatLockStat,
            SavedInfo.AccStat,
            SavedInfo.BakBatCalib,
            SavedInfo.MainBatCalib,
            SavedInfo.SpeedLimit,
            SavedInfo.CheckSum);
        
        crc = fd_crc16(0, (uint8_t*)&SavedInfo, Size - 2);
        log_debug_t("[RdIOTCfg]crc = 0x%0x, flash:chksum = 0x%0x\r\n", crc, checksum);

        if(checksum != crc)
        {
            log_error_t("[RdIOTCfg] crc error! clean iotconfig\r\n");
            // erase
            EraseIOTConfig();
        }
        else
        {
            gIOTInfo.IotState            = SavedInfo.IotState;
            gIOTInfo.UnlockQueryInterval = SavedInfo.UnlockQueryInterval;
            gIOTInfo.LockQueryInterval   = SavedInfo.LockQueryInterval;
            gIOTInfo.WakeupInterval      = SavedInfo.WakeupInterval;
            gIOTInfo.LockHeatBeatInterval = SavedInfo.LockHeatBeatInterval;
            gIOTInfo.UnLockHeatBeatInterval = SavedInfo.UnlockHeatBeatInterval;
            gIOTInfo.AccStat             = SavedInfo.AccStat;
            gIOTInfo.BatLockState        = SavedInfo.BatLockStat;
            gIOTInfo.ViechleModel        = SavedInfo.ViechleModel;
            gIOTInfo.BakBatCalib         = SavedInfo.BakBatCalib;
            gIOTInfo.MainBatCalib        = SavedInfo.MainBatCalib;
            gMCInfo.SpeedLimit           = SavedInfo.SpeedLimit;

            MQTT_STATUS OrgMqttState = gMQTTInfo.MqttState;
            memcpy(&gMQTTInfo, &(SavedInfo.MQTTConfig), sizeof(MQTT_STATE));
            gMQTTInfo.MqttState = OrgMqttState; //do not overwrite mqtt state

            memcpy(&gOTAParam, &(SavedInfo.OTAConfig),sizeof(gOTAParam));

            memcpy(gFaultRecords, SavedInfo.FaultRecord, sizeof(SavedInfo.FaultRecord));
            gCurFaultIndex = SavedInfo.CurFaultIndex;
            gRebootCount = SavedInfo.RebootCount;

            log_debug_t("~~~~~~~~~~~~~~~~~~~~~~~[ReadIOTConfig] MQTT URL=%s, UserName=%s, PWD=%s~~~~~~~~~~~~~~~~~~~~~~~~~\r\n", SavedInfo.MQTTConfig.Url, SavedInfo.MQTTConfig.UserName, SavedInfo.MQTTConfig.Pwd);

        }
        log_debug_t("Fault Records, %d Faults stored: ", gCurFaultIndex);
        dump_hex(gFaultRecords, sizeof(gFaultRecords));
        log_debug_t("[RdIOTCfg] OTA URL=%s ~~~~~~~~~~~~~~~~~~~\r\n", gOTAParam.Url);
    }
}


void SaveIOTConfig(IOT_Info *cfg)
{
    uint16_t crc;
    static CFG_Info SavedInfo;

    int Size = sizeof(CFG_Info);

    static uint8_t SavedConfig[MAX_IOT_CONFIG_SIZE] = { 0 };

    log_debug_t("[SaveIOTConfig]len=%d size=%d.\r\n", Size, MAX_IOT_CONFIG_SIZE);

    if (Size > MAX_IOT_CONFIG_SIZE)
    {
        return;
    }

    SavedInfo.IotState            = gIOTInfo.IotState;
    SavedInfo.UnlockQueryInterval = gIOTInfo.UnlockQueryInterval;
    SavedInfo.LockQueryInterval   = gIOTInfo.LockQueryInterval;
    SavedInfo.WakeupInterval      = gIOTInfo.WakeupInterval;
    SavedInfo.UnlockHeatBeatInterval = gIOTInfo.UnLockHeatBeatInterval;
    SavedInfo.LockHeatBeatInterval = gIOTInfo.LockHeatBeatInterval;
    SavedInfo.BatLockStat         = gIOTInfo.BatLockState;
    SavedInfo.SpeedLimit          = gMCInfo.SpeedLimit;
    SavedInfo.AccStat             = gIOTInfo.AccStat;
    SavedInfo.ViechleModel        = gIOTInfo.ViechleModel;
    memcpy(&(SavedInfo.MQTTConfig), &gMQTTInfo, sizeof(gMQTTInfo));
    memcpy(&(SavedInfo.OTAConfig), &gOTAParam, sizeof(gOTAParam));
    memcpy(SavedInfo.FaultRecord, gFaultRecords, sizeof(SavedInfo.FaultRecord));
    SavedInfo.CurFaultIndex =gCurFaultIndex;
    SavedInfo.RebootCount = gRebootCount;
    SavedInfo.BakBatCalib = gIOTInfo.BakBatCalib;
    SavedInfo.MainBatCalib = gIOTInfo.MainBatCalib;
    crc = fd_crc16(0, (uint8_t*)&SavedInfo, Size - 2);
    log_debug_t("[SaveIOTConfig]CRC = 0x%0x\r\n", crc);

    SavedInfo.CheckSum = crc;

    log_debug_t("[SaveIOTConfig]rebootcount=%d, iot=%d war=%d unlockTm=%d lockTm=%d wakeTm=%d HBTm=%d vicMod=%d bat=%d acc=%d speedlimit=%d chkSum=0x%0x\r\n",
        gRebootCount,
        SavedInfo.IotState,
        SavedInfo.Warning,
        SavedInfo.UnlockQueryInterval,
        SavedInfo.LockQueryInterval,
        SavedInfo.WakeupInterval,
        SavedInfo.LockHeatBeatInterval,
        SavedInfo.ViechleModel,
        SavedInfo.BatLockStat,
        SavedInfo.AccStat,
        gMCInfo.SpeedLimit,
        SavedInfo.CheckSum);
    log_debug_t("Fault Records, %d Faults stored: ", SavedInfo.CurFaultIndex);
    dump_hex(SavedInfo.FaultRecord, sizeof(SavedInfo.FaultRecord));
    log_debug_t("[SaveIOTConfig] OTA URL=%s ~~~~~~~~~~~~~~~~~~~\n", gOTAParam.Url);
    log_debug_t("~~~~~~~~~~~~~~~~~~~~~~~[SaveIOTConfig] MQTT URL=%s, UserName=%s, PWD=%s~~~~~~~~~~~~~~~~~~~~~~~~~\r\n",SavedInfo.MQTTConfig.Url, SavedInfo.MQTTConfig.UserName, SavedInfo.MQTTConfig.Pwd);
    fmc_flash_read(ADDRESS_IOT_CONFIG, SavedConfig, Size);
    if (memcmp(&SavedInfo, SavedConfig, Size) != 0)
    {
        // erase
        EraseIOTConfig();
        fmc_flash_write(ADDRESS_IOT_CONFIG, (uint32_t*)&SavedInfo, Size);
        log_debug_t("SaveIOTConfig: size=%d\r\n", Size);
    }

}
