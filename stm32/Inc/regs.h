// regs.h
// Register addresses I need for the F411RE, taken from the reference manual (RM0383).
// Chip runs at 16 MHz from the internal oscillator after reset, so every bus is 16 MHz.

#ifndef REGS_H
#define REGS_H

#include <stdint.h>

typedef struct {
    volatile uint32_t CR, PLLCFGR, CFGR, CIR;
    volatile uint32_t AHB1RSTR, AHB2RSTR, res0[2];
    volatile uint32_t APB1RSTR, APB2RSTR, res1[2];
    volatile uint32_t AHB1ENR, AHB2ENR, res2[2];   // AHB1ENR at 0x30
    volatile uint32_t APB1ENR, APB2ENR;            // APB1ENR at 0x40
} RCC_t;

typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR;
    volatile uint32_t IDR, ODR, BSRR, LCKR;
    volatile uint32_t AFR[2];                      // AFRL, AFRH
} GPIO_t;

typedef struct {
    volatile uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
} USART_t;

typedef struct {
    volatile uint32_t CR1, CR2, SMCR, DIER, SR, EGR;
    volatile uint32_t CCMR1, CCMR2, CCER, CNT, PSC, ARR;
} TIM_t;

typedef struct {
    volatile uint32_t CR1, CR2, OAR1, OAR2, DR, SR1, SR2, CCR, TRISE, FLTR;
} I2C_t;

typedef struct {
    volatile uint32_t CR1, CR2, SR, DR;
} SPI_t;

typedef struct {
    volatile uint32_t CTRL, LOAD, VAL, CALIB;
} SYSTICK_t;

typedef struct {
    volatile uint32_t SR, CR1, CR2, SMPR1, SMPR2;
    volatile uint32_t JOFR[4], HTR, LTR;
    volatile uint32_t SQR1, SQR2, SQR3, JSQR;
    volatile uint32_t JDR[4], DR;              // DR at 0x4C
} ADC_t;

#define RCC     ((RCC_t *)     0x40023800)
#define GPIOA   ((GPIO_t *)    0x40020000)
#define GPIOB   ((GPIO_t *)    0x40020400)
#define GPIOC   ((GPIO_t *)    0x40020800)
#define USART2  ((USART_t *)   0x40004400)
#define TIM2    ((TIM_t *)     0x40000000)
#define I2C1    ((I2C_t *)     0x40005400)
#define SPI1    ((SPI_t *)     0x40013000)
#define SYSTICK ((SYSTICK_t *) 0xE000E010)
#define ADC1    ((ADC_t *)     0x40012000)
#define ADC_CCR (*(volatile uint32_t *) 0x40012304)

// factory temperature sensor calibration (measured at 30 C and 110 C, 3.3 V)
#define TS_CAL1 (*(volatile uint16_t *) 0x1FFF7A2C)
#define TS_CAL2 (*(volatile uint16_t *) 0x1FFF7A2E)
#define NVIC_ISER0 (*(volatile uint32_t *) 0xE000E100)

#endif
