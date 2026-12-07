# avr-drivers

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
