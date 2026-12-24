#include <string.h>
#include "nixie_frame.h"

static void light(uint8_t *buf, uint8_t bit) {
    uint8_t mask = (uint8_t)(1u << (bit & 7u));
    if (HV5530_LIT_BIT) buf[bit >> 3] |= mask;
    else                buf[bit >> 3] &= (uint8_t)~mask;
}

void nixie_pack(const uint8_t cathode[NIXIE_TUBE_COUNT], bool colons,
                uint8_t buf[NIXIE_FRAME_BYTES]) {
    memset(buf, HV5530_LIT_BIT ? 0x00 : 0xFF, NIXIE_FRAME_BYTES);   // all off
    for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++) {
        if (cathode[t] < NIXIE_CATHODES_PER_TUBE)
            light(buf, (uint8_t)(t * NIXIE_CATHODES_PER_TUBE + cathode[t]));
    }
    if (colons) {
        for (uint8_t c = 0; c < NIXIE_COLON_COUNT; c++)
            light(buf, (uint8_t)(NIXIE_TUBE_COUNT * NIXIE_CATHODES_PER_TUBE + c));
    }
}
