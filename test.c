#include "monitor.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned elapsed, reads, busy;
static int tx_fail, rx_fail;
static uint8_t frame[7] = {8, 128, 0, 6, 0, 0, 0xa6};

static int trigger(void *p) {
    (void)p;
    reads = elapsed = 0;
    return tx_fail;
}
static void delay(uint32_t ms) { elapsed += ms; }
static int receive(void *p, uint8_t out[7]) {
    (void)p;
    memcpy(out, frame, 7);
    if (++reads <= busy) out[0] |= 0x80;
    return rx_fail;
}

int main(void) {
    const Bus bus = {NULL, trigger, delay, receive};
    Reading r = sample(&bus, 1);
    assert(r.status == OK && r.temperature_centi_c == 2500 &&
           r.humidity_centi_pct == 5000 && elapsed == 85);
    tx_fail = 1;
    r = sample(&bus, 2);
    assert(r.status == IO_ERROR && reads == 0 && !r.humidity_centi_pct);
    tx_fail = 0;
    rx_fail = 1;
    assert(sample(&bus, 3).status == IO_ERROR && reads == 1);
    rx_fail = 0;
    busy = 4;
    assert(sample(&bus, 4).status == BUSY && elapsed == 115 && reads == 4);
    busy = 2;
    assert(sample(&bus, 5).status == OK && reads == 3 && elapsed == 105);
    busy = 0;
    frame[4] ^= 1;
    assert(sample(&bus, 6).status == BAD_CRC);
    frame[4] ^= 1;
    r = sample(&bus, 7);
    assert(r.status == OK && r.sequence == 7 && r.temperature_centi_c == 2500);
    puts("PASS: 7 simulated AHT20 scenarios");
}
