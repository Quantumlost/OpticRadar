#ifndef __UART_H
#define __UART_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

void Uart_Init(void);
void Uart_SendString(const char *str);

uint8_t Uart_GetCommand(char *command, uint16_t length);

#endif

