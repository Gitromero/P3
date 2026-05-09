#ifndef ADC_H
#define ADC_H

#include "stm32l4xx.h"

#define VREF    3300        // mV
#define ADC_REF 4095        // 12-bit ADC

extern volatile uint16_t ADC_value;
extern volatile int adc_flag;

void ADC1_2_IRQHandler(void);
void ADC_Init(void);
uint16_t ADC_to_mv(uint16_t val);

#endif