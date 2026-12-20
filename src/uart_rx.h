#ifndef T43_UART_RX_H
#define T43_UART_RX_H

#include "stm32f4xx_hal.h"

// Один элемент кольца: время приёма в мс и признак потери перед этим байтом.
typedef struct {
    unsigned int time_ms;
    unsigned char data;
    unsigned char loss_before;
} RxByte;

// Счётчики разных причин потерь для просмотра в отладчике.
typedef struct {
    unsigned int full_drops;
    unsigned int uart_errors;
    unsigned int arm_errors;
} RxStats;

// Один раз запускает приём после настройки USART1 в CubeMX.
void Rx_Start(UART_HandleTypeDef *port);
// В основном цикле повторяет запуск, если HAL не смог включить приём.
void Rx_Service(void);
// В основном цикле извлекает старейший байт. Возвращает 1 при успехе.
int Rx_Read(RxByte *out);
// Возвращает согласованные значения счётчиков.
RxStats Rx_GetStats(void);
// Принимает события из двух стандартных обработчиков HAL.
void Rx_OnByte(UART_HandleTypeDef *port);
void Rx_OnError(UART_HandleTypeDef *port);

#ifdef T43_RX_TEST
// Перед запуском UART проверяет кольцо; результат 0 означает успех.
int Rx_SelfTest(void);
#endif
#endif
