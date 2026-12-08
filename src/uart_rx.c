#include "uart_rx.h"
#include <limits.h>

_Static_assert(CHAR_BIT == 8 && UINT_MAX == 0xffffffffU, "8-bit byte and 32-bit unsigned int required");

// Одна ячейка остаётся пустой, чтобы отличить полное кольцо от пустого.
enum { RING_SIZE = 512 };
static RxByte ring[RING_SIZE];
static volatile unsigned int zapis, chtenie;
static unsigned char loss_pending;
static volatile RxStats stats;

// HAL пишет очередной байт по постоянному адресу.
static UART_HandleTypeDef *uart;
static unsigned char input_byte;
static volatile int retry;

// Переносит индекс с последней ячейки на начало массива.
static unsigned int next_index(unsigned int index)
{
    return (index + 1) % RING_SIZE;
}

// Сбрасывает состояние перед первым запуском приёмника или автономного теста.
static void reset_ring(void)
{
    zapis = 0;
    chtenie = 0;
    loss_pending = 0;
    stats = (RxStats){0};
}

// Сохраняет байт и время. В рабочей прошивке сюда пишет только обработчик UART.
static void put_byte(unsigned char data, unsigned int time_ms)
{
    unsigned int next = next_index(zapis);

    // При заполнении сохраняем прежние данные и отмечаем разрыв для следующей успешной записи.
    if (next == chtenie) {
        stats.full_drops++;
        loss_pending = 1;
        return;
    }

    // Сначала заполняем ячейку, затем публикуем новый индекс записи.
    ring[zapis] = (RxByte){time_ms, data, loss_pending};
    loss_pending = 0;
    __DMB();
    zapis = next;
}

// Извлекает один элемент. Вызывающая сторона передаёт адрес своей переменной.
int Rx_Read(RxByte *out)
{
    unsigned int mask = __get_PRIMASK();
    __disable_irq();

    // При пустом кольце восстанавливаем предыдущее состояние прерываний.
    if (chtenie == zapis) {
        __set_PRIMASK(mask);
        return 0;
    }

    // После копирования освобождаем ячейку для следующих байтов.
    *out = ring[chtenie];
    chtenie = next_index(chtenie);
    __set_PRIMASK(mask);
    return 1;
}

// Копирует статистику между двумя прерываниями.
RxStats Rx_GetStats(void)
{
    unsigned int mask = __get_PRIMASK();
    __disable_irq();
    RxStats result = stats;
    __set_PRIMASK(mask);
    return result;
}

// Запрашивает у HAL один байт. Вызывается из прерывания или при закрытых прерываниях.
static void arm_rx(void)
{
    retry = HAL_UART_Receive_IT(uart, &input_byte, 1) != HAL_OK;

    // Ошибка запуска означает возможный пропуск до следующего успешного приёма.
    if (retry) {
        stats.arm_errors++;
        loss_pending = 1;
    }
}

// Запускает приём на инициализированном порту, которым владеет этот модуль.
void Rx_Start(UART_HandleTypeDef *port)
{
    unsigned int mask = __get_PRIMASK();
    __disable_irq();
    uart = port;
    reset_ring();
    arm_rx();
    __set_PRIMASK(mask);
}

// Возобновляет приём из основного цикла после отказа HAL.
void Rx_Service(void)
{
    // В обычном режиме приём уже включён в обработчике предыдущего байта.
    if (!retry) {
        return;
    }

    // Проверяем флаг повторно после запрета прерываний.
    unsigned int mask = __get_PRIMASK();
    __disable_irq();
    if (retry) {
        HAL_UART_AbortReceive(uart);
        __HAL_UART_CLEAR_OREFLAG(uart);
        arm_rx();
    }
    __set_PRIMASK(mask);
}

// Обрабатывает завершение однобайтового приёма.
void Rx_OnByte(UART_HandleTypeDef *port)
{
    // Чужой порт обслуживает его владелец. Ошибочный байт обработает ветка ошибки HAL.
    if (port != uart || port->ErrorCode != HAL_UART_ERROR_NONE) {
        return;
    }

    // Отмечаем время в прерывании, затем сразу заказываем следующий байт.
    put_byte(input_byte, HAL_GetTick());
    arm_rx();
}

// Завершает ошибочный приём и включает следующий на том же порту.
void Rx_OnError(UART_HandleTypeDef *port)
{
    // Обрабатываем только выбранный USART.
    if (port != uart) {
        return;
    }

    // Граница потери попадёт на первый байт после восстановления.
    stats.uart_errors++;
    loss_pending = 1;
    HAL_UART_AbortReceive(port);
    __HAL_UART_CLEAR_OREFLAG(port);
    arm_rx();
}

#ifdef T43_RX_TEST
// Проверяет пустой буфер, переполнение, порядок чтения и переход через конец кольца.
int Rx_SelfTest(void)
{
    RxByte b;
    reset_ring();

    // Шаг 1. Пустое кольцо не выдаёт байтов.
    if (Rx_Read(&b)) {
        return 1;
    }

    // Шаг 2. Заполняем все 511 мест и пытаемся добавить ещё два байта.
    for (unsigned int i = 0; i < RING_SIZE - 1; i++) {
        put_byte((unsigned char)i, i);
    }
    put_byte(0xAA, 600);
    put_byte(0xBB, 601);
    if (stats.full_drops != 2) {
        return 2;
    }

    // Шаг 3. Освобождаем две ячейки и записываем в конец и начало массива.
    for (unsigned int i = 0; i < 2; i++) {
        if (!Rx_Read(&b) || b.data != i || b.time_ms != i || b.loss_before) {
            return 3;
        }
    }
    put_byte(0xAC, 602);
    put_byte(0x53, 623);

    // Шаг 4. Все старые элементы должны сохраниться в прежнем порядке.
    for (unsigned int i = 2; i < RING_SIZE - 1; i++) {
        if (!Rx_Read(&b) || b.data != (unsigned char)i || b.time_ms != i || b.loss_before) {
            return 4;
        }
    }

    // Шаг 5. Только первый байт после потерь имеет метку разрыва.
    if (!Rx_Read(&b) || b.data != 0xAC || b.time_ms != 602 || !b.loss_before) {
        return 5;
    }
    if (!Rx_Read(&b) || b.data != 0x53 || b.time_ms != 623 || b.loss_before) {
        return 6;
    }
    return Rx_Read(&b) ? 7 : 0;
}
#endif
