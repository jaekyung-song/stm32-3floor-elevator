#pragma once
#include <stdint.h>
typedef struct { void *Instance; } UART_HandleTypeDef;
typedef struct { int unused; } I2C_HandleTypeDef;
#define USART2 ((void *)2)
int HAL_UART_Receive_IT(UART_HandleTypeDef *, uint8_t *, uint16_t);
int HAL_UART_Transmit(UART_HandleTypeDef *, uint8_t *, uint16_t, uint32_t);
