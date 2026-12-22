#ifndef LCD_H
#define LCD_H

#include <stdint.h>

void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(int col, int row);
void lcd_print(const char *s);
void lcd_print_num(int32_t n);
void lcd_print_temp(int16_t t100);   // 2345 -> "23.45"

#endif
