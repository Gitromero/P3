#ifndef ADC_H
#define ADC_H

#include <stdint.h>
#include "stm32l476xx.h"

#define VREF_MV       3300U
#define ADC_MAX_VALUE 4095U

extern volatile uint16_t ADC_value;
extern volatile uint8_t ADC_flag;

void ADC_Init(void);
void ADC_Start(void);
uint16_t ADC_to_mv(uint16_t raw);

#endif