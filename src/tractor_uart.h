#ifndef TRACTOR_UART_H
#define TRACTOR_UART_H

#include "frame_rx.h"
#include <stdbool.h>

/* Apply a complete, validated T43 frame to the existing tractor command API. */
bool TractorUart_ApplyFrame(const Frame *frame);

#endif
