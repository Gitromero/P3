#include "UART.h"

UART_HandleTypeDef huart2;
char rx_char;

void UART_write(char c) {
    HAL_UART_Transmit(&huart2, (uint8_t*)&c, 1, HAL_MAX_DELAY);
}

void UART_print(char *s) {
    while (*s)
        UART_write(*s++);
}

void UART_ESC(char *s) {
    UART_write(0x1B);  // ESC
    UART_print(s);
}
void UART_Clear(void) {
	UART_ESC("[2J");
	UART_ESC("[H");

    return;
}
/* Color controls */
void setColorRed(void)   { UART_ESC("[31m"); }
void setColorGreen(void) { UART_ESC("[32m"); }
void setColorBlue(void)  { UART_ESC("[34m"); }
void setColorWhite(void) { UART_ESC("[A7m"); }
void resetAttr(void)     { UART_ESC("[0m"); }


void UART_Init_IT(void)
{
    HAL_UART_Receive_IT(&huart2, (uint8_t *)&rx_char, 1);
}
/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
void MX_USART2_UART_Init(void)
{
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;

  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  NVIC_EnableIRQ(USART2_IRQn);
  __enable_irq();

  USART2->CR1 |= USART_CR1_UE;
  UART_Clear();

}
void USART2_IRQHandler(void) {
    if (USART2->ISR & USART_ISR_RXNE) {
        char c = USART2->RDR;
        switch (c)
        {
            case 'R': setColorRed(); break;
            case 'G': setColorGreen(); break;
            case 'B': setColorBlue(); break;
            case 'W': setColorWhite(); break;
            default: UART_write(c); break;
        }

        // Restart RX interrupt
        HAL_UART_Receive_IT(&huart2, (uint8_t *)&rx_char, 1);
    }
}