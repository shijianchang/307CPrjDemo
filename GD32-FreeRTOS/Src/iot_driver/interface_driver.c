

#include "interface_driver.h"
#include "bsp_dr_io_control.h"
#include "hal_dr_adc.h"
#include "hal_dr_rtc.h"
#include "lsm6dsrx_reg.h"
#include "bsp_dr_lsm6d.h"
#include "..\utils\utility.h"
#include "..\iot_app\app_common.h"
#include "..\iot_app\app_sm.h"
#include "..\iot_driver\bsp_dr_rs485_uart.h"
#include "..\iot_driver\hal_dr_iic.h"
#include "..\iot_task\bg_task.h"
#include "co_debug.h"

#include "bsp_dr_lsm6d.h"

/**
 * @brief Macros
 *
 */

extern void lowpower_leave(void);


uint8_t g_wheel_status = E_WHEEL_IDLE;
uint32_t last_Tick_idle=0;
volatile uint32_t g_pulse_count = 0;
volatile uint32_t g_atpls_count = 0;
extern IOT_Info gIOTInfo;
extern LTE_STATE gLteCurrentState;
TTS_INFO gTTSInfo = {0};
uint8_t gFaultRecords[10] = { 0 };
uint8_t gCurFaultIndex = 0;
uint8_t gRebootCount = 0;
/**
 * @brief 
 * 
 */
void EXTI0_IRQHandler(void)
{
    if(exti_interrupt_flag_get(EXTI_0) != RESET)
    {
        exti_interrupt_flag_clear(EXTI_0);
        lowpower_leave();
    }
}

void lowpower_init()
{
    /* 配置PA0为唤醒引脚，使用EXTI唤醒模式 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);
    
    gpio_init(GPIOA, GPIO_MODE_IPD, GPIO_OSPEED_50MHZ, GPIO_PIN_0);
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOA, GPIO_PIN_SOURCE_0);
    exti_init(EXTI_0, EXTI_INTERRUPT, EXTI_TRIG_BOTH);
    nvic_irq_enable(EXTI0_IRQn, 5, 0);
}


uint8_t GetWheelState()
{
    return g_wheel_status;
}

void EXTI1_IRQHandler(void)
{
    if (RESET != exti_interrupt_flag_get(EXTI_1))
    {
        //if (gIOTInfo.IotState == DEVICE_STATE_LOCK)
        {
            g_pulse_count++;
        }

        g_atpls_count++;
        exti_interrupt_flag_clear(EXTI_1);
    }
}

void pulse_count_task(void *pvParameters)
{
    last_Tick_idle = xTaskGetTickCount();
    log_debug("pulse_count_task is running\n");
    EnableWheelDetection();
    while (1)
    {
        if (g_wheel_status == E_WHEEL_IDLE)
        {
            if (g_pulse_count >= PULSE_THRESHOLD)
            {
                g_pulse_count = 0; //set to 0 and then count in 3s
                vTaskDelay(pdMS_TO_TICKS(COUNT_INTERVAL_MS));
                if (g_pulse_count >= PULSE_THRESHOLD)
                {
                    g_wheel_status = E_WHEEL_RUNNING;
                    g_pulse_count = 0;
                    log_debug("\r\n===========================Wheel is Running===============================================\r\n ");
                }
                else
                {
                    g_pulse_count = 0;
                    last_Tick_idle = (uint32_t)xTaskGetTickCount();
                }
            }
            else if (TRUE == BeTimeOutMN(last_Tick_idle, COUNT_INTERVAL_MS))
            {
                g_pulse_count = 0;
                last_Tick_idle = (uint32_t)xTaskGetTickCount();
            }
        }
        else if (g_wheel_status == E_WHEEL_RUNNING)
        {
            g_pulse_count = 0; //set to 0 and then count in 6s
            vTaskDelay(pdMS_TO_TICKS(COUNT_INTERVAL_MS * 2));
            if (g_pulse_count < PULSE_THRESHOLD * 2)
            {
                g_wheel_status = E_WHEEL_IDLE;
                g_pulse_count = 0;
                log_debug("\r\n===========================Wheel stopped===============================================\r\n ");
            }
        }
        vTaskDelay(100);
    }
}

void wheel_init()
{
    /* GPIOPB1 */
    gpio_init(GPIOB, GPIO_MODE_IPD, GPIO_OSPEED_50MHZ, GPIO_PIN_1);
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOB, GPIO_PIN_SOURCE_1);

    // 配置PB1中断线为上升沿触发
    exti_init(EXTI_1, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    exti_interrupt_flag_clear(EXTI_1);
    nvic_irq_enable(EXTI1_IRQn, 0, 0);
    //g_wheel_status = E_WHEEL_DISABLE;
    int Ret = 0;
    if ((Ret=xTaskCreate(pulse_count_task, "Pulse Task", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, NULL)) != pdPASS)
    {
        log_error("Create pulse_count_task failed %d===============\n",Ret);
    }
    
}

void EnableWheelDetection()
{
    log_debug_t("[EnableWheelDetection]>\n ");
    nvic_irq_enable(EXTI1_IRQn, 0, 0);
    g_wheel_status = E_WHEEL_IDLE;
}

void DisableWheelDetection()
{
    log_debug_t("[DisableWheelDetection]>\n ");
    nvic_irq_disable(EXTI1_IRQn);
    g_wheel_status = E_WHEEL_DISABLE;
}

/**
 * @brief
 *
 * @param data [3]
 */
void hal_get_lsm6d_angular(int16_t *data)
{
    lsm6dsrx_angular_rate_raw_get(&dev_ctx, data);
}

void hal_get_lsm6d_acceleration(int16_t *data)
{
    lsm6dsrx_acceleration_raw_get(&dev_ctx, data);
}

int hal_lsm6d_actual_data()
{
    char buff1[32],buff2[32],buff3[32];
    int16_t angular[3] = {0};
    int16_t acceleration[3] = {0};

    // lsm6d_init();
    hal_get_lsm6d_angular(angular);
    hal_get_lsm6d_acceleration(acceleration);

    float gyroActualXData = convertGyroData(angular[0]);
    float gyroActualYData = convertGyroData(angular[1]);
    float gyroActualZData = convertGyroData(angular[2]);

    memset(buff1, 0, sizeof(buff1));
    memset(buff2, 0, sizeof(buff2));
    memset(buff3, 0, sizeof(buff3));


    sprintf(buff1, "%.6f", gyroActualXData);
    sprintf(buff2, "%.6f", gyroActualYData);
    sprintf(buff3, "%.6f", gyroActualZData);
  //  log_debug_t("\r\n[lsm6d_data]gyroActual x=%s y=%s z=%s\r\n", buff1,buff2,buff3);

    /* Convert raw accelerometer data to actual values */
    float accelActualXData = convertAccelData(acceleration[0]);
    float accelActualYData = convertAccelData(acceleration[1]);
    float accelActualZData = convertAccelData(acceleration[2]);

    memset(buff1, 0, sizeof(buff1));
    memset(buff2, 0, sizeof(buff2));
    memset(buff3, 0, sizeof(buff3));

    sprintf(buff1, "%.6f", accelActualXData);
    sprintf(buff2, "%.6f", accelActualYData);
    sprintf(buff3, "%.6f", accelActualZData);

   // log_debug_t("[lsm6d_data]accelActual x=%s y=%s z=%s\r\n", buff1,buff2,buff3);

    double delta1 = atan(accelActualXData / sqrt(accelActualYData*accelActualYData + accelActualZData * accelActualZData)) * 57.2974;
    double delta2 = atan(accelActualYData / sqrt(accelActualXData*accelActualXData + accelActualZData * accelActualZData)) * 57.2974;

    memset(buff1, 0, sizeof(buff1));
    memset(buff2, 0, sizeof(buff2));

    sprintf(buff1, "%.1f", delta1);
    sprintf(buff2, "%.1f", delta2);

   // log_debug_t("[lsm6d_data]deta1=%s deta2=%s\r\n", buff1,buff2);
    if(delta1 > 35 || delta1 < -35 || delta2 > 35 || delta2 < -35)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}


int hal_lsm6d_accel_data(float *accelXData, float *accelYData, float *accelZData)
{
    int16_t angular[3] = {0};
    int16_t acceleration[3] = {0};

    // lsm6d_init();
    hal_get_lsm6d_angular(angular);
    hal_get_lsm6d_acceleration(acceleration);

    /* Convert raw accelerometer data to actual values */
    float accelActualXData = convertAccelData(acceleration[0]);
    float accelActualYData = convertAccelData(acceleration[1]);
    float accelActualZData = convertAccelData(acceleration[2]);

    *accelXData = accelActualXData;
    *accelYData = accelActualYData;
    *accelZData = accelActualZData;

    return 1;
}

/**
 * @brief 获取RTC时间
 *
 * @param time
 */
uint32_t GetSystemTime()
{
    return hal_get_unix_time();
}

void SetSystemTime(uint32_t time)
{
    hal_rtc_set(time);
}

void SetSystemTimeByDate(Date* pDate)
{
    //struct timeval tv;
    //long TimeSec;
    //struct tm t_tm;
    //t_tm.tm_year = pDate->Year - 1900;
    //t_tm.tm_mon = pDate->Month - 1;
    //t_tm.tm_mday = pDate->Day;
    //t_tm.tm_hour = pDate->Hour;
    //t_tm.tm_min = pDate->Minute;
    //t_tm.tm_sec = pDate->Second;
    //t_tm.tm_isdst = 0;
    //TimeSec = mktime(&t_tm);
    //if (TimeSec > 0x11A000000 || TimeSec <= 0)//2119/12/5 7:15:12
    //  return -1;
    ////TimeSec = 1586419093;
    //tv.tv_sec = TimeSec;
    //tv.tv_usec = 0;
    //if (settimeofday(&tv, (struct timezone *) 0) < 0)
    //{
    //  printf("Set system datatime error!\n");
    //  return -2;
    //}
}

/**
 * @brief Get the lock status object
 *
 * @param index 1-3 对应3个锁开关信号
 * @return uint8_t 0-open 1-close
 */
uint8_t GetLockSwitchState(uint8_t index)
{
    uint8_t value = 0;

    switch (index)
    {
    case 1:
        value = gpio_input_bit_get(SWA_PIN_PORT, SWA1_PIN_GPIO);//BATTERY LOCK SWITCH
        break;
    case 2:
        value = gpio_input_bit_get(SWB_PIN_PORT, SWB1_PIN_GPIO);
        break;
    case 3:
        value = gpio_input_bit_get(SWB_PIN_PORT, SWB2_PIN_GPIO);
        break;
    default:
        break;
    }

    return value;
}

/**
 * @brief Get the voltage object
 *
 * @param V0
 * @param V1
 */
void get_voltage(s_adc_value* pAdcValue)
{
    uint16_t ADC0_CHx[ADC0_CHANNELS] = {0};
    ADCx_Smoothings((uint16_t *)ADC0_Buffer, ADC0_CHANNELS, ADC0_NUMBER, ADC0_CHx);
    //log_debug("CH0:%f, CH1:%f,CH2:%f\n", ADC0_CHx[0]*3.3/4096, ADC0_CHx[1] * 3.3 / 4096, ADC0_CHx[2] * 3.3 / 4096);
        
    // 12bit ref3.3
    pAdcValue->big_Bat = (3.3 * ADC0_CHx[1]*10.33) / (4096*0.33)+ gIOTInfo.MainBatCalib; //大电池
    pAdcValue->small_Bat = 3.3 * ADC0_CHx[0] *2/ 4096+ gIOTInfo.BakBatCalib; //小电池
    pAdcValue->ntc = 3.3 * ADC0_CHx[2] / 4096;
        
    //log_debug_t("big=[%f] small=[%f] ntc=[%f]\r\n", pAdcValue->big_Bat, pAdcValue->small_Bat, pAdcValue->ntc);
}

bool isMainBatConnected()
{
    uint16_t ADC0_CHx[ADC0_CHANNELS] = { 0 };
    ADCx_Smoothings((uint16_t *)ADC0_Buffer, ADC0_CHANNELS, ADC0_NUMBER, ADC0_CHx);

    // 12bit ref3.3
    double MainBatVol = (3.3 * ADC0_CHx[1] * 10.33) / (4096 * 0.33); //大电池

    if (MainBatVol > MAIN_BAT_CONNECT_MIN_VOL)
        return true;
    else
        return false;
}

uint8_t BackupBatVol2SOC(float Vol)
{
    float VolTable[] = { 3.9372,3.8854,3.8426 ,3.802 ,3.7636 ,3.727 ,3.6879 ,3.6542 ,3.6151 ,3.581 ,3.5506 ,3.523 ,3.5007 ,3.4793 ,3.4585 ,3.4368 ,3.4114 ,3.3835 ,3.3482 ,3.2921 };
    uint8_t SocTable[] = { 100,95,90,85,80,75,70,65,60,55,50,45,40,35,30,25,20,15,10,5 };

    int i = 0;
    for (i = 0; i < sizeof(VolTable) / sizeof(float); i++)
    {
        if (Vol > VolTable[i])
            break;
    }
    return SocTable[i];
}

int GetBackupBatTemp()
{
    uint16_t ADC0_CHx[ADC0_CHANNELS] = { 0 };
    ADCx_Smoothings((uint16_t *)ADC0_Buffer, ADC0_CHANNELS, ADC0_NUMBER, ADC0_CHx);//to do , ADC0_Buffer keeps refresh

    double NTCVol = 0;
    // 12bit ref3.3

    NTCVol = 3.3 * ADC0_CHx[2] / 4096;

    return NTCVol2Temp(NTCVol);
}

int NTCVol2Temp(double Vol)
{
    float RTable[] = {107.45,82.85,64.43,50.51,39.91,31.77,25.46,20.55,16.69,13.64,11.22,9.27,7.71,6.44,5.41,4.57,3.87,3.3,2.82,2.42,2.09,1.8,1.57,1.37,1.19,1.05,0.92,-1};
    int TempTable[] = {-30,-25,-20,-15,-10,-5,0,5,10,15,20,25,30,35,40,45,50,55,60,65,70,75,80,85,90,95,100,0};
    
    double R = 10 * Vol / (3.3 - Vol);
    int i = 0;

    for ( i = 0; i < sizeof(RTable) / sizeof(int); i++)
    {
        if (R > RTable[i])
            break;
    }

   // log_debug("NTC Temperature is %d,i=%d\n", TempTable[i],i);
    return TempTable[i];
}


void ResetLTE()
{
    hal_lte_reset();
}

int PlayVoiceTTS(char* pContent, int Encoding) //0 - GB2312, 1 - unicode
{
    static char RecvATString[80] = { 0 };
    static char Cmd[80] = { 0 };
    int RecvLen = sizeof(RecvATString);
    char *pRecvBuf = NULL;
return 0;//sjc
    if (gLteCurrentState.LteState < LTE_MQTT_SUB_TOPIC)
        return -5;

    memset(RecvATString, 0, sizeof(RecvATString));
//    int ContentLen = 0;
    if (pContent == NULL)
    {
        return -1;
    }

    if ((strlen(pContent) )> 60)
    {
        log_error("[PlayVoiceTTS]TTS content is longer than 60 char\r\n");
        return -2;
    }

    if (Encoding != 0 && Encoding != 1)
    {
        log_error("[PlayVoiceTTS][error] ret = -3!\r\n");
        return -3;
    }

    //ENABLE PA
    hal_tts_pa_en(ON);

    sprintf(Cmd,"AT+GTTS=1,\"%s\",%d\r\n", pContent, Encoding);
    pRecvBuf = SendRecvATCmd(Cmd, GTTS, AT_SET, RecvATString, &RecvLen,5, 10000); 
    if (pRecvBuf != NULL && RecvLen != -1)
    {
        if (ParsePackageCommon(RecvATString, RecvLen,"END",4) == AT_SUCCESS)
        {
            //DISABLE PA
            hal_tts_pa_en(OFF);
            return AT_SUCCESS;
        }
        else
        {
            log_warn("GTTS ParsePackageCommon failed\r\n");
        }
    }
    else
    {
        //timeout
        log_warn("GTTS Timeout\r\n");
    }
    //DISABLE PA
    hal_tts_pa_en(OFF);
    return -4;

}

void HWReboot()
{
    hal_bat_en(0);
}
void RebootSystem(uint8_t FaultCode)
{
    if (gCurFaultIndex >= sizeof(gFaultRecords))
        gCurFaultIndex = 0;
    gFaultRecords[gCurFaultIndex++] = FaultCode;
    SaveIOTConfig(&gIOTInfo);
    vTaskDelay(50);
    if (isMainBatConnected()&&!CheckMovement())
    {
        log_info_t("Reboot system~~~~~~~~~~~~~~~~~~~~~~~~~! \r\n");
        __set_FAULTMASK(1); // 关闭中断,确保跳转过程中 不会进入中断,导致跳转失败
        NVIC_SystemReset();
    }
    else
    {
        log_info_t("Main Battery not connected, CAN NOT Reboot system~~~~~~~~~~~~~~~~~~~~~~~~~! \r\n");
    }
    
}

void HALRS485Send(const char *buffer, uint16_t len)
{
    rs485_uart_send_block(buffer, len);
}

void SensorInit()
{
    vTaskDelay(200);
    hal_IIC_init();
    vTaskDelay(200);
    log_debug_t("sensor init\n");
    lsm6d_init();
}

uint8_t GetACCState()
{
    uint8_t value = 0;

    value = gpio_input_bit_get(LED1_PIN_PORT, LED1_PIN_GPIO)==1 ? 0:1;

    return value;
    //return gIOTInfo.AccStat;
}

