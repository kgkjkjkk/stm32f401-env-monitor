#include "industrial.h"

// Single owner: drain a DMA snapshot into this ring from the protocol task.
int put_byte(Ring *q, uint8_t value) {
    unsigned next = (q->head + 1) % sizeof q->data;
    if (next == q->tail) { ++q->lost; return 0; }
    q->data[q->head] = value;
    q->head = next;
    return 1;
}

int get_byte(Ring *q, uint8_t *out) {
    if (q->head == q->tail) return 0;
    *out = q->data[q->tail];
    q->tail = (q->tail + 1) % sizeof q->data;
    return 1;
}

uint16_t crc16(const uint8_t *p, size_t n) {
    uint16_t c = 0xffff;
    while (n--) {
        c ^= *p++;
        for (int i=0; i<8; ++i) c = (c>>1) ^ (c&1 ? 0xa001 : 0);
    }
    return c;
}

// Unit 1, function 04. Caller supplies a complete RTU frame and fresh snapshot.
size_t respond(const uint8_t *p, size_t n, Reading r, uint8_t out[15]) {
    if (n != 8 || p[0] != 1 || crc16(p,n)) return 0;
    unsigned start = (p[2]<<8) | p[3], count = (p[4]<<8) | p[5];
    uint16_t regs[5] = {r.status, r.status==OK ? (uint16_t)r.temperature_centi_c : 0x8000,
                        r.status==OK ? r.humidity_centi_pct : 0xffff,
                        r.sequence>>16, r.sequence & 65535u};
    out[0] = 1;
    out[1] = p[1];
    size_t k=3;
    if (p[1]!=4 || !count || count>125 || start+count>5) {
        out[1] |= 0x80;
        out[2] = p[1]!=4 ? 1 : (!count || count>125 ? 3 : 2);
    } else {
        out[2] = 2*count;
        for (unsigned i=start; i<start+count; ++i) {
            out[k++] = regs[i]>>8;
            out[k++] = regs[i]&255;
        }
    }
    uint16_t c=crc16(out,k);
    out[k++]=c&255;
    out[k++]=c>>8;
    return k;
}
