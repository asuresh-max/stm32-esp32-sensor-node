// I2C1 master at 100 kHz on PB8 (SCL) and PB9 (SDA).
// Every wait has a timeout so a missing sensor doesn't freeze everything.
// Functions return 0 if it worked, -1 if not.
#include "i2c.h"
#include "gpio.h"

#define SB   (1 << 0)
#define ADDR (1 << 1)
#define BTF  (1 << 2)
#define RXNE (1 << 6)
#define TXE  (1 << 7)
#define AF   (1 << 10)

#define START (1 << 8)
#define STOP  (1 << 9)
#define ACK   (1 << 10)

static int wait_for(uint32_t flag)
{
    int timeout = 100000;
    while (!(I2C1->SR1 & flag)) {
        if ((I2C1->SR1 & AF) || --timeout == 0) {   // got a NACK or gave up
            I2C1->SR1 &= ~AF;
            I2C1->CR1 |= STOP;
            return -1;
        }
    }
    return 0;
}

static void clear_addr(void)
{
    volatile uint32_t tmp;
    tmp = I2C1->SR1;   // reading SR1 then SR2 clears ADDR
    tmp = I2C1->SR2;
    (void)tmp;
}

void i2c_init(void)
{
    RCC->AHB1ENR |= (1 << 1);    // GPIOB clock
    RCC->APB1ENR |= (1 << 21);   // I2C1 clock

    for (int pin = 8; pin <= 9; pin++) {
        gpio_mode(GPIOB, pin, MODE_AF);
        gpio_af(GPIOB, pin, 4);          // AF4 = I2C1
        GPIOB->OTYPER |= (1 << pin);     // I2C needs open drain
        gpio_pullup(GPIOB, pin);
    }

    I2C1->CR1 = (1 << 15);   // reset the peripheral
    I2C1->CR1 = 0;
    I2C1->CR2 = 16;          // bus clock is 16 MHz
    I2C1->CCR = 80;          // 16 MHz / (2 * 100 kHz)
    I2C1->TRISE = 17;
    I2C1->CR1 = 1;           // enable
}

// start, send device address (write), send register number
static int select_reg(uint8_t addr, uint8_t reg)
{
    I2C1->CR1 |= START;
    if (wait_for(SB)) return -1;

    I2C1->DR = addr << 1;
    if (wait_for(ADDR)) return -1;
    clear_addr();

    I2C1->DR = reg;
    if (wait_for(TXE)) return -1;
    return 0;
}

int i2c_write(uint8_t addr, uint8_t reg, uint8_t val)
{
    if (select_reg(addr, reg)) return -1;

    I2C1->DR = val;
    if (wait_for(BTF)) return -1;
    I2C1->CR1 |= STOP;
    return 0;
}

int i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, int len)
{
    if (select_reg(addr, reg)) return -1;

    // repeated start, then address with the read bit
    I2C1->CR1 |= START;
    if (wait_for(SB)) return -1;
    I2C1->DR = (addr << 1) | 1;

    if (len == 1) {
        // for one byte the NACK has to be set up before clearing ADDR
        I2C1->CR1 &= ~ACK;
        if (wait_for(ADDR)) return -1;
        clear_addr();
        I2C1->CR1 |= STOP;
        if (wait_for(RXNE)) return -1;
        buf[0] = I2C1->DR;
        return 0;
    }

    I2C1->CR1 |= ACK;
    if (wait_for(ADDR)) return -1;
    clear_addr();

    for (int i = 0; i < len; i++) {
        if (i == len - 1) {
            I2C1->CR1 &= ~ACK;   // NACK the last byte
            I2C1->CR1 |= STOP;
        }
        if (wait_for(RXNE)) return -1;
        buf[i] = I2C1->DR;
    }
    return 0;
}
