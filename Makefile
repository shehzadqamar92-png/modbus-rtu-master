CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -Wpedantic -Wconversion -O2

.PHONY: test clean

test: test_modbus_rtu
	./test_modbus_rtu

test_modbus_rtu: tests/test_modbus_rtu.c src/modbus_rtu.c src/modbus_rtu.h
	$(CC) $(CFLAGS) -Isrc tests/test_modbus_rtu.c src/modbus_rtu.c -o $@

clean:
	rm -f test_modbus_rtu
