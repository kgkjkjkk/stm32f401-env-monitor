#ifndef INDUSTRIAL_H
#define INDUSTRIAL_H
#include "monitor.h"
#include <stddef.h>
typedef struct { uint8_t data[128]; unsigned head, tail, lost; } Ring;
int put_byte(Ring *, uint8_t);
int get_byte(Ring *, uint8_t *);
uint16_t crc16(const uint8_t *, size_t);
size_t respond(const uint8_t *, size_t, Reading, uint8_t out[15]);
#endif
