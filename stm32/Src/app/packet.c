// Packet layout (18 bytes, little endian):
//  0-1   0xAA 0x55   start bytes
//  2     type (1 = sensor data)
//  3     sequence number, lets the ESP32 notice dropped packets
//  4     payload length (12)
//  5-8   time in ms
//  9-10  chip temperature * 100
//  11-12 raw ADC reading
//  13-16 button press count
//  17    CRC-8 of bytes 2-16
#include "packet.h"

static uint8_t crc8(const uint8_t *data, int len)
{
    uint8_t crc = 0;
    for (int i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc = crc << 1;
        }
    }
    return crc;
}

void make_packet(uint8_t *pkt, uint8_t seq, uint32_t time_ms,
                 int16_t temp, uint16_t adc_raw, uint32_t presses)
{
    pkt[0] = 0xAA;
    pkt[1] = 0x55;
    pkt[2] = 1;
    pkt[3] = seq;
    pkt[4] = 12;

    pkt[5] = time_ms;
    pkt[6] = time_ms >> 8;
    pkt[7] = time_ms >> 16;
    pkt[8] = time_ms >> 24;

    pkt[9] = temp;
    pkt[10] = temp >> 8;

    pkt[11] = adc_raw;
    pkt[12] = adc_raw >> 8;

    pkt[13] = presses;
    pkt[14] = presses >> 8;
    pkt[15] = presses >> 16;
    pkt[16] = presses >> 24;

    pkt[17] = crc8(&pkt[2], 15);
}
