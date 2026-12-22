// STM32 side of the sensor node.
// 10 times a second: read the chip's temperature sensor, pack it with the
// button press count into an 18-byte packet, and send it to the ESP32 over SPI.
// Once a second: update the LCD and print a status line over UART.
#include "regs.h"
#include "gpio.h"
#include "uart.h"
#include "timing.h"
#include "i2c.h"
#include "spi.h"
#include "adc.h"
#include "lcd.h"
#include "packet.h"

// blue user button B1 on the Nucleo is PC13, reads 0 when pressed
static int button_pressed(void)
{
    return gpio_read(GPIOC, 13) == 0;
}

static void print_temp(int16_t t)
{
    uart_print_num(t / 100);
    uart_putc('.');
    if (t % 100 < 10)
        uart_putc('0');
    uart_print_num(t % 100);
}

int main(void)
{
    uint8_t pkt[PACKET_LEN];
    uint8_t seq = 0;
    uint16_t raw = 0;
    int16_t temp = 0;
    uint32_t presses = 0;
    int was_pressed = 0;
    uint32_t last_press_ms = 0;
    int sent = 0, missed = 0, count = 0;

    systick_init();
    uart_init();
    uart_print("\nsensor node starting\n");

    RCC->AHB1ENR |= (1 << 2);       // GPIOC clock for the button
    gpio_mode(GPIOC, 13, MODE_INPUT);

    adc_init();
    i2c_init();
    lcd_init();
    lcd_print("sensor node");
    lcd_set_cursor(0, 1);
    lcd_print("starting...");

    spi_init();
    timer2_init_10hz();

    while (1) {
        // count button presses (with 50 ms debounce)
        int now_pressed = button_pressed();
        if (now_pressed && !was_pressed && millis() - last_press_ms > 50) {
            presses++;
            last_press_ms = millis();
        }
        was_pressed = now_pressed;

        if (!sample_flag)
            continue;
        sample_flag = 0;

        raw = adc_read_temp_raw();
        temp = adc_raw_to_temp(raw);

        make_packet(pkt, seq, millis(), temp, raw, presses);
        if (spi_send(pkt, PACKET_LEN) == 0) {
            sent++;
            seq++;
        } else {
            missed++;   // ESP32 wasn't ready (or isn't plugged in)
        }

        count++;
        if (count == 10) {
            count = 0;

            lcd_clear();
            lcd_print("T:");
            lcd_print_temp(temp);
            lcd_print("C B:");
            lcd_print_num(presses);
            lcd_set_cursor(0, 1);
            lcd_print("S:");
            lcd_print_num(sent);
            lcd_print(" M:");
            lcd_print_num(missed);

            uart_print("temp=");
            print_temp(temp);
            uart_print(" raw=");
            uart_print_num(raw);
            uart_print(" presses=");
            uart_print_num(presses);
            uart_print(" sent=");
            uart_print_num(sent);
            uart_print(" missed=");
            uart_print_num(missed);
            uart_print("\n");
        }
    }
}
