#ifndef FREQUENCY_MEASURE_H
#define FREQUENCY_MEASURE_H

#include <stdint.h>
#include "stm32l476xx.h"

/*
 * 20 kS/s gives 20 samples/period at the 1 kHz maximum input frequency,
 * while still being very comfortable for the STM32L476 at 40 MHz.
 */
#define FREQ_SAMPLE_RATE_HZ  20000U

extern volatile uint32_t measured_frequency_hz;
extern volatile uint8_t  frequency_ready;

void FrequencyMeasure_Init(uint32_t sample_rate_hz);
void FrequencyMeasure_ProcessSample(uint16_t sample);
uint32_t FrequencyMeasure_GetSampleRate(void);

#endif