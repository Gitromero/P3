#ifndef UART_H
#define UART_H

#include "main.h"
#include <stdint.h>

extern UART_HandleTypeDef huart2;   // Provided by CubeMX main.c

void UART_Init_IT(void);
void UART_write(char c);
void UART_print(char *s);
void UART_ESC(char *s);

/* Color functions */
void setColorRed(void);
void setColorGreen(void);
void setColorBlue(void);
void setColorWhite(void);
void resetAttr(void);
void MX_USART2_UART_Init(void);

#endif