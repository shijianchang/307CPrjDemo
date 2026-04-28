/**
 * @file hal_dr_wtd.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-06
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "hal_dr_wtd.h"
#include "..\utils\co_debug.h"
#include "..\iot_driver\hal_dr_rtc.h"
extern uint32_t gSendPubPackageStatistic[10];
TASK_ALIVE gTaskAliveMonitor;  //monitor each task if alive
uint16_t CheckTaskAlive(TASK_ALIVE* pTaskAlive)
{
    uint16_t Value = 0;
    log_debug("BgTaskCount=%d,BleTaskCount=%d,GPSStateTaskCount=%d,LteRecvTaskTime=%d,LteStateTaskCount=%d,MQTTRecvTaskTime=%d,OTATaskCount=%d,RS485TaskTime=%d,VechicleStateTaskCount=%d,VibrTaskCount=%d\n",
        gTaskAliveMonitor.BgTaskCount,
        gTaskAliveMonitor.BleTaskCount,
        gTaskAliveMonitor.GPSStateTaskCount,
        gTaskAliveMonitor.LteRecvTaskTime,
        gTaskAliveMonitor.LteStateTaskCount,
        gTaskAliveMonitor.MQTTRecvTaskTime,
        gTaskAliveMonitor.OTATaskCount,
        gTaskAliveMonitor.RS485TaskTime,
        gTaskAliveMonitor.VechicleStateTaskCount,
        gTaskAliveMonitor.VibrTaskCount);
    for (int i = 0; i < 9; i++)
    {
        log_debug("gSendPubPackageStatistic[%d]=%d, ",i, gSendPubPackageStatistic[i]);
    }
    log_debug("\r\n\r\n");
    if (gTaskAliveMonitor.BgTaskCount == pTaskAlive->BgTaskCount && gTaskAliveMonitor.BgTaskCount!=0)
        Value |= 1;
    if (gTaskAliveMonitor.BleTaskCount == pTaskAlive->BleTaskCount && gTaskAliveMonitor.BleTaskCount != 0)
        Value |= 1 << 1;
    if (gTaskAliveMonitor.GPSStateTaskCount == pTaskAlive->GPSStateTaskCount&& gTaskAliveMonitor.GPSStateTaskCount != 0)
        Value |= 1 << 2;
    
    if (gTaskAliveMonitor.LteStateTaskCount == pTaskAlive->LteStateTaskCount&& gTaskAliveMonitor.LteStateTaskCount != 0)
        Value |= 1 << 3;
   
    if (gTaskAliveMonitor.OTATaskCount == pTaskAlive->OTATaskCount&& gTaskAliveMonitor.OTATaskCount != 0)
        Value |= 1 << 4;
    
    if (gTaskAliveMonitor.VechicleStateTaskCount == pTaskAlive->VechicleStateTaskCount&& gTaskAliveMonitor.VechicleStateTaskCount != 0)
        Value |= 1 << 5;
    if (gTaskAliveMonitor.VibrTaskCount == pTaskAlive->VibrTaskCount&& gTaskAliveMonitor.VibrTaskCount != 0)
        Value |= 1 << 6;

    if (rtc_time_get()-gTaskAliveMonitor.LteRecvTaskTime >10 && gTaskAliveMonitor.LteRecvTaskTime!=0)
        Value |= 1 << 7;//only calc the time of handling msg

    if (rtc_time_get() - gTaskAliveMonitor.MQTTRecvTaskTime > 10 && gTaskAliveMonitor.MQTTRecvTaskTime != 0)
        Value |= 1 << 8; //THIS TASK supposes to be waiting for a long time

    if (rtc_time_get() - gTaskAliveMonitor.RS485TaskTime > 10 && gTaskAliveMonitor.RS485TaskTime != 0)
        Value |= 1 << 9;
    return Value;
}

void FWDGT_Reload(void)
{
    /* uncock fwdgt write protect*/
    fwdgt_write_enable();
    /* feed fwdgt */
    fwdgt_counter_reload();
}

void FWDGT_Init(void)
{
    uint16_t timeout_t = 0xFFFFU;
    /* enable IRC40K */
    rcu_osci_on(RCU_IRC40K);

    /* wait till IRC40K is ready */
    while (SUCCESS != rcu_osci_stab_wait(RCU_IRC40K))
    {
        if (timeout_t > 0)
            timeout_t--;
        else
            break;
    }

    /* configure FWDGT counter clock: 40KHz(IRC40K) / 64 = 0.625 KHz */
    fwdgt_config(8 * 500, FWDGT_PSC_DIV64); // t = (1/0.625)x(8x500) = 6.4s

    fwdgt_write_disable();
    /* After 1.6 seconds to generate a reset */
    fwdgt_enable();
}


