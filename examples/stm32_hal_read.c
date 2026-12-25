/*
 * Example: read registers over RS-485 with the STM32 HAL.
 * Change the UART handle, DE pin and HAL header to suit your board.
 *
 * SPDX-License-Identifier: MIT
 */
#include "modbus_rtu.h"
#include "stm32f1xx_hal.h"

extern UART_HandleTypeDef huart1;

#define DE_PORT          GPIOA
#define DE_PIN           GPIO_PIN_8
#define REPLY_TIMEOUT_MS 300u

/* Returns HAL_OK when a reply arrived; *result then holds the Modbus status. */
HAL_StatusTypeDef modbus_read(uint8_t slave, uint8_t function,
                              uint16_t start, uint16_t count,
                              uint16_t *regs, mb_status_t *result)
{
    uint8_t tx[MB_READ_REQUEST_LEN];
    static uint8_t rx[MB_READ_REPLY_LEN(MB_MAX_READ_REGS)];
    uint16_t received = 0;

    *result = mb_build_read(slave, function, start, count, tx);
    if (*result != MB_OK) {
        return HAL_ERROR;
    }

    HAL_GPIO_WritePin(DE_PORT, DE_PIN, GPIO_PIN_SET);
    HAL_StatusTypeDef st = HAL_UART_Transmit(&huart1, tx, sizeof tx, 100);
    /* HAL_UART_Transmit waits for the last stop bit, so DE can drop here. */
    HAL_GPIO_WritePin(DE_PORT, DE_PIN, GPIO_PIN_RESET);
    if (st != HAL_OK) {
        return st;
    }

    /* Ends on a full buffer or an idle line, so short exception replies work. */
    __HAL_UART_FLUSH_DRREGISTER(&huart1);
    st = HAL_UARTEx_ReceiveToIdle(&huart1, rx, sizeof rx, &received,
                                  REPLY_TIMEOUT_MS);
    if (st != HAL_OK) {
        return st;
    }

    *result = mb_parse_read(rx, received, slave, function, count, regs, NULL);
    return HAL_OK;
}
