#ifndef ENV_MONITOR_H
#define ENV_MONITOR_H
#include <stdint.h>

typedef enum { NO_DATA, OK, IO_ERROR, BUSY, BAD_CRC, UNCALIBRATED } Status;
typedef struct {
    uint32_t sequence;
    Status status;
    int32_t temperature_centi_c;
    uint32_t humidity_centi_pct;
} Reading;

// Callbacks return zero on success. The caller supplies an initialized sensor.
typedef struct {
    void *context;
    int (*trigger)(void *);
    void (*delay_ms)(uint32_t);
    int (*read_frame)(void *, uint8_t frame[7]);
} Bus;

Reading sample(const Bus *bus, uint32_t sequence);
#endif
