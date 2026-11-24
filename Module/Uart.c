#include "Uart.h"
#include "stm32f103xb.h"
#include "stm32f1xx_hal_uart.h"
#include "usart.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

#define UART_RX_BUFFER_SIZE 64

static uint8_t uart_rx_byte;
static char uart_rx_buffer[UART_RX_BUFFER_SIZE];
static uint8_t uart_rx_index = 0;
static uint8_t uart_command_ready = 0;
static volatile uint32_t uart_last_rx_tick = 0;

void Uart_Init(void) {
    uart_rx_index = 0;
    uart_command_ready = 0;

    memset(uart_rx_buffer, 0, sizeof(uart_rx_buffer));

    HAL_UART_Receive_IT(&huart1, &uart_rx_byte, 1);
}

void Uart_SendString(const char *str) {
    if (str == NULL) {
        return;
    }

    HAL_UART_Transmit(&huart1, (uint8_t *)str, strlen(str), 1000);
    HAL_Delay(2000);
}

uint8_t Uart_GetCommand(char *command, uint16_t length) {
    if (command == NULL || length == 0) {
        return 0;
    }

    if (!uart_command_ready) {
        if (uart_rx_index == 0 || HAL_GetTick() - uart_last_rx_tick < 20) {
            return 0;
        }

        uart_rx_buffer[uart_rx_index] = '\0';
        uart_command_ready = 1;
        uart_rx_index = 0;
    }

    strncpy(command, uart_rx_buffer, length - 1);
    command[length - 1] = '\0';

    uart_command_ready = 0;

    return 1;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART1) {
        if (!uart_command_ready) {
            uart_last_rx_tick = HAL_GetTick();

            if (uart_rx_byte == '\r' || uart_rx_byte == '\n') {
                if (uart_rx_index > 0) {
                    uart_rx_buffer[uart_rx_index] = '\0';

                    uart_command_ready = 1;
                    uart_rx_index = 0;
                }
            }
            else {
                if (uart_rx_index < UART_RX_BUFFER_SIZE - 1) {
                    uart_rx_buffer[uart_rx_index++] = uart_rx_byte;
                }
                else {
                    uart_rx_index = 0;
                }
            }
        }
        HAL_UART_Receive_IT(&huart1, &uart_rx_byte, 1);
    }
}
