#ifndef FRAME_RX_H
#define FRAME_RX_H

#include "uart_rx.h"

enum { FRAME_MAX = 256 };

// Готовый кадр выдаётся целиком вместе со временем получения CRC.
typedef struct {
    unsigned char data[FRAME_MAX];
    unsigned int size;
    unsigned int received_at;
} Frame;

// Счётчики для отладки. rx_err соответствует однобайтовому полю телеметрии.
typedef struct {
    unsigned int good, bad_len, bad_addr, timeouts, losses;
    unsigned char rx_err;
} FrameStats;

// Задаёт ожидаемый адрес и сбрасывает состояние.
void Frame_Init(unsigned char address);
// Принимает один байт. При результате 1 кадр в out готов к передаче обработчику.
int Frame_Push(RxByte byte, Frame *out);
// Вызывать после опустошения кольца для сброса зависшего кадра.
void Frame_Idle(unsigned int now);
// Возвращает текущие счётчики.
FrameStats Frame_Stats(void);

#ifdef T43_RX_TEST
// Проверка сборки без внешнего UART. Ноль означает успех.
int Frame_SelfTest(void);
#endif
#endif
