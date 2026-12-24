#pragma once
#include "ltc_types.h"

// Biphase mark decoder fed with the time between signal edges.
class LtcDecoder {
public:
    LtcDecoder();
    void reset();

    // interval_us: time since the previous edge. Returns true when this edge
    // completes a valid frame, which is then written to *out.
    bool feed(uint32_t interval_us, LTCFrame *out);

    // Call once when the signal goes silent. A source that stops exactly at
    // the end of a frame never sends the closing edge of the final 1-bit.
    bool flush(LTCFrame *out);

    // Current bit period estimate in microseconds, 0 while hunting.
    uint32_t bitPeriodUs() const;

private:
    void pushBit(uint8_t bit);
    void track(uint32_t half_q4);
    bool parse(LTCFrame *out);

    uint32_t nom_q4_;          // half-bit period in 1/16 us, 0 = hunting
    uint32_t time_us_;         // sum of intervals fed; only differences are meaningful
    uint32_t half_interval_;
    uint8_t  bits_[10];        // last 80 bits; bit 0 = oldest
    uint8_t  bit_count_;
    bool     half_pending_;
};
