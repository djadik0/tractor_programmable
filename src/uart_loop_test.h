#ifndef UART_LOOP_TEST_H
#define UART_LOOP_TEST_H

#include "stm32f4xx_hal.h"

/* Call after Rx_Start(), then once per main-loop iteration. */
void UartLoopTest_Task(UART_HandleTypeDef *uart, uint32_t now_ms);

#endif
