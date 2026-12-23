#pragma once
#include "ltc_types.h"

// Arduino side of the LTC reader: captures edge timing with micros() and feeds
// LtcDecoder from loop(). Nothing is decoded in interrupt context.

void ltc_init(uint8_t pin);

// Interrupt handler, attached by ltc_init().
void ltc_isr_edge(void);

// Call until it returns false. Returns one decoded frame per call, in order.
bool ltc_get_frame(LTCFrame *out);

// True once no edge has arrived for two bit periods.
bool ltc_silent(void);

// Call when ltc_silent() first becomes true. See LtcDecoder::flush().
bool ltc_flush(LTCFrame *out);

// Number of times the edge buffer has overflowed since boot.
uint32_t ltc_overflow_count(void);
