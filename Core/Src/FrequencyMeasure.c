#include "FrequencyMeasure.h"
#include "ADC.h"

volatile uint32_t measured_frequency_hz = 0;
volatile uint8_t  frequency_ready = 0;

static uint32_t sample_rate_hz = FREQ_SAMPLE_RATE_HZ;

/*
 * Frequency detector state.
 *
 * The signal's DC offset is estimated with an integer low-pass filter.
 * Frequency is measured between rising crossings of that moving centerline.
 * Hysteresis prevents noise around the centerline from causing extra edges.
 */
#define DC_FILTER_SHIFT       11
#define CROSS_HYST_CODES      8

static uint8_t  dc_initialized = 0;
static int32_t  dc_q8 = 0;

static uint8_t  armed_for_rise = 0;
static uint8_t  have_crossing = 0;
static uint32_t samples_since_crossing = 0;

/* Q8 moving average of measured period, used to stabilize displayed Hz */
static uint32_t period_avg_q8 = 0;

void FrequencyMeasure_Init(uint32_t requested_sample_rate_hz)
{
    if (requested_sample_rate_hz == 0U) {
        requested_sample_rate_hz = FREQ_SAMPLE_RATE_HZ;
    }

    sample_rate_hz = requested_sample_rate_hz;

    /* TIM2 clock */
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;

    /* Stop and reset timer while configuring */
    TIM2->CR1 &= ~TIM_CR1_CEN;
    TIM2->DIER = 0;
    TIM2->SR = 0;
    TIM2->CNT = 0;
    TIM2->PSC = 0;

    /*
     * The supplied main.c uses APB1 prescaler = 1, therefore TIM2 clock =
     * SystemCoreClock.
     */
    uint32_t ticks_per_sample =
        (SystemCoreClock + (sample_rate_hz / 2U)) / sample_rate_hz;

    if (ticks_per_sample < 2U) {
        ticks_per_sample = 2U;
    }

    TIM2->ARR = ticks_per_sample - 1U;

    /* Update interrupt once per sample */
    TIM2->DIER |= TIM_DIER_UIE;

    NVIC_ClearPendingIRQ(TIM2_IRQn);
    NVIC_EnableIRQ(TIM2_IRQn);

    /* Reset detector state */
    measured_frequency_hz = 0;
    frequency_ready = 0;
    dc_initialized = 0;
    armed_for_rise = 0;
    have_crossing = 0;
    samples_since_crossing = 0;
    period_avg_q8 = 0;

    TIM2->CR1 |= TIM_CR1_CEN;
}

uint32_t FrequencyMeasure_GetSampleRate(void)
{
    return sample_rate_hz;
}

void TIM2_IRQHandler(void)
{
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR &= ~TIM_SR_UIF;

        /*
         * The timer controls sampling time. Each timer event starts exactly
         * one ADC single conversion.
         */
        ADC_Start();
    }
}

void FrequencyMeasure_ProcessSample(uint16_t sample)
{
    if (!dc_initialized) {
        dc_q8 = ((int32_t)sample << 8);
        dc_initialized = 1U;
        return;
    }

    /*
     * Integer moving DC estimate:
     *   dc += (sample - dc) / 2048
     *
     * Keeping the estimate in Q8 preserves fractional precision without
     * floating-point math.
     */
    int32_t target_q8 = ((int32_t)sample << 8);
    dc_q8 += (target_q8 - dc_q8) >> DC_FILTER_SHIFT;

    int32_t dc_code = dc_q8 >> 8;
    int32_t centered = (int32_t)sample - dc_code;

    if (samples_since_crossing < 0xFFFFFFFFU) {
        samples_since_crossing++;
    }

    /*
     * Arm only after the waveform is convincingly below the centerline, then
     * accept a rising crossing only after it moves convincingly above it.
     */
    if (centered <= -CROSS_HYST_CODES) {
        armed_for_rise = 1U;
    }

    if (armed_for_rise && centered >= CROSS_HYST_CODES) {
        if (have_crossing) {
            uint32_t period_samples = samples_since_crossing;

            /*
             * Valid assignment range is 1 Hz .. 1 kHz. Give the detector some
             * margin so startup/transient samples do not get rejected.
             */
            uint32_t min_period = sample_rate_hz / 1500U;
            uint32_t max_period = sample_rate_hz * 2U;

            if (min_period < 1U) {
                min_period = 1U;
            }

            if (period_samples >= min_period &&
                period_samples <= max_period) {

                uint32_t new_period_q8 = period_samples << 8;

                if (period_avg_q8 == 0U) {
                    period_avg_q8 = new_period_q8;
                } else {
                    /*
                     * Smooth period with alpha = 1/4. High-frequency readings
                     * settle rapidly while low-frequency readings retain the
                     * full long-period resolution.
                     */
                    int32_t error =
                        (int32_t)new_period_q8 - (int32_t)period_avg_q8;
                    period_avg_q8 =
                        (uint32_t)((int32_t)period_avg_q8 + (error >> 2));
                }

                if (period_avg_q8 != 0U) {
                    uint64_t numerator =
                        ((uint64_t)sample_rate_hz << 8);

                    measured_frequency_hz =
                        (uint32_t)((numerator + (period_avg_q8 / 2U))
                                   / period_avg_q8);
                    frequency_ready = 1U;
                }
            }
        }

        have_crossing = 1U;
        samples_since_crossing = 0U;
        armed_for_rise = 0U;
    }

    /*
     * If no valid rising crossing appears for more than ~2 seconds, discard
     * the old period so the detector can recover cleanly.
     */
    if (samples_since_crossing > (sample_rate_hz * 2U)) {
        have_crossing = 0U;
        period_avg_q8 = 0U;
        measured_frequency_hz = 0U;
        frequency_ready = 1U;
        samples_since_crossing = 0U;
    }
}