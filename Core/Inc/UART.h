#ifndef UART_H
#define UART_H

#include <stdint.h>
#include "stm32l476xx.h"

#define UART_BAUD 115200U

void UART_Init(void);
void UART_Init_IT(void);

void UART_write(char c);
void UART_print(const char *s);
void UART_ESC(const char *s);
void UART_Clear(void);
void UART_print_uint(uint32_t value);

/* Optional VT100 helpers retained from the earlier UART lab */
void setColorRed(void);
void setColorGreen(void);
void setColorBlue(void);
void setColorWhite(void);
void resetAttr(void);

#endif