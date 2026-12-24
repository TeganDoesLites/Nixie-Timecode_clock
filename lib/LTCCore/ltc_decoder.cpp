#include <string.h>
#include "ltc_decoder.h"

// Bits 64-79 in transmission order are 0011 1111 1111 1101. Packed LSB first
// that is bytes 8 and 9 = 0xFC, 0xBF. The window is checked after every bit,
// so the decoder finds the frame boundary wherever it starts listening.
#define SYNC_B8  0xFCu
#define SYNC_B9  0xBFu

// Half-bit periods accepted while hunting. Nominal is 1e6 / (fps * 160):
// 208 us at 30 fps, 250 at 25, 260 at 24, with 25% margin at each end.
#define SEED_MIN_US  156u
#define SEED_MAX_US  325u

LtcDecoder::LtcDecoder() : time_us_(0) { reset(); }

// time_us_ is deliberately kept: it is the running clock.
void LtcDecoder::reset() {
    nom_q4_        = 0;
    half_interval_ = 0;
    bit_count_     = 0;
    half_pending_  = false;
    memset(bits_, 0, sizeof(bits_));
}

uint32_t LtcDecoder::bitPeriodUs() const { return nom_q4_ / 8u; }

void LtcDecoder::pushBit(uint8_t bit) {
    for (uint8_t i = 0; i < 9; i++)
        bits_[i] = (uint8_t)((bits_[i] >> 1) | (bits_[i + 1] << 7));
    bits_[9] = (uint8_t)((bits_[9] >> 1) | (bit ? 0x80u : 0u));
    if (bit_count_ < 80) bit_count_++;
}

// Rounded running average. Fixed point avoids the downward drift that
// truncating whole microseconds caused.
void LtcDecoder::track(uint32_t half_q4) {
    nom_q4_ = (nom_q4_ * 7u + half_q4 + 4u) / 8u;
}

static LTCFrameRate fpsFromHalfBit(uint32_t us) {
    if (us < SEED_MIN_US || us > SEED_MAX_US) return LTC_FPS_UNKNOWN;
    if (us < 229u) return LTC_FPS_30_NDF;       // midway between 30 and 25
    if (us < 255u) return LTC_FPS_25;           // midway between 25 and 24
    return LTC_FPS_24;
}

bool LtcDecoder::parse(LTCFrame *out) {
    if (bit_count_ < 80 || bits_[8] != SYNC_B8 || bits_[9] != SYNC_B9) return false;

    // LTC word, LSB first: each BCD digit starts a nibble, user bits fill the
    // other nibbles, and bit 10 is the drop-frame flag.
    uint8_t fr_u = bits_[0] & 0x0F, fr_t = bits_[1] & 0x03;
    uint8_t ss_u = bits_[2] & 0x0F, ss_t = bits_[3] & 0x07;
    uint8_t mm_u = bits_[4] & 0x0F, mm_t = bits_[5] & 0x07;
    uint8_t hh_u = bits_[6] & 0x0F, hh_t = bits_[7] & 0x03;
    bool    df   = (bits_[1] >> 2) & 0x01;

    if (fr_u > 9 || ss_u > 9 || mm_u > 9 || hh_u > 9) return false;

    uint8_t ff = (uint8_t)(fr_t * 10 + fr_u);
    uint8_t ss = (uint8_t)(ss_t * 10 + ss_u);
    uint8_t mm = (uint8_t)(mm_t * 10 + mm_u);
    uint8_t hh = (uint8_t)(hh_t * 10 + hh_u);
    if (ff > 29 || ss > 59 || mm > 59 || hh > 23) return false;

    LTCFrameRate fps = fpsFromHalfBit((nom_q4_ + 8u) / 16u);
    if (fps == LTC_FPS_UNKNOWN) return false;
    if (df && fps == LTC_FPS_30_NDF) fps = LTC_FPS_30_DF;

    out->hours      = hh;
    out->minutes    = mm;
    out->seconds    = ss;
    out->frames     = ff;
    out->fps        = fps;
    out->drop_frame = df;
    out->end_us     = time_us_;
    return true;
}

bool LtcDecoder::feed(uint32_t interval, LTCFrame *out) {
    time_us_ += interval;

    if (nom_q4_ == 0) {
        if (interval >= SEED_MIN_US && interval <= SEED_MAX_US) {
            reset();
            nom_q4_ = interval * 16u;
        }
        return false;
    }

    // Guard the multiplication below against very long gaps.
    uint32_t q4  = (interval > 100000u ? 100000u : interval) * 16u;
    uint32_t mid = nom_q4_ + nom_q4_ / 2u;

    // Valid intervals are about 1 or 2 half-bits. Below 3/4 is a glitch, above
    // 5/2 a dropout: start over.
    if (q4 < nom_q4_ * 3u / 4u || q4 > nom_q4_ * 5u / 2u) {
        reset();
        return false;
    }

    if (half_pending_) {
        half_pending_ = false;
        if (q4 <= mid) {                       // second half: a 1-bit
            track((half_interval_ + interval) * 8u);
            pushBit(1);
        } else {
            // Halves were paired across a bit boundary. This long interval is
            // a whole 0-bit: realign on it and drop the out-of-step bits.
            track(q4 / 2u);
            bit_count_ = 0;
            pushBit(0);
        }
    } else if (q4 <= mid) {                    // first half of a 1-bit
        half_pending_  = true;
        half_interval_ = interval;
        return false;
    } else {                                   // a 0-bit
        track(q4 / 2u);
        pushBit(0);
    }
    return parse(out);
}

bool LtcDecoder::flush(LTCFrame *out) {
    if (!half_pending_) return false;
    half_pending_ = false;
    time_us_ += half_interval_;
    pushBit(1);
    bool ok = parse(out);
    time_us_ -= half_interval_;                // the edge never arrived
    if (ok) bit_count_ = 0;
    return ok;
}
