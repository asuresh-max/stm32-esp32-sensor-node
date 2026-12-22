// USART2 on PA2 (TX) and PA3 (RX). These go to the ST-Link USB port,
// so output shows up in a serial terminal at 115200.
#include "uart.h"
#include "gpio.h"

void uart_init(void)
{
    RCC->AHB1ENR |= (1 << 0);    // GPIOA clock
    RCC->APB1ENR |= (1 << 17);   // USART2 clock

    gpio_mode(GPIOA, 2, MODE_AF);
    gpio_mode(GPIOA, 3, MODE_AF);
    gpio_af(GPIOA, 2, 7);        // AF7 = USART2
    gpio_af(GPIOA, 3, 7);

    // 16 MHz / (16 * 115200) = 8.68 -> mantissa 8, fraction .68*16 = 11
    USART2->BRR = (8 << 4) | 11;
    USART2->CR1 = (1 << 13) | (1 << 3) | (1 << 2);   // UE, TE, RE
}

void uart_putc(char c)
{
    while (!(USART2->SR & (1 << 7)));   // wait for TXE
    USART2->DR = c;
}

void uart_print(const char *s)
{
    while (*s) {
        if (*s == '\n')
            uart_putc('\r');
        uart_putc(*s);
        s++;
    }
}

void uart_print_num(int32_t n)
{
    char buf[12];
    int i = 0;

    if (n < 0) {
        uart_putc('-');
        n = -n;
    }
    if (n == 0) {
        uart_putc('0');
        return;
    }
    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    while (i > 0)
        uart_putc(buf[--i]);
}
