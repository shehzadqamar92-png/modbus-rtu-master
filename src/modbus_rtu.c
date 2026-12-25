/* SPDX-License-Identifier: MIT */
#include "modbus_rtu.h"

uint16_t mb_crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;

    while (len--) {
        crc ^= *data++;
        for (int bit = 0; bit < 8; bit++) {
            if (crc & 1u) {
                crc = (uint16_t)((crc >> 1) ^ 0xA001u);
            } else {
                crc = (uint16_t)(crc >> 1);
            }
        }
    }
    return crc;
}

static int read_args_ok(uint8_t slave, uint8_t function, uint16_t count)
{
    return slave >= 1u && slave <= 247u &&
           (function == MB_READ_HOLDING || function == MB_READ_INPUT) &&
           count >= 1u && count <= MB_MAX_READ_REGS;
}

mb_status_t mb_build_read(uint8_t slave, uint8_t function,
                          uint16_t start, uint16_t count,
                          uint8_t out[MB_READ_REQUEST_LEN])
{
    if (out == NULL || !read_args_ok(slave, function, count) ||
        (uint32_t)start + count > 0x10000u) {
        return MB_ERR_ARG;
    }

    out[0] = slave;
    out[1] = function;
    out[2] = (uint8_t)(start >> 8);
    out[3] = (uint8_t)(start & 0xFFu);
    out[4] = (uint8_t)(count >> 8);
    out[5] = (uint8_t)(count & 0xFFu);

    uint16_t crc = mb_crc16(out, 6);
    out[6] = (uint8_t)(crc & 0xFFu);
    out[7] = (uint8_t)(crc >> 8);
    return MB_OK;
}

mb_status_t mb_parse_read(const uint8_t *frame, size_t len,
                          uint8_t slave, uint8_t function,
                          uint16_t count, uint16_t *regs,
                          uint8_t *exception)
{
    if (frame == NULL || regs == NULL ||
        !read_args_ok(slave, function, count)) {
        return MB_ERR_ARG;
    }
    if (len < 5u) {
        return MB_ERR_LENGTH;
    }

    uint16_t received = (uint16_t)(frame[len - 2] |
                                   ((uint16_t)frame[len - 1] << 8));
    if (mb_crc16(frame, len - 2) != received) {
        return MB_ERR_CRC;
    }
    if (frame[0] != slave) {
        return MB_ERR_ADDRESS;
    }
    if (frame[1] == (uint8_t)(function | 0x80u)) {
        if (len != 5u) {
            return MB_ERR_LENGTH;
        }
        if (exception != NULL) {
            *exception = frame[2];
        }
        return MB_ERR_EXCEPTION;
    }
    if (frame[1] != function) {
        return MB_ERR_FUNCTION;
    }
    if (len != MB_READ_REPLY_LEN(count) || frame[2] != 2u * count) {
        return MB_ERR_LENGTH;
    }

    for (uint16_t i = 0; i < count; i++) {
        regs[i] = (uint16_t)(((uint16_t)frame[3u + 2u * i] << 8) |
                             frame[4u + 2u * i]);
    }
    return MB_OK;
}
