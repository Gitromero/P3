#include "ADC.h"

volatile uint16_t ADC_value = 0;
volatile uint8_t ADC_flag = 0;

void ADC_Init(void)
{
    /* =========================================================
     * GPIO PA0 = ADC1_IN5
     * ========================================================= */

    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    /* PA0 analog mode */
    GPIOA->MODER &= ~GPIO_MODER_MODE0_Msk;
    GPIOA->MODER |= GPIO_MODER_MODE0_Msk;

    /* No pull-up / pull-down */
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD0_Msk;

    /* Connect PA0 analog switch */
    GPIOA->ASCR |= GPIO_ASCR_ASC0;


    /* =========================================================
     * ADC CLOCK
     * ========================================================= */

    RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;

    /*
     * Synchronous ADC clock.
     * CKMODE = 01 -> HCLK / 1
     *
     * With your current 40 MHz system clock,
     * ADC runs at 40 MHz.
     */
    ADC123_COMMON->CCR &= ~ADC_CCR_CKMODE_Msk;
    ADC123_COMMON->CCR |= ADC_CCR_CKMODE_0;


    /* =========================================================
     * ADC POWER
     * ========================================================= */

    /* Exit deep-power-down */
    ADC1->CR &= ~ADC_CR_DEEPPWD;

    /* Enable ADC voltage regulator */
    ADC1->CR |= ADC_CR_ADVREGEN;

    /*
     * Allow regulator time to stabilize.
     * This delay is only during initialization.
     */
    for (volatile uint16_t i = 0; i < 1000; i++)
    {
        for (volatile uint16_t j = 0; j < 100; j++)
        {
            __NOP();
        }
    }


    /* =========================================================
     * ADC CALIBRATION
     * ========================================================= */

    /* ADC must be disabled before calibration */
    ADC1->CR &= ~ADC_CR_ADEN;

    /* Single-ended calibration */
    ADC1->CR &= ~ADC_CR_ADCALDIF;

    /* Start calibration */
    ADC1->CR |= ADC_CR_ADCAL;

    /* Wait for calibration */
    while (ADC1->CR & ADC_CR_ADCAL)
    {
    }


    /* =========================================================
     * ADC INPUT CONFIG
     * ========================================================= */

    /* ADC1_IN5 = single-ended */
    ADC1->DIFSEL &= ~ADC_DIFSEL_DIFSEL_5;


    /* =========================================================
     * ENABLE ADC
     * ========================================================= */

    /* Clear ADC ready flag */
    ADC1->ISR |= ADC_ISR_ADRDY;

    /* Enable ADC */
    ADC1->CR |= ADC_CR_ADEN;

    /* Wait until ADC is ready */
    while (!(ADC1->ISR & ADC_ISR_ADRDY))
    {
    }

    /* Clear ADC ready */
    ADC1->ISR |= ADC_ISR_ADRDY;


    /* =========================================================
     * CONVERSION SEQUENCE
     * ========================================================= */

    /*
     * One conversion only.
     * SQ1 = channel 5.
     */
    ADC1->SQR1 &= ~(ADC_SQR1_SQ1_Msk |
                    ADC_SQR1_L_Msk);

    ADC1->SQR1 |= (5U << ADC_SQR1_SQ1_Pos);


    /* =========================================================
     * SAMPLE TIME
     * ========================================================= */

    /*
     * Channel 5 sample time = 2.5 ADC clocks.
     *
     * SMP5 = 000
     */
    ADC1->SMPR1 &= ~ADC_SMPR1_SMP5_Msk;


    /* =========================================================
     * ADC INTERRUPT
     * ========================================================= */

    /* Interrupt at end of conversion */
    ADC1->IER |= ADC_IER_EOCIE;

    /* Clear old EOC flag */
    ADC1->ISR |= ADC_ISR_EOC;

    NVIC_ClearPendingIRQ(ADC1_2_IRQn);
    NVIC_EnableIRQ(ADC1_2_IRQn);

    __enable_irq();
}


void ADC_Start(void)
{
    /*
     * Assignment requires a single conversion initiated
     * by setting the ADC start-conversion bit.
     */
    if (!(ADC1->CR & ADC_CR_ADSTART))
    {
        ADC1->CR |= ADC_CR_ADSTART;
    }
}


void ADC1_2_IRQHandler(void)
{
    if (ADC1->ISR & ADC_ISR_EOC)
    {
        /*
         * Save conversion result.
         * Reading DR also services the conversion result.
         */
        ADC_value = (uint16_t)ADC1->DR;

        ADC_flag = 1;
    }
}


uint16_t ADC_to_mv(uint16_t raw)
{
    /*
     * 12-bit ADC:
     *
     * mV = raw * 3300 / 4095
     *
     * Cast to uint32_t BEFORE multiplication to avoid overflow.
     */
    return (uint16_t)(
        ((uint32_t)raw * VREF_MV) / ADC_MAX_VALUE
    );
}