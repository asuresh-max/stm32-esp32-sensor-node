#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>

void systick_init(void);
uint32_t millis(void);
void delay_ms(uint32_t ms);

void timer2_init_10hz(void);
extern volatile int sample_flag;

#endif
