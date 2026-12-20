#include "uart_loop_test.h"

/* Complete T43 binary frames for the drive motor only. */
static uint8_t crc8(const uint8_t *data, unsigned count)
{
    uint8_t crc = 0;
    for (unsigned i = 0; i < count; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (uint8_t)((crc >> 1) ^ ((crc & 1U) ? 0x8CU : 0U));
    }
    return crc;
}

void UartLoopTest_Task(UART_HandleTypeDef *uart, uint32_t now_ms)
{
    static const int8_t speeds[] = {127, 0, -127, 0};
    static const uint32_t times[] = {1000U, 500U, 1000U, 500U};
    static uint32_t started;
    static uint8_t phase;
    static uint8_t sequence;
    static uint8_t sent;
    uint8_t frame[8] = {0xAC, 0x53, 5, 0, 0x63, 0x01, 0, 0};

    if (sent && (uint32_t)(now_ms - started) < times[phase]) return;
    if (sent) phase = (uint8_t)((phase + 1U) % 4U);

    frame[3] = sequence;
    frame[6] = (uint8_t)speeds[phase];
    frame[7] = crc8(&frame[2], 5U);
    if (HAL_UART_Transmit(uart, frame, sizeof(frame), 100U) == HAL_OK) {
        sequence++;
        started = HAL_GetTick();
        sent = 1U;
    }
}
