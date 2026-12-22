// SPI1 master, mode 0, 1 MHz.
// PA5 SCK, PA6 MISO, PA7 MOSI, PB6 CS (I drive it myself),
// PA8 READY from the ESP32 (it goes high when the ESP32 is ready to receive).
#include "spi.h"
#include "gpio.h"
#include "timing.h"

void spi_init(void)
{
    RCC->AHB1ENR |= (1 << 0) | (1 << 1);   // GPIOA, GPIOB
    RCC->APB2ENR |= (1 << 12);             // SPI1

    for (int pin = 5; pin <= 7; pin++) {
        gpio_mode(GPIOA, pin, MODE_AF);
        gpio_af(GPIOA, pin, 5);            // AF5 = SPI1
    }

    gpio_write(GPIOB, 6, 1);               // CS idles high
    gpio_mode(GPIOB, 6, MODE_OUTPUT);

    gpio_mode(GPIOA, 8, MODE_INPUT);       // READY
    gpio_pulldown(GPIOA, 8);               // reads 0 if nothing is connected

    // master, clock /16 = 1 MHz, software CS (SSM + SSI), mode 0 is the default
    SPI1->CR1 = (1 << 2) | (3 << 3) | (1 << 9) | (1 << 8);
    SPI1->CR1 |= (1 << 6);                 // enable
}

// returns 0 if sent, -1 if the ESP32 never said it was ready
int spi_send(const uint8_t *data, int len)
{
    uint32_t start = millis();
    while (!gpio_read(GPIOA, 8)) {
        if (millis() - start > 20)
            return -1;
    }

    gpio_write(GPIOB, 6, 0);               // CS low
    for (int i = 0; i < len; i++) {
        while (!(SPI1->SR & (1 << 1)));    // TXE
        *(volatile uint8_t *)&SPI1->DR = data[i];
        while (!(SPI1->SR & (1 << 0)));    // RXNE
        (void)*(volatile uint8_t *)&SPI1->DR;   // throw away what came back
    }
    while (SPI1->SR & (1 << 7));           // wait until not busy
    gpio_write(GPIOB, 6, 1);               // CS high
    return 0;
}
