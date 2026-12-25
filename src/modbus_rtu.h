/*
 * Small Modbus RTU master: builds read requests and checks the replies.
 * No hardware access and no dynamic memory, so it runs on any MCU.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MB_READ_HOLDING     0x03u
#define MB_READ_INPUT       0x04u
#define MB_MAX_READ_REGS    125u
#define MB_READ_REQUEST_LEN 8u

/* Length of a normal reply to a read of n registers. */
#define MB_READ_REPLY_LEN(n) (5u + 2u * (size_t)(n))

typedef enum {
    MB_OK = 0,
    MB_ERR_ARG,        /* invalid argument */
    MB_ERR_LENGTH,     /* reply too short, too long or wrong byte count */
    MB_ERR_CRC,        /* checksum does not match */
    MB_ERR_ADDRESS,    /* reply came from another slave */
    MB_ERR_FUNCTION,   /* reply is for another function code */
    MB_ERR_EXCEPTION   /* slave returned an exception code */
} mb_status_t;

/* CRC-16/MODBUS. Sent low byte first. */
uint16_t mb_crc16(const uint8_t *data, size_t len);

/* Builds an 8-byte read request in out. Slave must be 1 to 247. */
mb_status_t mb_build_read(uint8_t slave, uint8_t function,
                          uint16_t start, uint16_t count,
                          uint8_t out[MB_READ_REQUEST_LEN]);

/*
 * Checks a reply and copies count registers to regs.
 * On MB_ERR_EXCEPTION the slave's code is stored in *exception,
 * which may be NULL if it is not needed.
 */
mb_status_t mb_parse_read(const uint8_t *frame, size_t len,
                          uint8_t slave, uint8_t function,
                          uint16_t count, uint16_t *regs,
                          uint8_t *exception);

#ifdef __cplusplus
}
#endif

#endif
