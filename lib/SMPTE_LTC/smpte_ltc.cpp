#include <Arduino.h>
#include "smpte_ltc.h"
#include "ltc_decoder.h"

// 256 entries of single-producer, single-consumer ring buffer. The uint8_t
// indices wrap by themselves.
static volatile uint32_t edge_buf[256];
static volatile uint8_t  edge_write = 0;
static volatile uint8_t  edge_read  = 0;
static volatile uint32_t last_us    = 0;
static volatile bool     overflowed = false;
static uint32_t          overflows  = 0;
static LtcDecoder        decoder;
static LtcEdgeTap        tap = 0;

static void ltc_isr_edge(void) {
    uint32_t now   = micros();
    uint32_t delta = now - last_us;
    last_us        = now;

    uint8_t next = (uint8_t)(edge_write + 1u);
    if (next == edge_read) {
        overflowed = true;
        return;
    }
    edge_buf[edge_write] = delta;
    edge_write = next;
}

void ltc_init(uint8_t pin) {
    decoder.reset();
    pinMode(pin, INPUT);
    attachInterrupt(digitalPinToInterrupt(pin), ltc_isr_edge, CHANGE);
}

bool ltc_get_frame(LTCFrame *out) {
    if (overflowed) {                    // edges were lost: start again
        noInterrupts();
        edge_read  = edge_write;
        overflowed = false;
        interrupts();
        overflows++;
        decoder.reset();
    }
    while (edge_read != edge_write) {
        uint32_t interval = edge_buf[edge_read];
        edge_read = (uint8_t)(edge_read + 1u);
        if (tap) tap(interval);
        if (decoder.feed(interval, out)) return true;
    }
    return false;
}

bool ltc_silent(void) {
    uint32_t bit = decoder.bitPeriodUs();
    uint32_t limit = bit ? bit * 2u : 2000u;
    uint32_t last = last_us;             // read before micros()
    return (uint32_t)(micros() - last) > limit;
}

bool ltc_flush(LTCFrame *out) { return decoder.flush(out); }

void ltc_set_tap(LtcEdgeTap t) { tap = t; }

uint32_t ltc_overflow_count(void) { return overflows; }
