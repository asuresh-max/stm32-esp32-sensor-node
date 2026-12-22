#include "gpio.h"

// each pin gets 2 bits in MODER: 00 in, 01 out, 10 alt function
void gpio_mode(GPIO_t *port, int pin, int mode)
{
    port->MODER &= ~(3 << (pin * 2));
    port->MODER |= (mode << (pin * 2));
}

// pins 0-7 use AFR[0], 8-15 use AFR[1], 4 bits per pin
void gpio_af(GPIO_t *port, int pin, int af)
{
    int reg = pin / 8;
    int shift = (pin % 8) * 4;
    port->AFR[reg] &= ~(0xF << shift);
    port->AFR[reg] |= (af << shift);
}

void gpio_pullup(GPIO_t *port, int pin)
{
    port->PUPDR &= ~(3 << (pin * 2));
    port->PUPDR |= (1 << (pin * 2));
}

void gpio_pulldown(GPIO_t *port, int pin)
{
    port->PUPDR &= ~(3 << (pin * 2));
    port->PUPDR |= (2 << (pin * 2));
}

void gpio_write(GPIO_t *port, int pin, int val)
{
    if (val)
        port->BSRR = (1 << pin);         // set
    else
        port->BSRR = (1 << (pin + 16));  // reset
}

int gpio_read(GPIO_t *port, int pin)
{
    return (port->IDR >> pin) & 1;
}
