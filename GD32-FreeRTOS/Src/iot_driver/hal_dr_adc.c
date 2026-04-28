/**
 * @file hal_dr_adc.c
 * @author eason (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-05
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "systick.h"
#include "hal_dr_adc.h"
#include "bsp_dr_io_control.h"

// F303 12位ADC
#include "co_debug.h"

#define ADC0_PORT                   GPIOA
#define ADC0_ADI_PIN                GPIO_PIN_4      //ADC0_CH4  小电池
#define ADC0_InnerBatV_PIN          GPIO_PIN_5      //ADC0_CH5  大电池
#define ADC0_NTC                    GPIO_PIN_6      //NTC

uint16_t ADC0_Buffer[ADC0_CHANNELS][ADC0_NUMBER];

/*
 * 均值滤波：对DMA读取后的所有ADC通道数据进行处理
 */
void ADCx_Smoothings(const uint16_t *adc_buf, uint8_t channels, uint8_t number, uint16_t *smd_buf)
{
    uint8_t i, j;
    uint16_t cache_smooth[ADC0_CHANNELS] = {0};

    for (i = 0; i < number; i++)
    {
        for (j = 0; j < channels; j++)
        {
            *(cache_smooth + j) += *(adc_buf + i * channels + j);
        }
    }

    for (i = 0; i < channels; i++)
    {
        *(smd_buf + i) = *(cache_smooth + i) >> 4;
    }
}

/**
 * @brief 10ms run
 *
 */
void task_adc_smothing_event(void)
{

}


void rcu_config(void)
{
    /* enable GPIOA clock */
    rcu_periph_clock_enable(RCU_GPIOA);
    /* enable ADC clock */
    rcu_periph_clock_enable(RCU_ADC0);
    /* enable DMA0 clock */
    rcu_periph_clock_enable(RCU_DMA0);
    /* config ADC clock */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV6);
}

void dma_config(void)
{
    /* ADC_DMA_channel configuration */
    dma_parameter_struct dma_data_parameter;

    /* ADC DMA_channel configuration */
    dma_deinit(DMA0, DMA_CH0);

    /* initialize DMA single data mode */
    dma_data_parameter.periph_addr  = (uint32_t)(&ADC_RDATA(ADC0));
    dma_data_parameter.periph_inc   = DMA_PERIPH_INCREASE_DISABLE;
    dma_data_parameter.memory_addr  = (uint32_t)(ADC0_Buffer[0]);
    dma_data_parameter.memory_inc   = DMA_MEMORY_INCREASE_ENABLE;
    dma_data_parameter.periph_width = DMA_PERIPHERAL_WIDTH_16BIT;
    dma_data_parameter.memory_width = DMA_MEMORY_WIDTH_16BIT;
    dma_data_parameter.direction    = DMA_PERIPHERAL_TO_MEMORY;
    dma_data_parameter.number       = ADC0_CHANNELS*ADC0_NUMBER;//4;
    dma_data_parameter.priority     = DMA_PRIORITY_HIGH;
    dma_init(DMA0, DMA_CH0, &dma_data_parameter);

    dma_circulation_enable(DMA0, DMA_CH0);

    /* enable DMA channel */
    dma_channel_enable(DMA0, DMA_CH0);
}
/*!
    \brief      configure the ADC peripheral
    \param[in]  none
    \param[out] none
    \retval     none
*/
void adc_config(void)
{
    /* ADC mode config */
    adc_mode_config(ADC_MODE_FREE);
    /* ADC continuous function enable */
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, ENABLE);
    /* ADC scan function enable */
    adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);
    /* ADC data alignment config */
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);

    /* ADC channel length config */
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, ADC0_CHANNELS);

    /* ADC regular channel config */
    adc_regular_channel_config(ADC0, 0, ADC_CHANNEL_4, ADC_SAMPLETIME_55POINT5); //ADC_SAMPLETIME_55POINT5
    adc_regular_channel_config(ADC0, 1, ADC_CHANNEL_5, ADC_SAMPLETIME_55POINT5);
    //adc_regular_channel_config(ADC0, 2, ADC_CHANNEL_6, ADC_SAMPLETIME_55POINT5);
      adc_regular_channel_config(ADC0, 2, ADC_CHANNEL_6, ADC_SAMPLETIME_239POINT5); //精度高

    /* ADC trigger config */
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);

    /* ADC resolution config */
    adc_resolution_config(ADC0, ADC_RESOLUTION_12B);

    /* ADC DMA function enable */
    adc_dma_mode_enable(ADC0);
    /* enable ADC interface */
    adc_enable(ADC0);
    // delay_1ms(1);
    /* ADC calibration and reset calibration */
    adc_calibration_enable(ADC0);

    /* ADC software trigger enable */
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
}

void hal_ADC_init()
{
    //ADC gpio
    gpio_init(ADC0_PORT, GPIO_MODE_AIN, GPIO_OSPEED_MAX, ADC0_ADI_PIN | ADC0_InnerBatV_PIN | ADC0_NTC);

    rcu_config();
    adc_config();
    dma_config();
}
