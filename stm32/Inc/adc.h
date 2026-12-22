#ifndef ADC_H
#define ADC_H

#include <stdint.h>

void adc_init(void);
uint16_t adc_read_temp_raw(void);         // average of 16 readings
int16_t adc_raw_to_temp(uint16_t raw);    // degrees C * 100

#endif
