# avr-drivers

<<<<<<< HEAD
## Overview

Register-level drivers for the ATmega328P (Arduino Nano, 16 MHz), written in C with no Arduino framework. Each driver lives in its own folder and is shared by every project, so a fix made here reaches all of them.

---

## Drivers

| Driver | What it does | Main functions |
|---|---|---|
| `uart` | USART0 serial, 8N1, polling | `uartInit`, `uartSendChar`, `uartReceiveChar`, `uartSendString`, `uartSendHex`, `uartSendHex16` |
| `i2c` | TWI master at 100 kHz, every step returns its `TWSR` status | `i2cInit`, `i2cStart`, `i2cRepeatedStart`, `i2cSendAddress`, `i2cWriteByte`, `i2cReadAck`, `i2cReadNack`, `i2cStop`, `i2cTransmit`, `mpuReadRegister` |
| `ssd1306` | 128×64 OLED over I2C (needs `i2c`) | `ssd1306_init`, `ssd1306_set_column_range`, `ssd1306_set_page_range`, `ssd1306_fill`, `ssd1306_status_string` |
| `pid` | PID controller for a fixed 10 ms tick | `pidUpdate`, `pidReset` |

---

## Using a Driver in a Project

Projects point their Makefile at this folder and list the drivers they need. Each name in `USE` adds `-I<driver folder>` and compiles `<driver>/<driver>.c`.

```makefile
DRIVERS = ../../avr-drivers      # relative to the project's Makefile
USE     = uart pid               # e.g. uart i2c ssd1306 pid

INC     = $(foreach d,$(USE),-I$(DRIVERS)/$(d))
DRV_SRC = $(foreach d,$(USE),$(DRIVERS)/$(d)/$(d).c)

CFLAGS  = -mmcu=atmega328p -DF_CPU=16000000UL -Os -Wall $(INC)
LDLIBS  = -lm                    # needed for pid (software float)

SRC     = src/main.c $(DRV_SRC)
```

Then `#include "uart.h"`, `#include "pid.h"`, and so on.

---

## UART

* Baud rate from `UART_BAUD` (default 9600). Override with `-DUART_BAUD=19200UL` in `CFLAGS`; check the UBRR error stays under about 2% first.
* `uartSendHex16()` prints a 16-bit value as 4 hex digits by sending the high byte, then the low byte. Negative `int16_t` values appear in two's complement (−20 prints `FFEC`).

---

## I2C

* `i2cInit()` sets `TWBR = 72` for 100 kHz at 16 MHz.
* Status codes such as `I2C_START`, `I2C_SLA_W_ACK` and `I2C_DATA_ACK` are named in `i2c.h` (already masked with `0xF8`).
* `mpuReadRegister(reg)` performs a full write-then-repeated-START read from the MPU6050 at 0x68.

---

## SSD1306

* Default write address `SSD1306_ADDR_W` = `0x78` (0x3C shifted left, R/W = 0).
* Functions return `ssd1306_status_t`; `ssd1306_status_string()` turns a failure into readable text for UART.

---

## PID

`pidUpdate(error)` must be called once per 10 ms tick (for example from a Timer1 CTC interrupt flag). It returns the correction as an `int16_t`; clamp it to the motor limit before writing a PWM register.

| Setting | Value | Meaning |
|---|---|---|
| `KP` | 5.0 | proportional gain |
| `KI` | 8.0 | integral gain |
| `KD` | 0.1 | derivative gain |
| `DT` | 0.01 s | tick period, must match the real tick |
| `I_MAX` | 40 | anti-windup limit on the I term |
| `ALPHA` | 0.2 | low-pass filter on the derivative (1 = no filtering) |

* **Anti-windup:** the integral is clamped to `±I_MAX / KI`, so the I term never exceeds `I_MAX`.
* **Derivative filter:** `rateFiltered += ALPHA × (rate − rateFiltered)` reduces sensor-noise spikes in the D term.
* **Derivative-kick protection:** on the first call after `pidReset()`, the previous error is set to the current error, so D starts at 0.
* **`pidReset()`** clears the integral and the filter. Call it at start and whenever the line is lost.
* Floats are computed in software (no FPU on the ATmega328P); one update takes a small fraction of a 10 ms tick.
* The driver uses no registers, so it also builds with plain `gcc` on a PC for host testing.

Verified results:

| Test | Expected | Result |
|---|---|---|
| PD only (`KI = 0`, `ALPHA = 1`), errors 10, 8, 7, 7 | `0032 0014 0019 0023` | matched on the Nano |
| Constant error 3 mm for 600 ticks (6 s) | 55 (`0037`): P 15 + I clamped at 40, D 0 | matched on the Nano (PI version) and in a host test of this driver |

---

## Requirements

* `avr-gcc`, `avr-libc`, `avrdude`
* GNU Make

---

## Structure

```
avr-drivers/
├── uart/      uart.c, uart.h
├── i2c/       i2c.c, i2c.h
├── ssd1306/   ssd1306.c, ssd1306.h
├── pid/       pid.c, pid.h
└── README.md
```
=======
Reusable bare-metal C drivers for the ATmega328P, written at register level with no Arduino framework. Each driver was first built and tested in a [microprocessor_101](https://github.com/wolf-3000/microprocessor_101) project, then cleaned up and moved here so later projects (including the line-follower robot in [flagship](https://github.com/wolf-3000/flagship)) can share one copy.

## Drivers

| Driver | What it does | Defaults |
|---|---|---|
| [`uart/`](uart) | Polled USART0: send/receive a char, send a string, send a byte or 16-bit value as hex | 9600 baud, 8N1 (override with `-DUART_BAUD=...`) |
| [`i2c/`](i2c) | Polled TWI master: START, repeated START, address, write, read with ACK/NACK, STOP; status-code checking and a timeout on every wait | 100 kHz SCL (override with `-DI2C_SCL_HZ=...`) |
| [`ssd1306/`](ssd1306) | SSD1306 OLED over I2C: init sequence, column/page addressing, fill; named error codes with `ssd1306_status_string()` | Address passed in (`SSD1306_ADDR_W` = 0x3C shifted, 0x78) |

### uart

```c
void uartInit(void);
void uartSendChar(char c);
char uartReceiveChar(void);
void uartSendString(const char *str);
void uartSendHex(uint8_t value);    // two uppercase hex digits, no prefix
void uartSendHex16(uint16_t value); // four hex digits
```

Baud register: `UBRR = F_CPU / (16 × BAUD) − 1` (normal speed mode).

### i2c

```c
void    i2cInit(void);
uint8_t i2cStart(void);
uint8_t i2cRepeatedStart(void);
uint8_t i2cSendAddress(uint8_t address);
uint8_t i2cWriteByte(uint8_t data);
uint8_t i2cReadAck(void);
uint8_t i2cReadNack(void);
void    i2cStop(void);
uint8_t i2cTransmit(uint8_t address, uint8_t data); // full single-byte write
```

Functions return the masked `TWSR` status code (`I2C_START`, `I2C_SLA_W_ACK`, ...). `I2C_TIMEOUT` (0xFF) means `TWINT` never set, which can't collide with a real status since those are all multiples of 8.

Bit rate: `SCL = F_CPU / (16 + 2 × TWBR)` with prescaler 1, so 16 MHz and 100 kHz give `TWBR = 72`.

### ssd1306

```c
ssd1306_status_t ssd1306_init(uint8_t address);
ssd1306_status_t ssd1306_set_column_range(uint8_t start, uint8_t end, uint8_t address);
ssd1306_status_t ssd1306_set_page_range(uint8_t start, uint8_t end, uint8_t address);
ssd1306_status_t ssd1306_fill(uint8_t pattern, uint8_t address);
const char      *ssd1306_status_string(ssd1306_status_t status);
```

Depends on `i2c/`.

## Using them in a project

`F_CPU` must be defined on the compiler command line (the drivers stop the build with an `#error` otherwise). Copy the drivers you need into the project's `lib/` folder and add them to the Makefile:

```make
CFLAGS = -mmcu=atmega328p -DF_CPU=16000000UL -Os -Wall -Ilib
SRC    = src/main.c lib/uart.c lib/i2c.c lib/ssd1306.c
```

## Status

| Driver | First built and tested in |
|---|---|
| uart | [adc-polling-driver](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/adc-polling-driver), [mpu6050-whoami-i2c-read](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/mpu6050-whoami-i2c-read) |
| i2c | [mpu6050-whoami-i2c-read](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/mpu6050-whoami-i2c-read), [ssd1306-oled-char-render](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/ssd1306-oled-char-render) |
| ssd1306 | [ssd1306-oled-char-render](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/ssd1306-oled-char-render) |

The versions here are cleaned-up rewrites of those projects' `lib/` copies (named error codes, timeouts), so they can differ slightly from what is in each project folder.

**Next:** a motor driver (`motor.c` / `motor.h`) from the TB6612FNG [motors](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/motors) project, for the line-follower.
>>>>>>> aa13be6fee71315ae7d867fe8307ab6d22cd04be
