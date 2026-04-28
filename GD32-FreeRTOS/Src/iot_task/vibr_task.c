/**
 * @file vibr_task.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-05
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include "co_debug.h"

#include "gd32f30x.h"
#include "vibr_task.h"
#include "utility.h"

#include "bsp_dr_io_control.h"
#include "hal_dr_adc.h"
#include "hal_dr_iic.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "cJSON.h"
#include "bsp_dr_rs485_uart.h"
#include "mir3da_standard.h"

#include "hal_dr_io_control.h"
#include "..\iot_driver\interface_driver.h"
#include "fifo.h"
#include "app_sm.h"
#include "..\iot_app\app_common.h"

#define TILTANGLEA         (35)
#define TILTANGLEB         (-35)
#define VIBRATIONA         (0.434f)
#define VIBRATIONB         (-0.434f)



TaskHandle_t VibrTaskHandle;

extern IOT_Info gIOTInfo;
extern uint8_t  g_sensor_init;
extern RGU_STATE    rgu_state;


double oriX = 0.0;
double oriY = 0.0;
double oriZ = 0.0;

queue QueX1 = {0};
queue QueY1 = {0};
queue QueZ1 = {0};

/**
 * @brief
 *
 * @param argument
 */

void AccelAvg(float *accelXData, float *accelYData, float *accelZData)
{
    int i;
    float sum1=0.0f, sum2=0.0f, sum3=0.0f;
//    char buff1[32],buff2[32],buff3[32];

//    memset(buff1, 0, sizeof(buff1));
//    memset(buff2, 0, sizeof(buff2));
//    memset(buff3, 0, sizeof(buff3));
//    sprintf(buff1, "%f", *accelXData);
//    sprintf(buff2, "%f", *accelYData);
//    sprintf(buff3, "%f", *accelZData);
//    log_debug_t("[AccelAvg]> X=%s, Y=%s, Z=%s;\r\n", buff1, buff2, buff3);

    for(i=0; i < LEN_QEU; i++)
    {
        sum1 += QueX1.data[i];
        sum2 += QueY1.data[i];
        sum3 += QueZ1.data[i];

//        memset(buff1, 0, sizeof(buff1));
//        memset(buff2, 0, sizeof(buff2));
//        memset(buff3, 0, sizeof(buff3));
//        sprintf(buff1, "%f", QueX1.data[i]);
//        sprintf(buff2, "%f", QueY1.data[i]);
//        sprintf(buff3, "%f", QueZ1.data[i]);
//        log_debug_t("[[Q]]<x=%s y=%s z=%s>\r\n", buff1, buff2, buff3);
    }

//    memset(buff1, 0, sizeof(buff1));
//    memset(buff2, 0, sizeof(buff2));
//    memset(buff3, 0, sizeof(buff3));
//    sprintf(buff1, "%f", sum1);
//    sprintf(buff2, "%f", sum2);
//    sprintf(buff3, "%f", sum3);
//    log_debug_t("[[Q]]SUM:x=%s y=%s z=%s>\r\n", buff1, buff2, buff3);

    *accelXData = sum1 / LEN_QEU;
    *accelYData = sum2 / LEN_QEU;
    *accelZData = sum3 / LEN_QEU;

//    memset(buff1, 0, sizeof(buff1));
//    memset(buff2, 0, sizeof(buff2));
//    memset(buff3, 0, sizeof(buff3));
//    sprintf(buff1, "%f", *accelXData);
//    sprintf(buff2, "%f", *accelYData);
//    sprintf(buff3, "%f", *accelZData);
//    log_debug_t("[AccelAvg]Q>x=%s y=%s y=%s\r\n", buff1, buff2, buff3);

    return;
}


#define WLEVEL
//#define HSTAND
//#define VSTAND

//double oriX = -30.0, oriY = 28.7, oriZ = -46.1;
int FallDetect(float accelXData, float accelYData, float accelZData)
{
//    char buff1[32],buff2[32],buff3[32];

    double delta1 = atan((accelXData / sqrt(accelYData*accelYData + accelZData * accelZData))) * 57.2974;
    double delta2 = atan((accelYData / sqrt(accelXData*accelXData + accelZData * accelZData))) * 57.2974;
    double delta3 = atan((accelYData / sqrt(accelZData*accelZData + accelXData * accelXData))) * 57.2974;
    double delta4 = atan((accelZData / sqrt(accelYData*accelYData + accelXData * accelXData))) * 57.2974;
    double delta5 = atan((accelXData / sqrt(accelZData*accelZData + accelYData * accelYData))) * 57.2974;
    double delta6 = atan((accelZData / sqrt(accelXData*accelXData + accelYData * accelYData))) * 57.2974;

#ifdef WLEVEL
//    memset(buff1, 0, sizeof(buff1));
//    memset(buff2, 0, sizeof(buff2));
//    memset(buff3, 0, sizeof(buff3));
//    sprintf(buff1, "%.1f", delta1);
//    sprintf(buff2, "%.1f", delta2);
//    sprintf(buff3, "%.1f", delta4);
//
//    log_debug_t("[FallDetect]deta1=%s deta2=%s delta3=%s\r\n", buff1, buff2, buff3);
//
//    memset(buff1, 0, sizeof(buff1));
//    memset(buff2, 0, sizeof(buff2));
//    memset(buff3, 0, sizeof(buff3));
//    sprintf(buff1, "%.1f", delta1-oriX);
//    sprintf(buff2, "%.1f", delta2-oriY);
//    sprintf(buff3, "%.1f", delta4-oriZ);
//
//    log_debug_t("[FallDetect]deta1=%s deta2=%s delta3=%s\r\n", buff1, buff2, buff3);

    //if(delta1 > TILTANGLEA || delta1 < TILTANGLEB || delta2 > TILTANGLEA || delta2 < TILTANGLEB)
    if((delta1 - oriX) > TILTANGLEA || (delta1 - oriX) < TILTANGLEB
     ||(delta2 - oriY) > TILTANGLEA || (delta2 - oriY) < TILTANGLEB
     ||(delta4 - oriZ) > TILTANGLEA || (delta4 - oriZ) < TILTANGLEB)
    {
        return 1;
    }
    else
    {
        return 0;
    }
#endif

#ifdef HSTAND
    memset(buff1, 0, sizeof(buff1));
    memset(buff2, 0, sizeof(buff2));
    sprintf(buff1, "%.1f", delta3);
    sprintf(buff2, "%.1f", delta4);

    log_debug_t("[FallDetect]deta3=%s deta4=%s\r\n", buff1, buff2);

    if(delta3 > TILTANGLEA || delta3 < TILTANGLEB || delta4 > TILTANGLEA || delta4 < TILTANGLEB)
    {
        return 1;
    }
    else
    {
        return 0;
    }
#endif

#ifdef VSTAND
    memset(buff1, 0, sizeof(buff1));
    memset(buff2, 0, sizeof(buff2));
    sprintf(buff1, "%.1f", delta5);
    sprintf(buff2, "%.1f", delta6);

    log_debug_t("[FallDetect]deta5=%s deta6=%s\r\n", buff1, buff2);

    if(delta5 > TILTANGLEA || delta5 < TILTANGLEB || delta6 > TILTANGLEA || delta6 < TILTANGLEB)
    {
        return 1;
    }
    else
    {
        return 0;
    }
#endif
}


void Adjust(float accelXData, float accelYData, float accelZData)
{
    double delta1 = atan((accelXData / sqrt(accelYData*accelYData + accelZData * accelZData))) * 57.2974;
    double delta2 = atan((accelYData / sqrt(accelXData*accelXData + accelZData * accelZData))) * 57.2974;
    double delta3 = atan((accelYData / sqrt(accelZData*accelZData + accelXData * accelXData))) * 57.2974;
    double delta4 = atan((accelZData / sqrt(accelYData*accelYData + accelXData * accelXData))) * 57.2974;
    double delta5 = atan((accelXData / sqrt(accelZData*accelZData + accelYData * accelYData))) * 57.2974;
    double delta6 = atan((accelZData / sqrt(accelXData*accelXData + accelYData * accelYData))) * 57.2974;

    oriX = delta1;
    oriY = delta2;
    oriZ = delta4;

    char buff1[32],buff2[32],buff3[32];
    memset(buff1, 0, sizeof(buff1));
    memset(buff2, 0, sizeof(buff2));
    memset(buff3, 0, sizeof(buff3));
    sprintf(buff1, "%.1f", oriX);
    sprintf(buff2, "%.1f", oriY);
    sprintf(buff3, "%.1f", oriZ);

    log_debug_t("[Adjust]ori x=%s y=%s z=%s\r\n", buff1, buff2, buff3);
}


void Vibr_Task(void *argument)
{
    //log_debug_t("[Vibr_Task]\r\n");
    int rc = 0;
    bool bShake = false, bShkPlay = false, bPlay = false, bFall = false;
    uint32_t count = 0, tmShake = 0, tmFall = 0;
    float accelDataX=0.0f, accelDataY=0.0f, accelDataZ=0.0f;
    float accelDataX0=0.0f, accelDataY0=0.0f, accelDataZ0=0.0f;
    float accelDataX1=0.0f, accelDataY1=0.0f, accelDataZ1=0.0f;

    InitQueue(&QueX1);
    InitQueue(&QueY1);
    InitQueue(&QueZ1);

    SensorInit();
    vTaskDelay(100);

    while (true)
    {
        //log_debug_t("Vibr_Task>>>\r\n");
        gTaskAliveMonitor.VibrTaskCount++;  
        if(rgu_state == OTA_PROCESS)
        {
            vTaskDelay(1000);
            continue;
        }


        s_adc_value AdcValue;
        get_voltage(&AdcValue);
#if 0
        rc = hal_lsm6d_actual_data();
        if(rc)
        {
            log_debug_t("Vibr_Task-----------------------------------------FALLOVER>>>\r\n");
        }
#else
        hal_lsm6d_accel_data(&accelDataX, &accelDataY, &accelDataZ);

        EnQueue(&QueX1, accelDataX);
        EnQueue(&QueY1, accelDataY);
        EnQueue(&QueZ1, accelDataZ);

        accelDataX1 = accelDataX;
        accelDataY1 = accelDataY;
        accelDataZ1 = accelDataZ;

        if(count < 10)
        {
            accelDataX0 = accelDataX;
            accelDataY0 = accelDataY;
            accelDataZ0 = accelDataZ;

            count++;
            vTaskDelay(20);
            continue;
        }

        AccelAvg(&accelDataX, &accelDataY, &accelDataZ);

        if(count < 15)
        {
            Adjust(accelDataX, accelDataY, accelDataZ);

            count++;
            vTaskDelay(20);
            continue;
        }

        //if((count % 5 ) == 0)
        float a = accelDataX1 - accelDataX0;
        float b = accelDataY1 - accelDataY0;
        float c = accelDataZ1 - accelDataZ0;


        if((a > VIBRATIONA || a < VIBRATIONB || b > VIBRATIONA || b < VIBRATIONB || c > VIBRATIONA || c < VIBRATIONB) && !bShake)
        {
            char buff1[32],buff2[32],buff3[32];
            memset(buff1, 0, sizeof(buff1));
            memset(buff2, 0, sizeof(buff2));
            memset(buff3, 0, sizeof(buff3));
            sprintf(buff1, "%f", a);
            sprintf(buff2, "%f", b);
            sprintf(buff3, "%f", c);
            log_debug_t("[Vibr_Task]a=%s b=%s c=%s\r\n", buff1, buff2, buff3);

            if(gIOTInfo.IotState == DEVICE_STATE_LOCK)
            {
                bShake  = true;
                tmShake = count;
            }
        }
#if 1
        rc = FallDetect(accelDataX, accelDataY, accelDataZ);
        if(rc && !bFall)
        {
            bFall  = true;
            tmFall = count;
        }

        if(bFall)
        {
            bShake = false;

            if(bPlay == false)
            {
                log_debug_t("Vibr_Task------------------------------------------>FALLOVER...>>>\r\n");
                //--PlayVoiceTTS("车倒啦，快把我扶起来", 1);
                bPlay = true;
            }

            if((count - tmFall) > 250)
            {
                bFall = false;
                bPlay = false;
            }
        }
#endif

        if(bShake)
        {
            if(bShkPlay == false)
            {
                log_debug_t("Vibr_Task----------------------------------------->  ALARM!>>>\r\n");
                //PlayVoiceTTS("请注意不要碰到我", 1);
                bShkPlay = true;
            }

            if((count - tmShake) > 50) //250)
            {
                bShake = false;
                bShkPlay = false;
            }
        }
#endif

         accelDataX0 = accelDataX1;
         accelDataY0 = accelDataY1;
         accelDataZ0 = accelDataZ1;

         count++;
         vTaskDelay(20);
    }
}

