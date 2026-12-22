#ifndef SPI_H
#define SPI_H

#include <stdint.h>

void spi_init(void);
int spi_send(const uint8_t *data, int len);

#endif
