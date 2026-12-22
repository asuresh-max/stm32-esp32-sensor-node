// DFRobot Gravity I2C LCD1602 RGB (V2.0) on I2C1.
// The text controller is at 0x3E and works like a normal HD44780 LCD,
// except every byte is sent over I2C with a control byte in front:
//   0x80 = next byte is a command, 0x40 = next byte is a character.
// The backlight is a separate chip: 0x2D on V2.0 boards, 0x60 on V1.0.
#include "lcd.h"
#include "i2c.h"
#include "timing.h"

#define LCD_ADDR 0x3E

static void lcd_cmd(uint8_t c)
{
    i2c_write(LCD_ADDR, 0x80, c);
}

static void lcd_char(char c)
{
    i2c_write(LCD_ADDR, 0x40, c);
}

static void backlight_on(void)
{
    // V2.0 board: registers 1-3 are red, green, blue brightness
    i2c_write(0x2D, 0x01, 255);
    i2c_write(0x2D, 0x02, 255);
    i2c_write(0x2D, 0x03, 255);

    // V1.0 board (PCA9633 chip): set it up, then red/green/blue are 4/3/2
    if (i2c_write(0x60, 0x00, 0x00) == 0) {
        i2c_write(0x60, 0x08, 0xFF);
        i2c_write(0x60, 0x01, 0x20);
        i2c_write(0x60, 0x04, 255);
        i2c_write(0x60, 0x03, 255);
        i2c_write(0x60, 0x02, 255);
    }
    // whichever chip isn't there just NACKs and the write returns -1, that's fine
}

void lcd_init(void)
{
    delay_ms(50);             // LCD needs time after power up
    lcd_cmd(0x28);            // function set: 2 lines, 5x8 font
    delay_ms(5);
    lcd_cmd(0x28);
    delay_ms(1);
    lcd_cmd(0x28);
    lcd_cmd(0x0C);            // display on, no cursor
    lcd_clear();
    lcd_cmd(0x06);            // move cursor right after each char
    backlight_on();
}

void lcd_clear(void)
{
    lcd_cmd(0x01);
    delay_ms(2);              // clear is slow
}

void lcd_set_cursor(int col, int row)
{
    lcd_cmd(0x80 | (col + (row ? 0x40 : 0)));   // row 2 starts at address 0x40
}

void lcd_print(const char *s)
{
    while (*s)
        lcd_char(*s++);
}

void lcd_print_num(int32_t n)
{
    char buf[12];
    int i = 0;

    if (n < 0) {
        lcd_char('-');
        n = -n;
    }
    if (n == 0) {
        lcd_char('0');
        return;
    }
    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    while (i > 0)
        lcd_char(buf[--i]);
}

void lcd_print_temp(int16_t t100)
{
    if (t100 < 0) {
        lcd_char('-');
        t100 = -t100;
    }
    lcd_print_num(t100 / 100);
    lcd_char('.');
    if (t100 % 100 < 10)
        lcd_char('0');
    lcd_print_num(t100 % 100);
}
