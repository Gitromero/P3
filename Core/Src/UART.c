#include "UART.h"

/*
 * NUCLEO-L476RG virtual COM port:
 *   PA2 -> USART2_TX
 *   PA3 -> USART2_RX
 *   AF7
 *
 * This driver is register-level/bare-metal. It assumes APB1 is running at
 * SystemCoreClock, which is true for the supplied main.c clock configuration
 * (APB1 prescaler = 1).
 */

static volatile char rx_char;

void UART_Init(void)
{
    /* GPIOA clock */
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    /* PA2 and PA3 -> alternate-function mode */
    GPIOA->MODER &= ~(GPIO_MODER_MODE2_Msk | GPIO_MODER_MODE3_Msk);
    GPIOA->MODER |=  (GPIO_MODER_MODE2_1 | GPIO_MODER_MODE3_1);

    /* AF7 = USART2 on PA2/PA3 */
    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2_Msk | GPIO_AFRL_AFSEL3_Msk);
    GPIOA->AFR[0] |=  (7U << GPIO_AFRL_AFSEL2_Pos)
                    | (7U << GPIO_AFRL_AFSEL3_Pos);

    /* No pull resistors, medium/high output speed on TX */
    GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPD2_Msk | GPIO_PUPDR_PUPD3_Msk);
    GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED2_0;

    /* USART2 peripheral clock */
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;

    /* Disable while configuring */
    USART2->CR1 = 0;
    USART2->CR2 = 0;
    USART2->CR3 = 0;

    /*
     * Oversampling by 16 (OVER8 = 0).
     * With APB1 prescaler = 1, USART2 clock = SystemCoreClock.
     * BRR ~= fCK / baud.
     */
    USART2->BRR = (SystemCoreClock + (UART_BAUD / 2U)) / UART_BAUD;

    /* 8 data bits, no parity, 1 stop bit, TX + RX enabled */
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE;

    /* Enable USART */
    USART2->CR1 |= USART_CR1_UE;

    UART_Clear();
}

void UART_Init_IT(void)
{
    /* Optional receive interrupt support */
    USART2->CR1 |= USART_CR1_RXNEIE;
    NVIC_ClearPendingIRQ(USART2_IRQn);
    NVIC_EnableIRQ(USART2_IRQn);
}

void UART_write(char c)
{
    while (!(USART2->ISR & USART_ISR_TXE)) {
        /* wait until transmit data register is empty */
    }

    USART2->TDR = (uint8_t)c;
}

void UART_print(const char *s)
{
    while (*s != '\0') {
        UART_write(*s++);
    }
}

void UART_ESC(const char *s)
{
    UART_write(0x1B);
    UART_print(s);
}

void UART_Clear(void)
{
    UART_ESC("[2J");
    UART_ESC("[H");
}

void UART_print_uint(uint32_t value)
{
    char digits[10];
    uint8_t count = 0;

    if (value == 0U) {
        UART_write('0');
        return;
    }

    while (value > 0U) {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    }

    while (count > 0U) {
        UART_write(digits[--count]);
    }
}

void setColorRed(void)   { UART_ESC("[31m"); }
void setColorGreen(void) { UART_ESC("[32m"); }
void setColorBlue(void)  { UART_ESC("[34m"); }
void setColorWhite(void) { UART_ESC("[37m"); }
void resetAttr(void)     { UART_ESC("[0m"); }

void USART2_IRQHandler(void)
{
    if (USART2->ISR & USART_ISR_RXNE) {
        rx_char = (char)USART2->RDR;

        switch (rx_char) {
            case 'R': setColorRed();   break;
            case 'G': setColorGreen(); break;
            case 'B': setColorBlue();  break;
            case 'W': setColorWhite(); break;
            default:  UART_write(rx_char); break;
        }
    }
}