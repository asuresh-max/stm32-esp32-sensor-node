// ADC1 reading the STM32's built-in temperature sensor (channel 18).
// Note: this measures the chip, not the room, so it reads a few degrees warm.
#include "adc.h"
#include "regs.h"
#include "timing.h"

void adc_init(void)
{
    RCC->APB2ENR |= (1 << 8);          // ADC1 clock

    ADC_CCR |= (1 << 23);              // TSVREFE: turn on the temp sensor
    ADC1->SMPR1 |= (7 << 24);          // channel 18 sample time = 480 cycles (sensor needs >10 us)
    ADC1->SQR1 = 0;                    // 1 conversion in the sequence
    ADC1->SQR3 = 18;                   // first (only) conversion is channel 18
    ADC1->CR2 |= (1 << 0);             // ADON
    delay_ms(1);                       // let the sensor and ADC start up
}

static uint16_t adc_read_once(void)
{
    ADC1->CR2 |= (1 << 30);            // SWSTART
    while (!(ADC1->SR & (1 << 1)));    // wait for EOC
    return ADC1->DR;                   // reading DR clears EOC
}

uint16_t adc_read_temp_raw(void)
{
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++)
        sum += adc_read_once();
    return sum / 16;
}

int16_t adc_raw_to_temp(uint16_t raw)
{
    int32_t cal1 = TS_CAL1;   // raw reading at 30 C
    int32_t cal2 = TS_CAL2;   // raw reading at 110 C

    // use the factory calibration if it looks sane
    if (cal1 > 500 && cal1 < 3500 && cal2 > cal1) {
        return 3000 + ((int32_t)raw - cal1) * 8000 / (cal2 - cal1);
    }

    // otherwise use the typical datasheet numbers: 0.76 V at 25 C, 2.5 mV per degree
    int32_t mv = (int32_t)raw * 3300 / 4095;
    return 2500 + (mv - 760) * 40;
}
