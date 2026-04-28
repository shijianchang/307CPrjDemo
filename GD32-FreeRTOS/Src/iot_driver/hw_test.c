/**
 * @file hw_test.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-13
 *
 * @copyright Copyright (c) 2023
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include "gd32f30x.h"
#include "hw_test.h"
#include "bsp_dr_io_control.h"
#include "co_debug.h"

#include "bsp_dr_ble_uart.h"
#include "hal_dr_motor.h"

#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "timers.h"
#include "..\iot_app\app_common.h"
#include "..\iot_driver\interface_driver.h"
#include "..\iot_app\app_sm.h"
#include <math.h>


//测试硬件
// at_cli.c 解析之后调用这些接口
uint32_t Token;
extern LTE_STATE gLteCurrentState;
extern bool bGetMac, bSetName, bSetManufactory, bSetTR;
extern uint32_t g_atpls_count;
extern TimerHandle_t Swtmr1_Handle;
extern char RecvGPSInfoBuf[RESPONSE_LEN_GPS];
extern GPS_INFO gGPSInfo;
extern MQTT_STATE      gMQTTInfo;
extern IOT_Info        gIOTInfo;
extern bool gbInTest;
extern uint32_t gToken;
int bWheelRun = false;

static void Swtmr1_Callback(void *parameter);
static void SwtmrMT_Callback(void *parameter);

static void echo_at_cmd(int argc, char **argv)
{
    uint8_t i = 0;
    for (i = 0; i < argc; i++)
    {
        log_debug("argv[%d]=[%s]\r\n", i, argv[i]);
    }
}

/// 通过ble显示log
/*static void ble_log_output(const char *fmt, ...)
{
    va_list args;        //定义一个va_list类型的变量，用来储存单个参数
    va_start(args, fmt); //使args指向可变参数的第一个参数
    vprintf(fmt, args);  //必须用vprintf等带V的
    va_end(args);        //结束可变参数的获取

    // log_debug("[%s]",fmt);
    // hal_ble_uart_send(fmt,strlen(fmt));
}*/

static void Swtmr1_Callback(void *parameter)
{
    TickType_t tick_num1;

    tick_num1 = xTaskGetTickCount(); /* 获取滴答定时器的计数值 */
    tick_num1 = tick_num1 ; //avoid warning

    xTimerStop(Swtmr1_Handle, 0);
    xTimerDelete(Swtmr1_Handle, 0);

    log_debug_t("tick=%d WheelCount=%d\n", Swtmr1_Handle, g_atpls_count);
    bWheelRun = false;
    LogTo485("+WHEEL:%d\r\n", g_atpls_count);
}

#define WHEEL_PIN_PORT GPIOB
#define WHEEL_PIN_GPIO GPIO_PIN_1

#define WHEEL_IO(a)	if (a)	\
					gpio_bit_set(WHEEL_PIN_PORT,WHEEL_PIN_GPIO);\
					else		\
					gpio_bit_reset(WHEEL_PIN_PORT,WHEEL_PIN_GPIO);
/**
 * @brief 
 * 
 * @param argc 
 * @param argv 0/1
 */
void At_WheelIOTest(int argc, char **argv)
{
    echo_at_cmd(argc, argv);

    nvic_irq_disable(EXTI1_IRQn);
    gpio_init(WHEEL_PIN_PORT, GPIO_MODE_IPD, GPIO_OSPEED_50MHZ, WHEEL_PIN_GPIO);

    uint8_t Value = 0;
    Value = gpio_input_bit_get(WHEEL_PIN_PORT, WHEEL_PIN_GPIO);//BATTERY LOCK SWITCH
    //if (NULL != strstr(argv[0], "1"))
    //{
    //    // HIGH
    //    WHEEL_IO(1);
    //    LogTo485("\r\n+WHEEL HIGH\r\n");
    //}
    //else if (NULL != strstr(argv[0], "0"))
    //{
    //    // LOW
    //    WHEEL_IO(0);
    //    LogTo485("\r\n+WHEEL LOW\r\n");
    //}
    LogToBleAnd485("Ret=%d\r\n", Value);
    nvic_irq_enable(EXTI1_IRQn, 0, 0);
}

void At_WHEEL(int argc, char **argv)
{
    if(bWheelRun)
        return;

    bWheelRun = true;
    //检测持续脉冲
    if(Swtmr1_Handle == NULL)
        Swtmr1_Handle = xTimerCreate((const char *)"AutoReloadTimer",
                                 (TickType_t)5000,    /*定时器周期 1000(tick) */
                                 (UBaseType_t)pdTRUE, /* 周期模式 */
                                 (void *)E_HW_TEST_ID,           /*为每个计时器分配一个索引的唯一 ID */
                                 (TimerCallbackFunction_t)Swtmr1_Callback);
    if (Swtmr1_Handle != NULL)
    {
        xTimerStart(Swtmr1_Handle, 0); //开启周期定时器
        nvic_irq_enable(EXTI1_IRQn, 0, 0);
    }
    else
    {
        log_error_t("swtmr create failed\r\n");
    }
}

void At_SENSOR(int argc, char **argv)
{
    static char buff4[64];
    float accelDataX=0.0f, accelDataY=0.0f, accelDataZ=0.0f;

    echo_at_cmd(argc, argv);

    hal_lsm6d_accel_data(&accelDataX, &accelDataY, &accelDataZ);

    double delta1 = atan((accelDataX / sqrt(accelDataY*accelDataY + accelDataZ * accelDataZ))) * 57.2974;
    double delta2 = atan((accelDataY / sqrt(accelDataX*accelDataX + accelDataZ * accelDataZ))) * 57.2974;
    double delta3 = atan((accelDataY / sqrt(accelDataZ*accelDataZ + accelDataX * accelDataX))) * 57.2974;
    double delta4 = atan((accelDataZ / sqrt(accelDataY*accelDataY + accelDataX * accelDataX))) * 57.2974;
    double delta5 = atan((accelDataX / sqrt(accelDataZ*accelDataZ + accelDataY * accelDataY))) * 57.2974;
    double delta6 = atan((accelDataZ / sqrt(accelDataX*accelDataX + accelDataY * accelDataY))) * 57.2974;

    memset(buff4, 0, sizeof(buff4));
    sprintf(buff4, "+SENSOR = X: %.1f, Y: %.1f, Z: %.1f\r\n", delta1, delta2, delta4);

    LogTo485(buff4);
}

void At_LTE(int argc, char **argv)
{
    echo_at_cmd(argc, argv);
    if (NULL != strstr(argv[0], "1"))
    {
        LTE_EN(1);
        LogTo485("LTE_EN HIGH\r\n");
    }
    else if (NULL != strstr(argv[0], "0"))
    {
        LTE_EN(0);
        LogTo485("LTE_EN LOW\r\n");
    }
    else
    {
        LogTo485("CMD MISS!\r\n");
    }
}

void At_LOCK(int argc, char **argv)
{
    echo_at_cmd(argc, argv);
    if (NULL != strstr(argv[0], "1"))
    {
        hal_motor_forward();
        vTaskDelay(pdMS_TO_TICKS(1000));
        hal_motor_stop();
        LogTo485("motor_forward\r\n");
    }
    else if (NULL != strstr(argv[0], "0"))
    {
        hal_motor_reverse();
        vTaskDelay(pdMS_TO_TICKS(1000));
        hal_motor_stop();
        LogTo485("motor_reverse\r\n");
    }
    else
    {
        LogTo485("CMD MISS!\r\n");
    }
}

void At_ACC(int argc, char **argv)
{
    int stat = 0;
    echo_at_cmd(argc, argv);

    if (NULL != strstr(argv[0], "1"))
    {
        ACC_EN(1);

        for(int i=0; i<10; i++)
        {
            stat = GetACCState();

            log_info_t("[At_ACC]stat = %d\r\n", stat);
        }

        if(stat == 1)
        {
            LogTo485("ACC_EN HIGH:OK\r\n");
        }
        else
        {
            LogTo485("ACC_EN HIGH:FAILED\r\n");
        }
    }
    else if (NULL != strstr(argv[0], "0"))
    {
        ACC_EN(0);

        vTaskDelay(1000);

        for(int i=0; i<10; i++)
        {
            stat = GetACCState();

            log_info_t("[At_ACC]stat = %d\r\n", stat);
        }

        if(stat == 0)
        {
            LogTo485("ACC_EN LOW:OK\r\n");
        }
        else
        {
            LogTo485("ACC_EN LOW:FAILED\r\n");
        }
    }
    else
    {
        LogTo485("CMD MISS!\r\n");
    }
}

void At_BAT(int argc, char **argv)
{
    echo_at_cmd(argc, argv);
    if (NULL != strstr(argv[0], "1"))
    {
        BAT_EN(1);
        LogTo485("BAT_EN HIGH\r\n");
    }
    else if (NULL != strstr(argv[0], "0"))
    {
        BAT_EN(0);
        LogTo485("BAT_EN LOW\r\n");
    }
    else
    {
        LogTo485("CMD MISS!\r\n");
    }
}

void At_ADC(int argc, char **argv)
{
    static s_adc_value adc;
    echo_at_cmd(argc, argv);
    get_voltage(&adc);

    LogTo485("small bat[%f] big bat[%f] NTC[%f]\r\n", adc.small_Bat, adc.big_Bat, adc.ntc);
}

void At_REBOOT(int argc, char **argv)
{
    echo_at_cmd(argc, argv);
    RebootSystem(0x10); //not abnormal fault
}

void At_DBGLEVEL(int argc, char **argv)
{
    echo_at_cmd(argc, argv);
    int DbgLevel = 0;
    char* pCurPos = NULL;
    if ((pCurPos = strstr(argv[0], "="))!=NULL)
    {
        pCurPos++;
        DbgLevel = *pCurPos - '0';
        if (DbgLevel > 0 && DbgLevel < 4)
        {
            LogTo485("Set Debug level\r\n");
        }
        else
        {
            LogTo485("wrong Debug level format\r\n");
        }
    }
}

void At_SWA2(int argc, char **argv)
{
  //  echo_at_cmd(argc, argv);

  //  if (NULL != strstr(argv[0], "1"))
  //  {
  //      gpio_bit_set(SWA2_PIN_PORT,SWA2_PIN_GPIO);
        //LogTo485("SWA2  HIGH\r\n");
  //  }
  //  else if (NULL != strstr(argv[0], "0"))
  //  {
  //      gpio_bit_reset(SWA2_PIN_PORT,SWA2_PIN_GPIO);
        //LogTo485("SWA2 LOW\r\n");
  //  }

}

void At_LED(int argc, char **argv)
{
    echo_at_cmd(argc, argv);

    if (NULL != strstr(argv[0], "1"))
    {
        //LED1(0);
        LED2(0);
        LogTo485("\r\n+LED: HIGH\r\n");
    }
    else if (NULL != strstr(argv[0], "0"))
    {
        //LED1(1);
        LED2(1);
        LogTo485("\r\n+LED: LOW\r\n");
    }

    return;
}

// 3S stop
static void SwtmrMT_Callback(void *parameter)
{
    hal_motor_stop();
    hal_motor1_stop();

    LogTo485("motor0.1 stop\r\n");
}

void At_MTF(int argc, char **argv)
{
    echo_at_cmd(argc, argv);

    hal_motor_forward();
    hal_motor1_forward();
    LogTo485("motor0.1 forward\r\n");
    SwtmrMT_Handle = xTimerCreate((const char *)"SingleTimer",
                                  (TickType_t)1000,     /*定时器周期 1000(tick) */
                                  (UBaseType_t)pdFALSE, /* 单次模式 */
                                  (void *)E_HW_MT1_ID,            /*为每个计时器分配一个索引的唯一 ID */
                                  (TimerCallbackFunction_t)SwtmrMT_Callback);
    if (SwtmrMT_Handle != NULL)
    {
        xTimerStart(SwtmrMT_Handle, 0);
    }
    else
    {
        log_error_t("swtmr MT create failed\r\n");
    }
}

void At_MTR(int argc, char **argv)
{
    echo_at_cmd(argc, argv);

    hal_motor_reverse();
    hal_motor1_reverse();

    LogTo485("motor0.1 reverse\r\n");

    SwtmrMT2_Handle = xTimerCreate((const char *)"SingleTimer",
                                   (TickType_t)1000,
                                   (UBaseType_t)pdFALSE,
                                   (void *)E_HW_MT2_ID,
                                   (TimerCallbackFunction_t)SwtmrMT_Callback);
    if (SwtmrMT2_Handle != NULL)
    {
        xTimerStart(SwtmrMT2_Handle, 0);
    }
    else
    {
        log_error_t("swtmr MT2 create failed\r\n");
    }
}


void At_TTS(int argc, char **argv)
{
    static char RecvATString[50] = { 0 };
    static char Cmd[80] = { 0 };
    int RecvLen = sizeof(RecvATString);
    char *pRecvBuf = NULL;

    log_debug_t("[At_TTS]>\r\n");
    echo_at_cmd(argc, argv);

    //ENABLE PA
    hal_tts_pa_en(ON);

    sprintf(Cmd, "AT+GTTS=1,\"abcdefg\",1\r\n");

    pRecvBuf = SendRecvATCmd(Cmd, GTTS, AT_SET, RecvATString, &RecvLen, 9, AT_RECV_TIMEOUT);

    if (pRecvBuf != NULL && RecvLen != -1)
    {
        if (ParseOKPackage(RecvATString, RecvLen) == AT_SUCCESS)
        {
            //DISABLE PA
            hal_tts_pa_en(OFF);
            LogTo485("\r\n+TTS:\r\n");
            return;
        }
        else
        {
            log_info("[At_TTS]GTTS ParseOKPackage failed\r\n");
        }
    }
    else
    {
        //timeout
        log_info("[At_TTS]GTTS Timeout\r\n");
    }

    //DISABLE PA
    hal_tts_pa_en(OFF);
}


void At_CPIN(int argc, char **argv)
{
    log_debug_t("[At_CPIN]>%d\n", argc);
    char *pRecvBuf = NULL;
    char RecvATString[50] = { 0 };
    int RecvLen = sizeof(RecvATString);

    echo_at_cmd(argc, argv);
    memset(RecvATString, 0, sizeof(RecvATString));

    pRecvBuf = SendRecvATCmd("AT+CPIN?\r\n", CPIN, AT_QUERY, RecvATString, &RecvLen, 22, AT_RECV_TIMEOUT);
    if (pRecvBuf != NULL && RecvLen != -1)
    {
        if (ParseCPINPackage(RecvATString, RecvLen) == AT_SUCCESS)
        {
            log_debug_t("[At_CPIN]ParseCPINPackage:ok\n");
            LogTo485("+CPIN: READY\r\n");
        }
        else
        {
            log_warn("ParseCPINPackage failed!\n");
            LogTo485("+CPIN: EMPTY\r\n");
            return;
        }
    }
    else
    {
        LogTo485("+ERROR\r\n");
        return;
    }
}


void At_CSQ(int argc, char **argv)
{
    log_debug_t("[At_CSQ]>%d\n", argc);
    char * pRecvBuf = NULL;
    static char RecvATString[50] = { 0 };
    int RecvLen = sizeof(RecvATString);

    echo_at_cmd(argc, argv);
    memset(RecvATString, 0, sizeof(RecvATString));

    echo_at_cmd(argc, argv);

    if (NULL != strstr(argv[0], "?"))
    {
        pRecvBuf = SendRecvATCmd("AT+CSQ?\r\n", CSQ, AT_QUERY, RecvATString, &RecvLen, 22, AT_RECV_TIMEOUT);
        if (pRecvBuf != NULL && RecvLen != -1)
        {
            if (ParseCSQPackage(RecvATString, RecvLen) == AT_SUCCESS)
            {
                log_debug_t("[At_CSQ]ParseCSQPackage:ok\n");

                LogTo485("+CSQ: %d\r\n", gLteCurrentState.Csq);
            }
            else
            {
                log_warn("[At_CSQ]ParseCSQPackage failed!\n");
                LogTo485("+ERROR\r\n");
                return;
            }
        }
        else
        {
            LogTo485("+ERROR\r\n");
            return;
        }
    }
    else
    {
        LogTo485("CMD MISS!\r\n");
    }
}


void At_MAC(int argc, char **argv)
{
    log_debug_t("[At_MAC]>%d\n", argc);
    char *p = NULL;

    echo_at_cmd(argc, argv);

    log_debug_t("[At_MAC]%s\r\n", argv[0]);

    if(bGetMac)
    {
        if (0 != (p = strstr(argv[0], "\r\nOK\r\n")))
        {
            *p = 0x0;//mark as end of string
            memset(gLteCurrentState.MAC, 0, sizeof(gLteCurrentState.MAC));
            strncpy(gLteCurrentState.MAC, argv[0], sizeof(gLteCurrentState.MAC));

            log_debug_t("\r\n[At_MAC]MAC=%s\r\n", gLteCurrentState.MAC);
            vTaskDelay(200);

            bGetMac = false;
            return;
        }
        else
        {
            log_warn("[At_MAC]AT+MAC failed!\r\n");
            LogToBleAnd485(":FAILED\r\n");
            return;
        }
    }
    else
    {
        LogToBleAnd485("+MAC=%s\r\n", gLteCurrentState.MAC);
    }
}
void At_BLEName(int argc, char **argv)
{

    log_debug_t("[At_BLEName]%s\r\n", argv[0]);

    if (0 != strstr(argv[0], "\r\nOK\r\n"))
    {
        bSetName = false;
    }

}

void At_AdvData(int argc, char **argv)
{
    log_debug_t("[At_AdvData]%s\r\n", argv[0]);

    if (0 != strstr(argv[0], "\r\nOK\r\n"))
    {
        bSetManufactory = false;
    }
}

void At_TSMode(int argc, char **argv)
{
    log_debug_t("[At_TSMode]%s\r\n", argv[0]);

    if (0 != strstr(argv[0], "\r\nOK\r\n"))
    {
        if (argv[0][0] == '1')
        {
            bSetTR = false;
        }
    }

}

void At_IDBAND(int argc, char **argv)
{
    log_debug_t("[At_IDBAND]>%d\n", argc);
    char buff1[32+1] = {0}, buff2[32+1] = {0};

    echo_at_cmd(argc, argv);

    strncpy(buff1, gLteCurrentState.IMEI, sizeof(buff1));
    strncpy(buff2, gLteCurrentState.CCID, sizeof(buff2));

    LogTo485("+IDBAND=%s,%s\r\n", buff1, buff2);
}


void At_TEMP(int argc, char **argv)
{
    log_debug_t("[At_TEMP]>\n");
//    s_adc_value adc;
//
//    echo_at_cmd(argc, argv);
//    get_voltage(&adc);

    int Temp = GetBackupBatTemp();

    LogTo485("+TEMP=%d\r\n", Temp);
}


void At_BATLVL(int argc, char **argv)
{
    log_debug_t("[At_BATLVL]>%d\n", argc);
    s_adc_value adc;

    echo_at_cmd(argc, argv);
    get_voltage(&adc);

    LogToBleAnd485("+BATLEVEL=%0.1f\r\n", adc.big_Bat);
}


void At_BKPBATLVL(int argc, char **argv)
{
    log_debug_t("[At_BKPBATLVL]>%d\n", argc);
    s_adc_value adc;

    echo_at_cmd(argc, argv);
    get_voltage(&adc);

    LogToBleAnd485("+BACKUPBATLEVEL=%0.1f\r\n", adc.small_Bat);
}


void At_VER(int argc, char **argv)
{
    log_debug_t("[At_VER]>%d\n", argc);

    echo_at_cmd(argc, argv);

    LogToBleAnd485("+VER=%d.%d\r\n", MAJOR_VERSION, MINOR_VERSION);
}


void At_GPSInfo(int argc, char **argv)
{
    log_debug_t ("[At_GPSInfo]>\r\n");

    char buff[128] = {0};
    char* pRecvBuf = NULL;
    int RecvLen = 0;

    if (rgu_state != NORMAL)
    {
        log_debug_t ("[At_GPSInfo]rgu_state=ota return.\r\n");
        return;
    }

    RecvLen = sizeof(RecvGPSInfoBuf);
    memset(RecvGPSInfoBuf, 0, sizeof(RecvGPSInfoBuf));
    memset(buff, 0, sizeof(buff));

    pRecvBuf = SendRecvATCmd("AT+GTGPS?\r\n", GTGPS, AT_QUERY, RecvGPSInfoBuf, &RecvLen, 200, 3000);
    if (pRecvBuf != NULL && RecvLen != -1)
    {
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
        if (ParseGPSInfoPackage(RecvGPSInfoBuf, RecvLen, &gGPSInfo) == AT_SUCCESS)
        {
            sprintf(buff, "+GTGPS=%c,%f,%c,%f", gGPSInfo.latitude, gGPSInfo.latitude_value, gGPSInfo.longtitude, gGPSInfo.longtitude_value);
            LogTo485("%s\r\n", buff);
            return;
        }
    }

    log_debug_t ("[At_GPSInfo]GPS failed!\r\n");
    LogTo485("+GTGPS: FAILED!\r\n");
}
void At_SetMQTT(int argc, char **argv)
{
    log_debug_t("[At_SetMQTT]>\r\n");

    if (rgu_state != NORMAL)
    {
        log_debug_t("[At_SetMQTT]rgu_state=ota return.\r\n");
        return;
    }

    bool bUrl = false, bUserName=false, bPwd=false,bPort=false;
    float Port = 1883;
    if (argc >= 1)
    {
        if (strlen(argv[0]) > 0 && strlen(argv[0]) < sizeof(gMQTTInfo.Url) - 1)
        {
            strcpy(gMQTTInfo.Url, argv[0]);
            bUrl = true;
            log_debug_t("[At_SetMQTT] set url success!\r\n");
            LogToBleAnd485("At_SetMQTT: set url success!\r\n");
        }
        else
        {
            bUrl = false;
            log_debug_t("[At_SetMQTT] failed on url!\r\n");
            LogToBleAnd485("At_SetMQTT: failed on url!\r\n");
        }
    }

    if (argc >= 2)
    {
        if (strlen(argv[1]) > 0 && strlen(argv[1]) < sizeof(gMQTTInfo.UserName) - 1)
        {
            strcpy(gMQTTInfo.UserName, argv[1]);
            bUserName = true;
            log_debug_t("[At_SetMQTT] set UserName success!\r\n");
            LogToBleAnd485("At_SetMQTT: set UserName success!\r\n");
        }
        else
        {
            bUserName = false;
            log_debug_t("[At_SetMQTT] failed on UserName!\r\n");
            LogToBleAnd485("At_SetMQTT: failed on UserName!\r\n");
        }
    }

    if (argc >= 3)
    {
        if (strlen(argv[2]) > 0 && strlen(argv[2]) < sizeof(gMQTTInfo.Pwd) - 1)
        {
            strcpy(gMQTTInfo.Pwd, argv[2]);
            bPwd = true;
            log_debug_t("[At_SetMQTT] set Pwd success!\r\n");
            LogToBleAnd485("At_SetMQTT: set Pwd success!\r\n");
        }
        else
        {
            bPwd = false;
            log_debug_t("[At_SetMQTT] failed on Pwd!\r\n");
            LogToBleAnd485("At_SetMQTT: failed on Pwd!\r\n");
        }
    }
    if (argc >= 4)
    {
        if (atof_s(argv[3], strlen(argv[3]), &Port) >= 0 && Port > 10 && Port < 65535)
        {
            gMQTTInfo.Port = (int)Port;
            bPort = true;
            log_debug_t("[At_SetMQTT] set Port success!\r\n");
            LogToBleAnd485("At_SetMQTT: set Port success!\r\n");
        }
        else
        {
            bPwd = false;
            log_debug_t("[At_SetMQTT] failed on Port %f!\r\n", Port);
            LogToBleAnd485("At_SetMQTT: failed on Port %f!\r\n",Port);
        }
    }
    if(bUrl || bUserName || bPwd || bPort)
        SaveIOTConfig(&gIOTInfo); 
   
   
}

void At_CalibBat(int argc, char **argv)
{
    log_debug_t("[At_CalibMainBat]>\r\n");

    if (rgu_state != NORMAL)
    {
        log_debug_t("[At_CalibBat]rgu_state=ota return.\r\n");
        return;
    }
    float StandardValue=0;
    if (argc == 2)
    {
        if (atof_s(argv[1], strlen(argv[1]), &StandardValue) >= 0 && StandardValue >0 && StandardValue < 48)
        {
            s_adc_value AdcValue;
            get_voltage(&AdcValue);
            if (argv[0][0]=='0')
            {//calib backup battery
                gIOTInfo.BakBatCalib = StandardValue - AdcValue.small_Bat;
                log_debug_t("[At_CalibBat] success, backup battery, the voltage difference is %f-%f= %f !\r\n", StandardValue, AdcValue.small_Bat, gIOTInfo.BakBatCalib);
                LogToBleAnd485("[At_CalibBat] success, backup battery, the voltage difference is %f-%f= %f !\r\n", StandardValue, AdcValue.small_Bat, gIOTInfo.BakBatCalib);
            }
            else if (argv[0][0] == '1')
            {//calib main battery
                gIOTInfo.MainBatCalib = StandardValue - AdcValue.big_Bat;
                log_debug_t("[At_CalibBat] success, main battery, the voltage difference is %f-%f= %f  !\r\n", StandardValue, AdcValue.big_Bat, gIOTInfo.MainBatCalib);
                LogToBleAnd485("[At_CalibBat] success, main battery, the voltage difference is %f-%f= %f  !\r\n", StandardValue, AdcValue.big_Bat, gIOTInfo.MainBatCalib);
            }
        }
        else
        {
            log_debug_t("[At_CalibBat] failed, wrong input voltage!\r\n");
            LogToBleAnd485("At_CalibBat: failed, wrong input voltage!\r\n");
            return;
        }
    }
    else
    {
        log_debug_t("[At_CalibBat] failed, wrong arg number!\r\n");
        LogToBleAnd485("At_CalibBat: failed, wrong arg number!\r\n");
        return;
    }
    
    SaveIOTConfig(&gIOTInfo);


}

void At_StartTest(int argc, char **argv)
{
    log_debug_t("[At_StartTest]>\r\n");
    if (argc >= 1)
    {
        if (argv[0][0] == '1')
            gbInTest = true;
        else if (argv[0][0] == '0')
            gbInTest = false;
    }
    

}

void At_HBConfig(int argc, char **argv)
{
    log_debug_t("[At_HBConfig]>\r\n");
    float Interval = 0;
    if (argc >= 2)
    {
        if (atof_s(argv[1], strlen(argv[1]), &Interval) >= 0 && Interval >= 5 && Interval <= 600)
        {
            if (argv[0][0] == '0')
            {//Lock State
                gIOTInfo.LockHeatBeatInterval = (int)Interval;
                log_debug_t("[At_HBConfig] success, new lock hb interval=%d\r\n", gIOTInfo.LockHeatBeatInterval);
                LogToBleAnd485("[At_HBConfig] success, new lock hb interval=%d\r\n", gIOTInfo.LockHeatBeatInterval);
            }
            else if (argv[0][0] == '1')
            {//UnLock State
                gIOTInfo.UnLockHeatBeatInterval = (int)Interval;
                log_debug_t("[At_HBConfig] success, new unlock hb interval=%d\r\n", gIOTInfo.UnLockHeatBeatInterval);
                LogToBleAnd485("[At_HBConfig] success\r\n");
            }
        }
        else
        {
            log_debug_t("[At_HBConfig] wrong interval %f\r\n",Interval);
            LogToBleAnd485("[At_HBConfig]  wrong interval %f\r\n", Interval);
            return;
        }
    }
    else
    {
        log_debug_t("[At_HBConfig] lack of parameter \r\n");
        LogToBleAnd485("[At_HBConfig] lack of parameter \r\n");
        return;
    }

    SaveIOTConfig(&gIOTInfo);
}

void At_GPSConfig(int argc, char **argv)
{
    log_debug_t("[At_GPSConfig]>\r\n");
    float Interval = 0;
    if (argc == 2)
    {
        if (atof_s(argv[1], strlen(argv[1]), &Interval) >= 0 && Interval >= 5 && Interval <= 3600)
        {
            if (argv[0][0] == '0')
            {//Lock State
                gIOTInfo.LockQueryInterval = (int)Interval;
                log_debug_t("[At_GPSConfig] success\r\n");
                LogToBleAnd485("[At_GPSConfig] success\r\n");
            }
            else if (argv[0][0] == '1')
            {//UnLock State
                gIOTInfo.UnlockQueryInterval = (int)Interval;
                log_debug_t("[At_GPSConfig] success\r\n");
                LogToBleAnd485("[At_GPSConfig] success\r\n");
            }
        }
        else
        {
            log_debug_t("[At_GPSConfig] wrong interval \r\n");
            LogToBleAnd485("[At_GPSConfig]  wrong interval\r\n");
            return;
        }
    }
    else
    {
        log_debug_t("[At_GPSConfig] lack of parameter \r\n");
        LogToBleAnd485("[At_GPSConfig] lack of parameter \r\n");
        return;
    }

    SaveIOTConfig(&gIOTInfo);
}

void At_Token(int argc, char **argv)
{
    char Buf[10] = { 0 };
    if(gToken==0)
        sprintf(Buf,"%s", "Failed");
    else
        sprintf(Buf, "%2x", gToken);
    log_debug_t("[At_Token] return token=%s\r\n", Buf);
    hal_ble_uart_send(Buf, strlen(Buf));
}
// end
