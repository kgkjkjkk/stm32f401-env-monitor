#include "monitor.h"

static uint8_t crc8(const uint8_t *data) {
    uint8_t crc = 0xff;
    for (unsigned i = 0; i < 6; i++) {
        crc ^= data[i];
        for (unsigned j = 0; j < 8; j++)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80) ? 0x31 : 0));
    }
    return crc;
}

Reading sample(const Bus *bus, uint32_t sequence) {
    Reading r = {.sequence = sequence, .status = IO_ERROR};
    uint8_t b[7];
    if (bus->trigger(bus->context)) return r;
    bus->delay_ms(85);
    for (unsigned attempt = 0; attempt < 4; ++attempt) {
        if (attempt) bus->delay_ms(10);
        if (bus->read_frame(bus->context, b)) return r;
        if (b[0] & 0x80) continue;
        if (crc8(b) != b[6]) {
            r.status = BAD_CRC;
            return r;
        }
        if (!(b[0] & 8)) {
            r.status = UNCALIBRATED;
            return r;
        }
        uint32_t h = ((uint32_t)b[1] << 12) | ((uint32_t)b[2] << 4) | (b[3] >> 4);
        uint32_t t = ((uint32_t)(b[3] & 15) << 16) | ((uint32_t)b[4] << 8) | b[5];
        r.humidity_centi_pct = (uint32_t)((h * 10000ULL + 524288) >> 20);
        r.temperature_centi_c = (int32_t)((t * 20000ULL + 524288) >> 20) - 5000;
        r.status = OK;
        return r;
    }
    r.status = BUSY;
    return r;
}
