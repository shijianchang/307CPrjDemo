/**
 * @file app_gps.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-20
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core

#include "c_defs.h"
#include "app_sm.h"
#include "co_debug.h"
#include "app_common.h"
#include "app_gps.h"
#include "hal_dr_io_control.h"
#include "..\iot_driver\interface_driver.h"
extern LTE_STATE gLteCurrentState;
extern IOT_Info gIOTInfo;
GPS_INFO gGPSInfo;
// <1> UTC时间，hhmmss(时分秒)格式
// <2> 定位状态，A=有效定位，V=无效定位
// <3> 纬度ddmm.mmmm(度分)格式(前面的0也将被传输)
// <4> 纬度半球N(北半球)或S(南半球)
// <5> 经度dddmm.mmmm(度分)格式(前面的0也将被传输)
// <6> 经度半球E(东经)或W(西经)
// <7> 地面速率(000.0~999.9节，前面的0也将被传输)
// <8> 地面航向(000.0~359.9度，以真北为参考基准，前面的0也将被传输)
// <9> UTC日期，ddmmyy(日月年)格式
// <10> 磁偏角(000.0~180.0度，前面的0也将被传输)
// <11> 磁偏角方向，E(东)或W(西)
// <12> 模式指示(仅NMEA0183 3.00





/*
{Recv info:AT+GTGPS?
+GTGPS:?
$GNRMC,000000.000,V,0000.000000,N,00000.000000,E,0.000,0.000,,,E,N*2D
$GNGGA,000000.000,0000.000000,N,00000.0}

+GTGPS: $GNRMC,021722.471,V, 只获取到了时间
GNSS?COLD?START?TIMEOUT...
4G模块挂了？
*/
//LTE_SM_STATUS lte_start_gps_action(const char *info)
//{
//    char *p = NULL;
//    char *offset = NULL;
//    GPS_INFO * pGpsInfo = &g_gps_info;
//
//    log_debug_t("\r\n##%s: <%s>##\r\n", __FUNCTION__, info);
//
//    p = (char *)info;
//    while (*p == '\r' || *p == '\n')
//        p++;
//
//
//    if (0 != (p = strstr(info, "GNSS COLD START TIMEOUT")))
//    {
//        log_debug_t("MC665 ERROR RESET\r\n");
//        LTE_EN(0);
//        vTaskDelay(20);
//        LTE_EN(1);
//    }
//
//    //GPS data
//    if (0 != (p = strstr(info, "$GNRMC")))
//    {
//        log_debug_t("P={%s}\r\n",p);
//        // debug code
//        // char TestGpsText[]={"$GNRMC,024813.640,a,3158.4608,N,11848.3737,E,10.05,324.27,150706,,,A*50"};
//        // p = TestGpsText;
//        //    $GNRMC,024813.640,a,3158.4608,N,11848.3737,E,10.05,324.27,150706,,,A*50"
//        //    $GNRMC,000000.000,V,0000.000000,N,00000.000000,E,0.000,0.000,,,E,N*2D
//        // P={$GNRMC,043248.628,V,0000.000000,N,00000.000000,E,0.000,0.000,200323,,E,N*28
//        //end
//        sscanf(p, "$GNRMC,%2d%2d%2d.%d,%c,%f,%c,%f,%c,%f,%f,%2d%2d%2d",
//            &pGpsInfo->hour, &pGpsInfo->min, &pGpsInfo->sec, &pGpsInfo->ms,\
//            &pGpsInfo->status, &pGpsInfo->latitude_value, &pGpsInfo->latitude,\
//            &pGpsInfo->longtitude_value, &pGpsInfo->longtitude,\
//            &pGpsInfo->speed, &pGpsInfo->azimuth_angle,\
//            &pGpsInfo->day, &pGpsInfo->month, &pGpsInfo->year);
//
//        log_debug_t("UTCtime: [%d:%d:%d %d-%d-%d]",pGpsInfo->hour, pGpsInfo->min, pGpsInfo->sec,pGpsInfo->year, pGpsInfo->month, pGpsInfo->day);
//        // ,__FPU_USED=1
//        // log_debug_t("status VA:[%c], latitude:[%f], SN:[%c],longtitude:[%f],EW:[%c]\r\n",pGpsInfo->status, pGpsInfo->latitude_value, pGpsInfo->latitude,pGpsInfo->longtitude_value, pGpsInfo->longtitude);
//    }
//
//    if (0 != (p = strstr(info, "OK"))) //some at cmd only reply OK or ERROR
//    {
//        log_debug_t("last_at_command={%s}\r\n",last_at_command);
//        if(strstr(last_at_command, "AT+GTGPSPOWER=1")){
//
//            // 定时器 30s之后再查询
//            // AT_COMMAND("AT+GTGPS?\r\n", true);
//            g_timer_param.param = 0;
//            strcpy(g_timer_param.at_cmd, "AT+GTGPS?\r\n");
//            xTimerStart(SwtmrAT_GPS_Handle, 0); //开启周期定时器
//
//            return g_lte_sm[START_GPS].status; // START_GPS;
//        }
//    }
//
//    return g_lte_sm[START_GPS].status;
//}
//
//void lte_start_gps_error(const char *info)
//{
//    log_debug_t("\r\n##%s: <%s>##\r\n", __FUNCTION__, info);
//}


TaskHandle_t GPS_STATE_MACHINE_TaskHandle;
char RecvGPSInfoBuf[RESPONSE_LEN_GPS] = {0};//only be used by GPS_STATE_MACHINE_TASK

char ATString[100] = { 0 }; //
int Len = 100; //init to the size of ATString

bool gbTriggerGPSReport = false;
int  gAtGpsCount = 0;

GPS_ERROR StopGPS()
{
    char* pRecvBuf = NULL;
    int GPSOnOff = -1;
    Len = sizeof(ATString);
    memset(ATString, 0, sizeof(ATString));

    pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER?\r\n", QUERYGTGPSPOWER, AT_QUERY, ATString, &Len, 22, 3000);
    if (pRecvBuf == NULL || Len == -1)
    {
        return GPS_QUERY_FAIL;
    }

    if (ParseGPowerQueryPackage(ATString, Len,&GPSOnOff) != AT_SUCCESS)
    {
        return GPS_QUERY_FAIL;
    }

    if(GPSOnOff == 0) //already stopped
    {
        return GPS_NO_ERR;
    }
    else if (GPSOnOff == 1) //GPS has been Started
    {
        Len = sizeof(ATString);
        memset(ATString, 0, sizeof(ATString));

        pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER=0\r\n", SETGTGPSPOWER, AT_SET, ATString, &Len, 20, 3000);
        if (pRecvBuf == NULL || Len == -1)
        {
            return GPS_STOP_FAIL;
        }

        if (ParseOKPackage(ATString, Len) != AT_SUCCESS)
        {
            return GPS_STOP_FAIL;
        }

        gGPSInfo.bGPSOnOff = 0;
        return GPS_NO_ERR;
    }
    else
    {
        return GPS_STOP_FAIL;
    }
}


GPS_ERROR StartGPS()
{
    char* pRecvBuf = NULL;

    int GPSOnOff = -1;
    Len = sizeof(ATString);
    memset(ATString, 0, sizeof(ATString));

    pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER?\r\n", QUERYGTGPSPOWER, AT_QUERY, ATString, &Len, 22, 3000);
    if (pRecvBuf == NULL || Len == -1)
    {
        return GPS_QUERY_FAIL;
    }

    if (ParseGPowerQueryPackage(ATString, Len, &GPSOnOff) != AT_SUCCESS)
    {
        return GPS_QUERY_FAIL;
    }

    if (GPSOnOff ==1) //already started
    {
        return GPS_NO_ERR;
    }
    else if (GPSOnOff == 0) //GPS has been Stopped
    {
        Len = sizeof(ATString);
        memset(ATString, 0, sizeof(ATString));

        pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER=1\r\n", SETGTGPSPOWER, AT_SET, ATString, &Len, 20, 3000);
        if (pRecvBuf == NULL || Len == -1)
        {
            return GPS_START_FAIL;
        }

        if (ParseOKPackage(ATString, Len) != AT_SUCCESS)
        {
            return GPS_START_FAIL;

        }

        gGPSInfo.bGPSOnOff = 1;
        return GPS_NO_ERR;
    }
    else
    {
        return GPS_START_FAIL;
    }
}


GPS_ERROR WarmStartGPS()
{
    char* pRecvBuf = NULL;
    int   GPSOnOff = -1;

    //1. stop GPS
    /*if (StopGPS() != GPS_NO_ERR)
        return GPS_STOP_FAIL;*/
    Len = sizeof(ATString);
    memset(ATString, 0, sizeof(ATString));

    pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER?\r\n", QUERYGTGPSPOWER, AT_QUERY, ATString, &Len, 22, 3000);
    if (pRecvBuf == NULL || Len == -1)
    {
        return GPS_QUERY_FAIL;
    }

    if (ParseGPowerQueryPackage(ATString, Len, &GPSOnOff) != AT_SUCCESS)
    {
        return GPS_QUERY_FAIL;
    }

    if (GPSOnOff == 0) //already stopped
    {
        gGPSInfo.bGPSOnOff = 0;
    }
    else if (GPSOnOff == 1) //GPS has been Started
    {
        Len = sizeof(ATString);
        memset(ATString, 0, sizeof(ATString));

        pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER=0\r\n", SETGTGPSPOWER, AT_SET, ATString, &Len, 20, 3000);
        if (pRecvBuf == NULL || Len == -1)
        {
            return GPS_STOP_FAIL;
        }
        if (ParseOKPackage(ATString, Len) == AT_SUCCESS)
        {
            gGPSInfo.bGPSOnOff = 0;

        }
        //still go to start
    }


    vTaskDelay(pdMS_TO_TICKS(500));


    //2. start GPS
    int Retry = 3; //have to retry here, because in step 4, we stop the GPS, so the GPS is off here
    while (Retry--)
    {
        /*if (StartGPS() != GPS_NO_ERR)  //do not understand why call AT+GTGPSPOWER=1 in fun StartGPS, it will hang on waitforevent, but ok call AT+GTGPSPOWER=1 in this fun
        return GPS_START_FAIL;*/
        Len = sizeof(ATString);
        memset(ATString, 0, sizeof(ATString));

        pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER?\r\n", QUERYGTGPSPOWER, AT_QUERY, ATString, &Len, 22, 3000);
        if (pRecvBuf == NULL || Len == -1)
        {
            return GPS_QUERY_FAIL;
        }

        if (ParseGPowerQueryPackage(ATString, Len, &GPSOnOff) != AT_SUCCESS)
        {
            return GPS_QUERY_FAIL;
        }

        if (GPSOnOff == 1) //already started
        {
            gGPSInfo.bGPSOnOff = 1;
            return GPS_NO_ERR;
        }
        else if (GPSOnOff == 0) //GPS has been Stopped
        {
            Len = sizeof(ATString);
            memset(ATString, 0, sizeof(ATString));

            pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER=1\r\n", SETGTGPSPOWER, AT_SET, ATString, &Len, 20, 3000);
            if (pRecvBuf == NULL || Len == -1)
            {
                continue; //retry
            }
            if (ParseOKPackage(ATString, Len) == AT_SUCCESS)
            {
                gGPSInfo.bGPSOnOff = 1;
                return GPS_NO_ERR;
            }
            else
            {
                continue;
            }
        }
        else
        {
            continue;
        }
    }

    return GPS_START_FAIL;

}


GPS_ERROR ColdStartGPS()
{
    char* pRecvBuf = NULL;
    int GPSOnOff = -1;

    //1. AT + GTGPSSET = 1, \"F1D9060C0400050000001BB0\" //GPS+Beidou
    //2. AT + GTGPSSET = 1, \"F1D90609080002000000FFFFFFFF1501\" //CLEAR star map
    //3. AT + GTGPSEPO = 1
    //4. AT + GTGPSPOWER = 0
    //5. AT + GTGPSPOWER = 1

    //1. set GPS+Beidou
    /*Len = sizeof(ATString);
    memset(ATString, 0, sizeof(ATString));
    pRecvBuf = SendRecvATCmd("AT + GTGPSSET = 1, \"F1D9060C0400050000001BB0\"\r\n", GTGPSSET, AT_SET, ATString, &Len, 3000); //not working
    if (pRecvBuf == NULL || Len == -1)
    {
        return GPS_SET_FAIL;
    }
    if (ParseOKPackage(ATString, Len) != AT_SUCCESS)
    {
        return GPS_SET_FAIL;

    }*/

    ////2. CLEAR star map
    //Len = sizeof(ATString);
    //memset(ATString, 0, sizeof(ATString));
    //pRecvBuf = SendRecvATCmd("AT+GTGPSSET=1,\"F1D90609080002000000FFFFFFFF1501\"\r\n", GTGPSSET, AT_SET, ATString, &Len,55, 3000);
    //if (pRecvBuf == NULL || Len == -1)
    //{
    //  return GPS_SET_FAIL;
    //}
    //if (ParseOKPackage(ATString, Len) != AT_SUCCESS)
    //{
    //  return GPS_SET_FAIL;

    //}

    //3. set APGS
    Len = sizeof(ATString);
    memset(ATString, 0, sizeof(ATString));

    pRecvBuf = SendRecvATCmd("AT+GTGPSEPO=1\r\n", GTGPSEPO, AT_SET, ATString, &Len,18, 3000);
    if (pRecvBuf == NULL || Len == -1)
    {
        //return GPS_AGPS_FAIL;
    }

    if (ParseOKPackage(ATString, Len) != AT_SUCCESS)
    {
        //return GPS_AGPS_FAIL;

    }

    //4. stop GPS
    /*if (StopGPS() != GPS_NO_ERR)
        return GPS_STOP_FAIL;*/
    Len = sizeof(ATString);
    memset(ATString, 0, sizeof(ATString));

    pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER?\r\n", QUERYGTGPSPOWER, AT_QUERY, ATString, &Len, 22, 3000);
    if (pRecvBuf == NULL || Len == -1)
    {
        return GPS_QUERY_FAIL;
    }

    if (ParseGPowerQueryPackage(ATString, Len, &GPSOnOff) != AT_SUCCESS)
    {
        return GPS_QUERY_FAIL;
    }

    if (GPSOnOff == 0) //already stopped
    {
        gGPSInfo.bGPSOnOff = 0;
    }
    else if (GPSOnOff == 1) //GPS has been Started
    {
        Len = sizeof(ATString);
        memset(ATString, 0, sizeof(ATString));

        pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER=0\r\n", SETGTGPSPOWER, AT_SET, ATString, &Len, 20, 3000);
        if (pRecvBuf == NULL || Len == -1)
        {
            return GPS_STOP_FAIL;
        }
        if (ParseOKPackage(ATString, Len) == AT_SUCCESS)
        {
            gGPSInfo.bGPSOnOff = 0;

        }
        //still go to start
    }

    vTaskDelay(pdMS_TO_TICKS(500));


    //5. start GPS
    int Retry = 3; //have to retry here, because in step 4, we stop the GPS, so the GPS is off here
    while (Retry--)
    {
        /*if (StartGPS() != GPS_NO_ERR)  //do not understand why call AT+GTGPSPOWER=1 in fun StartGPS, it will hang on waitforevent, but ok call AT+GTGPSPOWER=1 in this fun
        return GPS_START_FAIL;*/
        Len = sizeof(ATString);
        memset(ATString, 0, sizeof(ATString));

        pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER?\r\n", QUERYGTGPSPOWER, AT_QUERY, ATString, &Len, 22, 3000);
        if (pRecvBuf == NULL || Len == -1)
        {
            return GPS_QUERY_FAIL;
        }

        if (ParseGPowerQueryPackage(ATString, Len, &GPSOnOff) != AT_SUCCESS)
        {
            return GPS_QUERY_FAIL;
        }

        if (GPSOnOff == 1) //already started
        {
            gGPSInfo.bGPSOnOff = 1;
            return GPS_NO_ERR;
        }
        else if (GPSOnOff == 0) //GPS has been Stopped
        {
            Len = sizeof(ATString);
            memset(ATString, 0, sizeof(ATString));

            pRecvBuf = SendRecvATCmd("AT+GTGPSPOWER=1\r\n", SETGTGPSPOWER, AT_SET, ATString, &Len, 20, 3000);
            if (pRecvBuf == NULL || Len == -1)
            {
                continue; //retry
            }

            if (ParseOKPackage(ATString, Len) == AT_SUCCESS)
            {
                gGPSInfo.bGPSOnOff = 1;
                return GPS_NO_ERR;
            }
            else
            {
                continue;
            }
        }
        else
        {
            continue;
        }
    }

    return GPS_START_FAIL;
}


void TriggerGPSReport()
{
    gbTriggerGPSReport = true;
}


void QueryGPSInfo(void)
{
    log_debug_t ("[QueryGPSInfo]>\r\n");
//    int FreeStack = uxTaskGetStackHighWaterMark(NULL);
//    log_debug_t("++++++++++[GPS_NORMAL]FreeStack in task=%d++++++++++\n", FreeStack);
    char* pRecvBuf = NULL;
    int RecvLen = 0;

    if (rgu_state != NORMAL)
    {
        log_debug_t ("[QueryGPSInfo]rgu_state=ota return.\r\n");
        return;
    }

    RecvLen = sizeof(RecvGPSInfoBuf);
    memset(RecvGPSInfoBuf, 0, sizeof(RecvGPSInfoBuf));

    pRecvBuf = SendRecvATCmd("AT+GTGPS?\r\n", GTGPS, AT_QUERY, RecvGPSInfoBuf, &RecvLen, 15, 3000); //error package len is 18
		log_debug_t("SendRecvATCmd RecvLen = %d\r\n",RecvLen);
    if (pRecvBuf != NULL && RecvLen != -1)
    {
//        int FreeStack = uxTaskGetStackHighWaterMark(NULL);
//        if(FreeStack < 100)
//            log_debug_t("FreeStack in QueryGPSInfo=%d\n", FreeStack);
#if 0
        log_debug_t("GPS >> gLteCurrentState: stat=%d imei=%s ccid=%s lac=%d cellid=%d csq=%d unixtm=%d regst=%d simst=%d will=%d rc=%d\r\n",
            gLteCurrentState.LteState,
            gLteCurrentState.IMEI,
            gLteCurrentState.CCID,
            gLteCurrentState.LAC,
            gLteCurrentState.CellId,
            gLteCurrentState.Csq,
            gLteCurrentState.SystemTimeUnix,
            gLteCurrentState.NetRegState,
            gLteCurrentState.bSimReady,
            gLteCurrentState.bWill,
            gLteCurrentState.LoginReason);
#endif
        if (ParseGPSInfoPackage(RecvGPSInfoBuf, RecvLen, &gGPSInfo) != AT_SUCCESS)
        {
					//  log_debug_t("ParseGPSInfoPackage Err \r\n\r\n");  //sjc
            gGPSInfo.GPSErr   = GPS_QUERY_WRONG_AT_FORMAT;
            gGPSInfo.GPSState = GPS_FAIL;
        }
        else
        {
           // gGPSInfo.GPSErr   = GPS_NO_ERR;
            gGPSInfo.GPSState = GPS_NORMAL;
         //   log_debug_t("ParseGPSInfoPackage Success \r\n\r\n");//sjc
            //report to server
            if(gLteCurrentState.LteState >= SERVER_CONNECTED&& gGPSInfo.GPSErr!= GPS_QUERY_FAIL_BAD_SIGNAL)  //--SERVER_LOGIN
                MQTTReportLocation();
        }
    }
    else
    {
        log_debug_t ("[QueryGPSInfo]GPS failed!\r\n");

        gGPSInfo.GPSErr   = GPS_QUERY_WRONG_AT_FORMAT;
        gGPSInfo.GPSState = GPS_FAIL;
    }
}


/**
 * @brief  处理GPS工作状态
 *
 * @param argument
 */
void GPS_STATE_MACHINE_TASK(void *argument)
{
    int Retry = 0;
    static uint32_t GPSCycleCount = 0;

    //--DeviceInit();
    //--gIOTInfo.IotState = DEVICE_STATE_UNLOCK;

    while (1)
    {
        gTaskAliveMonitor.GPSStateTaskCount++;
        if(rgu_state == OTA_PROCESS)
        {
            vTaskDelay(1000);
            continue;
        }
        
        switch (gGPSInfo.GPSState)
        {
            case GPS_NOT_START:
                GPSCycleCount = 0;
                if (gLteCurrentState.LteState > ASSIGN_IP)
                {
                    if ((gGPSInfo.GPSErr = ColdStartGPS()) == GPS_NO_ERR)
                    {
                        Retry = 0;
                        gAtGpsCount = 0;
                        gGPSInfo.GPSState = GPS_NORMAL;
                    }
                    else
                    {
                        Retry = Retry + 1;
                        if (Retry > 10)
                        {
                            //what we can do ?
                            RebootSystem(3);
                        }
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(1000));
                break;
            case GPS_RESTART:
                GPSCycleCount = 0;
                if (gLteCurrentState.LteState > ASSIGN_IP)
                {
                    if ((gGPSInfo.GPSErr = WarmStartGPS()) == GPS_NO_ERR)
                    {
                        Retry = 0;
                        gGPSInfo.GPSState = GPS_NORMAL;
                    }

                    else
                    {
                        Retry = Retry + 1;
                        if (Retry > 10)
                        {
                            gGPSInfo.GPSState = GPS_NOT_START; //try cold start
                            Retry = 0;
                        }

                    }
                }
                vTaskDelay(pdMS_TO_TICKS(1000));
                break;

            case GPS_NORMAL:
                if (gLteCurrentState.LteState > ASSIGN_IP)
                {

                    GPSCycleCount++;

                    if (gbTriggerGPSReport)
                    {
                        gbTriggerGPSReport = false;
                        QueryGPSInfo();
                    }

                    if (gIOTInfo.UnlockQueryInterval < MIN_GPS_QUERY_INTERVAL)
                        gIOTInfo.UnlockQueryInterval = DEFAULT_GPS_UNLOCK_QUERY_INTERVAL;

                    if (gIOTInfo.LockQueryInterval < MIN_GPS_QUERY_INTERVAL)
                        gIOTInfo.LockQueryInterval = DEFAULT_GPS_LOCK_QUERY_INTERVAL;

                    if (gIOTInfo.IotState == DEVICE_STATE_UNLOCK || (gIOTInfo.IotState == DEVICE_STATE_UNLOCK_POWER_OFF))
                    {
                        if (GPSCycleCount % ( /*gIOTInfo.UnlockQueryInterval  sjc*/ 10 * 1000 / GPS_CYCLE_DELAY_TIME) == 0)
                        {
                            QueryGPSInfo();
                        }
                    }
                    else if (gIOTInfo.IotState == DEVICE_STATE_LOCK)
                    {
                        if (GPSCycleCount % (/* sjc gIOTInfo.LockQueryInterval*/ 10 * 1000 / GPS_CYCLE_DELAY_TIME) == 0)
                        {
                            QueryGPSInfo();
                        }
                    }
                    else
                    {
                       // log_debug_t("[GPS_NORMAL]gIOTInfo:UnlockQuery=%d LockQuery=%d Wakeup=%d", gIOTInfo.UnlockQueryInterval, gIOTInfo.LockQueryInterval, gIOTInfo.WakeupInterval);

                        vTaskDelay(pdMS_TO_TICKS(1000));
                    }
                }
                break;
            case GPS_FAIL:
                GPSCycleCount = 0;
                if (gLteCurrentState.LteState > ASSIGN_IP)
                {
                    log_debug_t("GPS retry %d times\n", Retry);
                    QueryGPSInfo();

                    if (gGPSInfo.GPSState == GPS_NORMAL)
                    {
                        Retry = 0;
                    }
                    else
                    {
                        Retry = Retry + 1;
                        if (Retry > 10)
                        {
                            gGPSInfo.GPSState = GPS_NOT_START; //try cold start
                            Retry = 0;
                        }
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(MIN_GPS_QUERY_INTERVAL*1000));
                break;
        }

        //--log_debug_t ("[GPS_STATE]STAT=%d\r\n", gGPSInfo.GPSState);
        vTaskDelay(pdMS_TO_TICKS(GPS_CYCLE_DELAY_TIME));
        gAtGpsCount ++;
    }
}


void gps_init(void)
{
    memset(&gGPSInfo.date, 0, sizeof(Date));

    gGPSInfo.ms             = 0;
    gGPSInfo.GPSErr         = GPS_NO_ERR;
    gGPSInfo.GPSState       = GPS_NOT_START;
    gGPSInfo.azimuth_angle  = 0;
    gGPSInfo.latitude       = 'E';
    gGPSInfo.latitude_value = 0;
    gGPSInfo.longtitude     = 'N';
    gGPSInfo.longtitude_value = 0;

    gGPSInfo.speed          = 0;
    gGPSInfo.status         = 'Z'; //invalid char by default

    gGPSInfo.bGPSOnOff      = 0xff;
    gGPSInfo.StarNum        = 0;
}
