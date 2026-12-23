#include <Arduino.h>
#include <SPI.h>
#include "hv5530.h"

// ---------------------------------------------------------------------------
// 4x HV5530 daisy-chained: 128 channels, active low.
// Bit 0 of the 128-bit buffer = IC1 output 0 (last bit shifted in).
// The 16-byte buffer is transmitted MSB-first per byte, last byte first,
// so bit 127 (IC4 output 31) goes out on the wire first.
//
// Cathode layout - verify against PCB schematic:
//
//   Each IN-14 tube: 12 consecutive cathodes
//     offsets 0-9  = digits 0 through 9
//     offset  10   = left comma
//     offset  11   = right comma
//
//   Tube 0 (HH tens)  bits  0-11
//   Tube 1 (HH units) bits 12-23
//   Tube 2 (MM tens)  bits 24-35
//   Tube 3 (MM units) bits 36-47
//   Tube 4 (SS tens)  bits 48-59
//   Tube 5 (SS units) bits 60-71
//   Tube 6 (FF tens)  bits 72-83
//   Tube 7 (FF units) bits 84-95
//   Colon 0 (HH:MM)   bit  96
//   Colon 1 (MM:SS)   bit  97
//   Colon 2 (SS:FF)   bit  98
//   Bits 99-127: spare, held high (off)
// ---------------------------------------------------------------------------

#define BUF_BYTES   16u
#define TUBES        8u
#define CATHODES    12u
#define COLONS       3u

static uint8_t g_cs;
static uint8_t g_state[BUF_BYTES];

static const uint8_t TUBE_BASE[TUBES]  = { 0, 12, 24, 36, 48, 60, 72, 84 };
static const uint8_t COLON_BIT[COLONS] = { 96, 97, 98 };

static void set_bit(uint8_t index, bool on) {
    uint8_t byte_i = index >> 3;
    uint8_t bit_i  = index & 7u;
    if (on) g_state[byte_i] &= ~(1u << bit_i);   // active low: clear = cathode on
    else    g_state[byte_i] |=  (1u << bit_i);   // set = off
}

static void push(void) {
    digitalWrite(g_cs, LOW);
    // Send highest byte first so bit 127 arrives at IC4 output 31.
    for (int8_t i = BUF_BYTES - 1; i >= 0; i--) {
        SPI.transfer(g_state[i]);
    }
    // Rising edge on LE latches outputs; return low for next transfer.
    digitalWrite(g_cs, HIGH);
    digitalWrite(g_cs, LOW);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void hv5530_init(uint8_t cs_pin) {
    g_cs = cs_pin;
    pinMode(g_cs, OUTPUT);
    digitalWrite(g_cs, LOW);

    SPI.begin();
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));

    hv5530_blank();
}

void hv5530_blank(void) {
    memset(g_state, 0xFF, sizeof(g_state));  // all 1s = all cathodes off
    push();
}

void hv5530_show(uint8_t hh_t, uint8_t hh_u,
                 uint8_t mm_t, uint8_t mm_u,
                 uint8_t ss_t, uint8_t ss_u,
                 uint8_t ff_t, uint8_t ff_u)
{
    const uint8_t digits[TUBES] = { hh_t, hh_u, mm_t, mm_u, ss_t, ss_u, ff_t, ff_u };

    for (uint8_t t = 0; t < TUBES; t++) {
        uint8_t base = TUBE_BASE[t];
        // Clear all digit and comma cathodes for this tube.
        for (uint8_t c = 0; c < CATHODES; c++) set_bit(base + c, false);
        // Light the requested digit.
        if (digits[t] != HV5530_BLANK && digits[t] <= 9)
            set_bit(base + digits[t], true);
    }
    push();
}

void hv5530_set_colon(uint8_t index, bool on) {
    if (index < COLONS) set_bit(COLON_BIT[index], on);
}

void hv5530_latch(void) {
    push();
}

void hv5530_poison_cycle(uint32_t duration_ms) {
    uint32_t step_ms = duration_ms / (10u * TUBES);
    if (step_ms < 5u) step_ms = 5u;

    for (uint8_t d = 0; d < 10; d++) {
        hv5530_show(d, d, d, d, d, d, d, d);
        delay(step_ms);
    }
    hv5530_blank();
}
