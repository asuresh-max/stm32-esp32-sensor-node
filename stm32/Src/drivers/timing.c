// SysTick for a 1 ms counter, TIM2 for the 10 Hz sample interrupt.
#include "timing.h"
#include "regs.h"

static volatile uint32_t ms_count = 0;
volatile int sample_flag = 0;

void systick_init(void)
{
    SYSTICK->LOAD = 16000 - 1;   // 16 MHz / 16000 = 1 kHz
    SYSTICK->VAL = 0;
    SYSTICK->CTRL = 7;           // enable, interrupt, use CPU clock
}

void SysTick_Handler(void)
{
    ms_count++;
}

uint32_t millis(void)
{
    return ms_count;
}

void delay_ms(uint32_t ms)
{
    uint32_t start = ms_count;
    while (ms_count - start < ms);
}

void timer2_init_10hz(void)
{
    RCC->APB1ENR |= (1 << 0);    // TIM2 clock

    TIM2->PSC = 1600 - 1;        // 16 MHz / 1600 = 10 kHz
    TIM2->ARR = 1000 - 1;        // 10 kHz / 1000 = 10 Hz
    TIM2->DIER |= (1 << 0);      // update interrupt
    NVIC_ISER0 |= (1 << 28);     // TIM2 is IRQ 28
    TIM2->CR1 |= (1 << 0);       // start
}

void TIM2_IRQHandler(void)
{
    if (TIM2->SR & 1) {
        TIM2->SR &= ~1;
        sample_flag = 1;         // main loop does the work
    }
}
