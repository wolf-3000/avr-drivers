# avr-drivers

Reusable bare-metal C drivers for the ATmega328P, written at register level with no Arduino framework. Each driver was first built and tested in a [microprocessor_101](https://github.com/wolf-3000/microprocessor_101) project, then cleaned up and moved here so later projects (including the line-follower robot in [flagship](https://github.com/wolf-3000/flagship)) can share one copy.

## Drivers

| Driver | What it does | Defaults |
|---|---|---|
| [`uart/`](uart) | Polled USART0: send/receive a char, send a string, send a byte or 16-bit value as hex | 9600 baud, 8N1 (override with `-DUART_BAUD=...`) |
| [`i2c/`](i2c) | Polled TWI master: START, repeated START, address, write, read with ACK/NACK, STOP; status-code checking and a timeout on every wait | 100 kHz SCL (override with `-DI2C_SCL_HZ=...`) |
| [`ssd1306/`](ssd1306) | SSD1306 OLED over I2C: init sequence, column/page addressing, fill; named error codes with `ssd1306_status_string()` | Address passed in (`SSD1306_ADDR_W` = 0x3C shifted, 0x78) |
| [`pid/`](pid) | PID controller with anti-windup, a filtered derivative and derivative-kick protection; uses no registers | 10 ms tick, Kp 5, Ki 8, Kd 0.1 |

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

### pid

```c
int16_t pidUpdate(float error); // call once per tick, returns the correction
void    pidReset(void);         // clear the integral and filter; call at start and when the line is lost
```

| Setting | Value | Meaning |
|---|---|---|
| `KP` | 5.0 | proportional gain |
| `KI` | 8.0 | integral gain |
| `KD` | 0.1 | derivative gain |
| `DT` | 0.01 s | tick period, must match the real tick (e.g. Timer1 CTC) |
| `I_MAX` | 40 | anti-windup limit on the I term |
| `ALPHA` | 0.2 | derivative low-pass filter strength (1 = no filtering) |

* **Anti-windup:** the integral is clamped to `±I_MAX / KI`, so the I term never exceeds `I_MAX`.
* **Filtered D:** `rateFiltered += ALPHA × (rate − rateFiltered)` keeps sensor noise from spiking the D term.
* **Derivative-kick protection:** on the first call after `pidReset()`, the previous error is set to the current one, so D starts at 0.
* Clamp the returned correction to the motor limit before writing a PWM register.
* Floats run in software (no FPU on the ATmega328P), so link with `-lm`. One update takes a small fraction of a 10 ms tick.
* No register access, so it also builds with plain `gcc` on a PC for host testing.

## Using them in a project

`F_CPU` must be defined on the compiler command line (the drivers stop the build with an `#error` otherwise). Point the project's Makefile at this folder and list the drivers it needs; each name in `USE` adds `-I<driver>` and compiles `<driver>/<driver>.c`:

```make
DRIVERS = ../../avr-drivers          # relative to the project's Makefile
USE     = uart pid                   # e.g. uart i2c ssd1306 pid

INC     = $(foreach d,$(USE),-I$(DRIVERS)/$(d))
DRV_SRC = $(foreach d,$(USE),$(DRIVERS)/$(d)/$(d).c)

CFLAGS  = -mmcu=atmega328p -DF_CPU=16000000UL -Os -Wall $(INC)
LDLIBS  = -lm                        # needed for pid
SRC     = src/main.c $(DRV_SRC)
```

## Status

| Driver | First built and tested in |
|---|---|
| uart | [adc-polling-driver](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/adc-polling-driver), [mpu6050-whoami-i2c-read](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/mpu6050-whoami-i2c-read) |
| i2c | [mpu6050-whoami-i2c-read](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/mpu6050-whoami-i2c-read), [ssd1306-oled-char-render](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/ssd1306-oled-char-render) |
| ssd1306 | [ssd1306-oled-char-render](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/ssd1306-oled-char-render) |
| pid | Standalone PID test on the Nano: PD outputs for errors 10, 8, 7, 7 matched the hand calculation (`0032 0014 0019 0023`), and a constant 3 mm error for 6 s gives 55 (`0037`), P 15 + I clamped at 40 (PI version on the Nano, same in a host test of this driver) |

The versions here are cleaned-up rewrites of those projects' `lib/` copies (named error codes, timeouts), so they can differ slightly from what is in each project folder.

**Next:** a motor driver (`motor.c` / `motor.h`) from the TB6612FNG [motors](https://github.com/wolf-3000/microprocessor_101/tree/main/arduino/register_level/motors) project, for the line-follower.
