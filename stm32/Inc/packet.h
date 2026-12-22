#ifndef PACKET_H
#define PACKET_H

#include <stdint.h>

#define PACKET_LEN 18

void make_packet(uint8_t *pkt, uint8_t seq, uint32_t time_ms,
                 int16_t temp, uint16_t adc_raw, uint32_t presses);

#endif
