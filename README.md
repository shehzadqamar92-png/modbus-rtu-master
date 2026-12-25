# Modbus RTU master

A small C library that builds Modbus RTU read requests and checks the replies. It has no hardware code and uses no dynamic memory, so it can run on STM32, ESP32 or any other microcontroller.

This is general example code. It is not taken from any product.

## Features

- Function codes 0x03 (holding registers) and 0x04 (input registers)
- Checks CRC, slave address, function code and length
- Reports exception codes returned by the slave
- Host tests that run on a PC

## Files

| File | Purpose |
|---|---|
| `src/modbus_rtu.c`, `src/modbus_rtu.h` | The library |
| `examples/stm32_hal_read.c` | RS-485 example for the STM32 HAL |
| `tests/test_modbus_rtu.c` | Tests for a PC |

## Use

```c
uint8_t request[MB_READ_REQUEST_LEN];
uint16_t regs[2];

mb_build_read(1, MB_READ_HOLDING, 0, 2, request);
/* send request, receive reply into frame, length in len */
mb_status_t status = mb_parse_read(frame, len, 1, MB_READ_HOLDING, 2, regs, NULL);
```

## Run the tests

```
make test
```

## Limits

- Read functions only; writing registers is not included
- The caller handles UART timing, retries and the RS-485 direction pin
- The library is tested on a PC. The STM32 example has not been tested on hardware

## License

MIT. See `LICENSE`.
