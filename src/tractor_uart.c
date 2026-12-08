#include "tractor_uart.h"
#include "tractor_top.h"

enum {
    T43_ADDR = 0x63,
    T43_SET_SPEED = 0x01,
    T43_SET_SPEED_ANGLE = 0x03,
    T43_SET_SPEED_ANGLE_TEL = 0x07,
    T43_BOOM = 0x05,
    T43_BUCKET = 0x06,
    T43_STOP = 0x08,
    T43_BOOM_BUCKET = 0x09
};

static bool frame_has_parameters(const Frame *frame, unsigned char count)
{
    return frame->data[2] == (unsigned char)(4U + count) &&
           frame->size == (unsigned int)frame->data[2] + 3U;
}

static bool decode_motion(unsigned char raw, TractorCommand forward,
                          TractorCommand reverse, TractorCommand stop)
{
    int value;

    if (raw == 0x80U) return false; /* -128 is reserved by the T43 protocol. */
    value = raw <= 127U ? (int)raw : (int)raw - 256;

    Tractor_OnUartCommand(value > 0 ? forward : value < 0 ? reverse : stop);
    Tractor_Process();
    Tractor_Process();
    return true;
}

bool TractorUart_ApplyFrame(const Frame *frame)
{
    if (frame == NULL || frame->size < 7U || frame->data[0] != 0xACU ||
        frame->data[1] != 0x53U || frame->data[4] != T43_ADDR ||
        frame->size != (unsigned int)frame->data[2] + 3U) {
        return false;
    }

    switch (frame->data[5]) {
        case T43_SET_SPEED:
            return frame_has_parameters(frame, 1U) &&
                   decode_motion(frame->data[6], TRACTOR_CMD_DRIVE_FORWARD,
                                 TRACTOR_CMD_DRIVE_REVERSE, TRACTOR_CMD_DRIVE_STOP);

        case T43_SET_SPEED_ANGLE:
        case T43_SET_SPEED_ANGLE_TEL:
            /* Steering/telemetry are outside the current motor-only task. */
            return frame_has_parameters(frame, 2U) &&
                   decode_motion(frame->data[6], TRACTOR_CMD_DRIVE_FORWARD,
                                 TRACTOR_CMD_DRIVE_REVERSE, TRACTOR_CMD_DRIVE_STOP);

        case T43_BOOM:
            return frame_has_parameters(frame, 1U) &&
                   decode_motion(frame->data[6], TRACTOR_CMD_BOOM_UP,
                                 TRACTOR_CMD_BOOM_DOWN, TRACTOR_CMD_BOOM_STOP);

        case T43_BUCKET:
            return frame_has_parameters(frame, 1U) &&
                   decode_motion(frame->data[6], TRACTOR_CMD_BUCKET_UP,
                                 TRACTOR_CMD_BUCKET_DOWN, TRACTOR_CMD_BUCKET_STOP);

        case T43_STOP:
            if (!frame_has_parameters(frame, 0U)) return false;
            Tractor_OnUartCommand(TRACTOR_CMD_STOP_ALL);
            Tractor_Process();
            Tractor_Process();
            return true;

        case T43_BOOM_BUCKET:
            if (!frame_has_parameters(frame, 2U)) return false;
            if (!decode_motion(frame->data[6], TRACTOR_CMD_BOOM_UP,
                               TRACTOR_CMD_BOOM_DOWN, TRACTOR_CMD_BOOM_STOP)) return false;
            return decode_motion(frame->data[7], TRACTOR_CMD_BUCKET_UP,
                                 TRACTOR_CMD_BUCKET_DOWN, TRACTOR_CMD_BUCKET_STOP);

        default:
            return false;
    }
}
