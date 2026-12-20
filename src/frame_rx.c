#include "frame_rx.h"
#include <string.h>

// Состояние одного сборщика. Все его функции выполняются в основном цикле.
static unsigned char buf[FRAME_MAX];
static unsigned int used, total, last_ms;
static unsigned char own_addr;
static FrameStats stats;

// CRC-8/MAXIM-DOW, младший бит обрабатывается первым.
static unsigned char crc8(const unsigned char *data, unsigned int size)
{
    unsigned char crc = 0;
    for (unsigned int i = 0; i < size; i++) {
        crc ^= data[i];
        // Отражённый полином применяется, когда младший бит равен единице.
        for (int bit = 0; bit < 8; bit++) {
            if (crc & 1U) {
                crc = (unsigned char)((crc >> 1) ^ 0x8CU);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

// Начинает новый сеанс сборки.
void Frame_Init(unsigned char address)
{
    own_addr = address;
    used = 0;
    stats = (FrameStats){0};
}

// Сбрасывает незаконченный кадр после паузы. Вычитание учитывает переполнение тика.
void Frame_Idle(unsigned int now)
{
    if (used && now - last_ms > 20U) {
        used = 0;
        stats.timeouts++;
    }
}

// Возвращает диагностические счётчики текущего сеанса.
FrameStats Frame_Stats(void)
{
    return stats;
}

// Собирает кадр и выдаёт его при совпадении CRC и адреса.
int Frame_Push(RxByte byte, Frame *out)
{
    unsigned char b = byte.data;

    // После потери начинаем поиск заново с текущего байта.
    if (byte.loss_before) {
        used = 0;
        stats.losses++;
    }
    Frame_Idle(byte.time_ms);
    last_ms = byte.time_ms;

    // Ищем AC, затем 53. Повторный AC оставляет поиск на втором байте.
    if (used == 0) {
        if (b == 0xAC) {
            buf[used++] = b;
        }
        return 0;
    }
    if (used == 1 && b != 0x53) {
        used = b == 0xAC ? 1U : 0U;
        return 0;
    }

    // LEN включает SQN, адрес, команду с параметрами и CRC.
    if (used == 2) {
        if (b < 4 || b > 253) {
            stats.bad_len++;
            used = 0;
            return 0;
        }
        total = (unsigned int)b + 3U;
    }

    // Внутри кадра любой байт может быть частью данных.
    buf[used++] = b;
    if (used < 3 || used < total) {
        return 0;
    }

    // После полного кандидата следующий байт начинает новый поиск.
    used = 0;
    if (crc8(buf + 2, total - 3U) != b) {
        stats.rx_err++;
        return 0;
    }
    if (buf[4] != own_addr) {
        stats.bad_addr++;
        return 0;
    }

    // Копируем только значимые байты. Буфер out принадлежит вызывающему коду.
    memcpy(out->data, buf, total);
    out->size = total;
    out->received_at = byte.time_ms;
    stats.good++;
    return 1;
}

#ifdef T43_RX_TEST
// Подаёт непрерывный фрагмент с отметками времени через 1 мс.
static int feed(const unsigned char *data, unsigned int size, unsigned int start, Frame *out)
{
    int good = 0;
    for (unsigned int i = 0; i < size; i++) {
        good += Frame_Push((RxByte){start + i, data[i], 0}, out);
    }
    return good;
}

// Проверяет эталон, порядок проверок, тайм-аут, потерю и максимальную длину.
int Frame_SelfTest(void)
{
    const unsigned char valid[] = {0xAC, 0x53, 4, 0, 1, 4, 0xAB};
    const unsigned char foreign[] = {0xAC, 0x53, 4, 0, 0x63, 4, 0x60};
    Frame out;

    // Эталон CRC и два правильных кадра подряд после шума и повторного AC.
    Frame_Init(1);
    if (crc8((const unsigned char *)"123456789", 9) != 0xA1) return 1;
    const unsigned char noise[] = {0, 0xAC, 0xAC};
    if (feed(noise, sizeof noise, 0, &out)) return 2;
    if (feed(valid, sizeof valid, 3, &out) != 1 ||
        feed(valid, sizeof valid, 10, &out) != 1 ||
        out.size != 7 || out.received_at != 16 || memcmp(out.data, valid, 7)) return 3;

    // Чужой адрес с правильной CRC и переполнение счётчика ошибок CRC.
    unsigned char bad[7];
    memcpy(bad, foreign, 7);
    bad[6] ^= 1U;
    if (feed(foreign, 7, 17, &out) || stats.bad_addr != 1) return 4;
    for (unsigned int i = 0; i < 257; i++) {
        if (feed(bad, 7, 24 + i * 7U, &out)) return 5;
    }
    if (stats.rx_err != 1 || stats.bad_addr != 1) return 6;

    // Разрывы ровно 20 и более 20 мс, включая переход тика через ноль.
    Frame_Init(1);
    feed(valid, 3, (unsigned int)-3, &out);
    if (feed(valid + 3, 4, 19, &out) != 1) return 7;
    feed(valid, 3, 30, &out);
    if (feed(valid + 3, 4, 53, &out) || stats.timeouts != 1) return 8;
    feed(valid, 2, 60, &out);
    Frame_Idle(82);
    if (stats.timeouts != 2) return 9;

    // Потеря внутри кадра и неверные пределы LEN.
    feed(valid, 3, 90, &out);
    Frame_Push((RxByte){93, 0, 1}, &out);
    if (feed(valid + 4, 3, 94, &out) || stats.losses != 1) return 10;
    const unsigned char lengths[] = {0xAC, 0x53, 3, 0xAC, 0x53, 254, 0xAC, 0x53, 255};
    if (feed(lengths, sizeof lengths, 100, &out) || stats.bad_len != 3) return 11;

    // Максимальный кадр с синхрословом внутри данных.
    unsigned char big[FRAME_MAX] = {0xAC, 0x53, 253, 0, 1, 4, 0xAC, 0x53};
    big[255] = crc8(big + 2, 253);
    if (feed(big, sizeof big, 120, &out) != 1 || out.size != FRAME_MAX ||
        memcmp(out.data, big, FRAME_MAX)) return 12;
    return feed(valid, 7, 376, &out) == 1 ? 0 : 13;
}
#endif
