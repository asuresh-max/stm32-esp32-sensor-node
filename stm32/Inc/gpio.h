#ifndef GPIO_H
#define GPIO_H

#include "regs.h"

#define MODE_INPUT  0
#define MODE_OUTPUT 1
#define MODE_AF     2

void gpio_mode(GPIO_t *port, int pin, int mode);
void gpio_af(GPIO_t *port, int pin, int af);
void gpio_pullup(GPIO_t *port, int pin);
void gpio_pulldown(GPIO_t *port, int pin);
void gpio_write(GPIO_t *port, int pin, int val);
int  gpio_read(GPIO_t *port, int pin);

#endif
