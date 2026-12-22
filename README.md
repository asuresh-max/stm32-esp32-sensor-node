# STM32 + ESP32 Sensor Node

An STM32 reads its built-in temperature sensor 10 times a second, counts presses of the
Nucleo's user button, and sends both to an ESP32 over SPI. It also shows the readings on an
I2C LCD. The ESP32 checks each packet and serves a live web page over WiFi.

The STM32 code doesn't use HAL. All the drivers (GPIO, UART, SysTick, timer, ADC, I2C, SPI,
LCD) talk to the registers directly, using the F411 reference manual (RM0383).

![Setup](images/setup.jpg)

```
temp sensor (ADC) --+
                    +--> STM32 Nucleo-F411RE --SPI--> ESP32-C3 --WiFi--> browser
user button (PC13) -+          |      |
                          I2C LCD   UART --> laptop (debug prints)
```

## Hardware

- STM32 Nucleo-F411RE
- ESP32-C3 dev board (I used the ESP32-C3-DevKit-RUST from CSE 121)
- DFRobot Gravity I2C LCD1602 RGB (V2.0)
- breadboard and jumper wires

The temperature sensor and button are already on the Nucleo, so there's nothing else to buy.

## Wiring

| Signal | STM32 | Goes to |
|---|---|---|
| SPI SCK | PA5 (D13) | ESP32 GPIO4 |
| SPI MOSI | PA7 (D11) | ESP32 GPIO5 |
| SPI MISO | PA6 (D12) | ESP32 GPIO6 |
| SPI CS | PB6 (D10) | ESP32 GPIO1 |
| READY | PA8 (D7) | ESP32 GPIO3 |
| I2C SCL | PB8 (D15) | LCD SCL (blue wire) |
| I2C SDA | PB9 (D14) | LCD SDA (green wire) |
| 3.3V | 3V3 | LCD VCC (red wire) |
| GND | GND | ESP32 GND and LCD GND (black wire) |

Go by the SDA/SCL labels printed on the LCD board, since wire colors can differ. The two
boards need a shared ground or SPI won't work.

## Packet format

18 bytes, little endian. The ESP32 drops anything with a bad start byte or CRC,
and uses the sequence number to count missed packets.

| Bytes | What |
|---|---|
| 0-1 | 0xAA 0x55 |
| 2 | type (1 = sensor data) |
| 3 | sequence number |
| 4 | length (12) |
| 5-8 | time in ms |
| 9-10 | chip temperature x100 |
| 11-12 | raw ADC value |
| 13-16 | button presses |
| 17 | CRC-8 (poly 0x07) of bytes 2-16 |

The ESP32 can only receive if it has a transfer queued, so it raises READY when it's
ready and the STM32 waits for that before pulling CS low.

## Building

**STM32** (STM32CubeIDE): make an empty project for the STM32F411RETx, copy `stm32/Inc/*`
into the project's `Inc` folder and `stm32/Src/*` into `Src` (replace the generated `main.c`),
then build and run. Open a serial terminal at 115200 to see the prints.

**ESP32** (ESP-IDF v5):
```
cd esp32
cp main/secrets_example.h main/secrets.h   # then put your WiFi in it
idf.py set-target esp32c3
idf.py build flash monitor
```
The monitor prints the dashboard address once it connects.

## Notes

The temperature comes from the factory calibration values stored in the chip (measured at
30 C and 110 C). The STM32 still runs with the ESP32 unplugged and counts every packet as missed.

## Results

| LCD | Web page |
|---|---|
| ![LCD](images/lcd.jpg) | ![Dashboard](images/dashboard.png) |

In one run the ESP32 got 1042 packets at 10 Hz with 0 bad CRCs and no gaps in the sequence
numbers. After the ESP32 was up, the STM32 counted 0 missed sends. SPI runs at 1 MHz and I
haven't tried it faster yet.

The chip reads about 31 C. That's the die temperature, so it's warmer than the room. One ADC
count is about 0.3 C, and the reading flips between two neighboring counts. Button presses
show up on the web page within half a second, since the page asks for new data every 500 ms.

Still to do: check the 10 Hz timing on a logic analyzer and find the fastest SPI clock that works.

## Things I ran into

CubeIDE said no ST-LINK was connected. My Nucleo's onboard debugger had been reflashed with
SEGGER J-Link firmware, and Device Manager listed it as "JLink CDC UART Port". I changed the
debug probe in the run configuration to SEGGER J-LINK and it flashed fine.

Before the ESP32 had firmware, the missed count on the LCD climbed by 10 a second because
nothing was raising READY. It stopped once the ESP32 was flashed.

WiFi would connect and then drop about 2 seconds later, over and over (`assoc -> run`, then
`run -> init`). I had a typo in the password.

The chart first looked like a square wave. It stretched whatever range it saw to full height,
so a one-count flicker filled the whole box. Now it always shows at least a 2 C window.

Right after a reset the chart has a drop on the left, because the history buffer starts at
zero. It goes away after 60 samples, about 6 seconds.
