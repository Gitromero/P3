#include "ADC.h"

volatile uint16_t ADC_value;
volatile uint8_t ADC_flag = 0;   // global for interrupt access

void ADC_Init(void)
{
	RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;   // turn on clock for ADC

	    // ADC will run at the same speed as CPU (HCLK / 1) since AHB prescaler is 1
	    ADC123_COMMON->CCR = (ADC123_COMMON->CCR &
	                          ~(ADC_CCR_CKMODE)) | ADC_CCR_CKMODE_0;

	    // power up ADC and voltage regulator
	    ADC1->CR &= ~ADC_CR_DEEPPWD;
	    ADC1->CR |= ADC_CR_ADVREGEN;

	    for (uint16_t i = 0; i < 1000; i++) {
	        for (uint16_t j = 0; j < 100; j++);
	    }   // delay at least 20us for ADC voltage regulator to power up

	    ADC1->CR &= ~(ADC_CR_ADEN | ADC_CR_ADCALDIF); // ensure ADC is not enabled, single ended calibration
	    ADC1->CR |= ADC_CR_ADCAL;                     // start calibration
	    while (ADC1->CR & ADC_CR_ADCAL);              // wait for calibration to finish

	    // configure single ended mode before enabling ADC
	    ADC1->DIFSEL &= ~(ADC_DIFSEL_DIFSEL_5); // PA0 is ADC1_IN5, single ended mode

	    // enable ADC
	    ADC1->ISR |= ADC_ISR_ADRDY;   // clear ADC Ready flag by writing a 1
	    ADC1->CR  |= ADC_CR_ADEN;     // enable ADC
	    while (!(ADC1->ISR & ADC_ISR_ADRDY)); // wait for ADC Ready flag
	    ADC1->ISR |= ADC_ISR_ADRDY;   // clear ADC Ready flag by writing a 1

	    // configure ADC
	    ADC1->SQR1 &= ~(ADC_SQR1_SQ1_Msk | ADC_SQR1_L_Msk); // set sequence to 1 conversion on channel 5
	    ADC1->SQR1 |= (5 << ADC_SQR1_SQ1_Pos);

	    // enable interrupt for ADC
	    ADC1->IER |= ADC_IER_EOC;    // interrupt after conversion
	    ADC1->ISR |= ADC_ISR_EOC;    // clear EOC flag
	    NVIC->ISER[0] = (1 << (ADC1_2_IRQn & 0x1F));
	    __enable_irq();

	    // configure GPIO pin PA0
	    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;  // turn on clock for GPIOA (PA0 = ADC1_IN5)
	    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL0); // clear AF
	    GPIOA->MODER |= GPIO_MODER_MODE0;     // analog mode for PA0
	    GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPD0);  // no pull-up/down

	    ADC1->CR |= ADC_CR_ADSTART; // start conversion
}

void ADC1_2_IRQHandler(void)
{
    if (ADC1->ISR & ADC_ISR_EOC) { // check for ADC1 conversion
        ADC_value = ADC1->DR;
        ADC_flag = 1;
    }
}
uint16_t ADC_to_mv(uint16_t val)
{
    return val * VREF / ADC_REF;
}