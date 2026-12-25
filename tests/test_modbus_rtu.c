/* SPDX-License-Identifier: MIT */
#include "modbus_rtu.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL line %d: %s\n", __LINE__, #cond); \
        failures++; \
    } \
} while (0)

static void add_crc(uint8_t *f, size_t n)
{
    uint16_t c = mb_crc16(f, n);
    f[n] = (uint8_t)(c & 0xFFu);
    f[n + 1] = (uint8_t)(c >> 8);
}

int main(void)
{
    uint8_t req[MB_READ_REQUEST_LEN];
    uint16_t regs[MB_MAX_READ_REGS] = {0};
    uint8_t exc = 0;

    /* Published check value for CRC-16/MODBUS */
    CHECK(mb_crc16((const uint8_t *)"123456789", 9) == 0x4B37u);

    /* Well-known frame: slave 1, holding registers 0 to 9 */
    const uint8_t want[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x0A, 0xC5, 0xCD};
    CHECK(mb_build_read(1, MB_READ_HOLDING, 0, 10, req) == MB_OK);
    CHECK(memcmp(req, want, sizeof want) == 0);

    /* Rejected arguments */
    CHECK(mb_build_read(0, MB_READ_HOLDING, 0, 1, req) == MB_ERR_ARG);
    CHECK(mb_build_read(248, MB_READ_HOLDING, 0, 1, req) == MB_ERR_ARG);
    CHECK(mb_build_read(1, 0x06, 0, 1, req) == MB_ERR_ARG);
    CHECK(mb_build_read(1, MB_READ_INPUT, 0, 0, req) == MB_ERR_ARG);
    CHECK(mb_build_read(1, MB_READ_INPUT, 0, 126, req) == MB_ERR_ARG);
    CHECK(mb_build_read(1, MB_READ_INPUT, 0xFFFF, 2, req) == MB_ERR_ARG);
    CHECK(mb_build_read(1, MB_READ_INPUT, 0xFFFF, 1, req) == MB_OK);

    /* Good reply */
    uint8_t rep[9] = {0x01, 0x03, 0x04, 0x12, 0x34, 0xAB, 0xCD};
    add_crc(rep, 7);
    CHECK(mb_parse_read(rep, 9, 1, 3, 2, regs, &exc) == MB_OK);
    CHECK(regs[0] == 0x1234u && regs[1] == 0xABCDu);

    /* Wrong slave, function, count and length */
    CHECK(mb_parse_read(rep, 9, 2, 3, 2, regs, &exc) == MB_ERR_ADDRESS);
    CHECK(mb_parse_read(rep, 9, 1, 4, 2, regs, &exc) == MB_ERR_FUNCTION);
    CHECK(mb_parse_read(rep, 9, 1, 3, 1, regs, &exc) == MB_ERR_LENGTH);
    CHECK(mb_parse_read(rep, 4, 1, 3, 2, regs, &exc) == MB_ERR_LENGTH);

    /* Every single-bit error must be caught */
    for (int bit = 0; bit < 9 * 8; bit++) {
        uint8_t bad[9];
        memcpy(bad, rep, 9);
        bad[bit / 8] ^= (uint8_t)(1u << (bit % 8));
        CHECK(mb_parse_read(bad, 9, 1, 3, 2, regs, &exc) == MB_ERR_CRC);
    }

    /* Exception reply: illegal data address */
    uint8_t ex[5] = {0x01, 0x83, 0x02};
    add_crc(ex, 3);
    CHECK(mb_parse_read(ex, 5, 1, 3, 2, regs, &exc) == MB_ERR_EXCEPTION);
    CHECK(exc == 0x02);
    CHECK(mb_parse_read(ex, 5, 1, 3, 2, regs, NULL) == MB_ERR_EXCEPTION);

    /* Largest allowed read */
    uint8_t big[MB_READ_REPLY_LEN(MB_MAX_READ_REGS)] = {0x01, 0x04, 250};
    big[251] = 0xBE;
    big[252] = 0xEF;
    add_crc(big, 253);
    CHECK(mb_parse_read(big, sizeof big, 1, 4, 125, regs, NULL) == MB_OK);
    CHECK(regs[124] == 0xBEEFu);

    if (failures == 0) {
        puts("All tests passed");
    }
    return failures != 0;
}
