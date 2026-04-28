#ifndef _HAL_DR_ADC_H_
#define _HAL_DR_ADC_H_

/**
 * Includes
 */
#include "gd32f30x.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */
#define ADC0_CHANNELS	3
#define ADC0_NUMBER		16

extern uint16_t ADC0_Buffer[ADC0_CHANNELS][ADC0_NUMBER];

typedef struct 
{
  double small_Bat;
	double big_Bat;
	double ntc;
}s_adc_value;


void task_adc_smothing_event(void);
void ADCx_Smoothings(const uint16_t *adc_buf, uint8_t channels, uint8_t number, uint16_t *smd_buf);
void hal_get_big_bat(void * value);
void hal_get_small_bat(void * value);
void hal_ADC_init(void);

#ifdef __cplusplus
}
#endif

#endif  /**/

