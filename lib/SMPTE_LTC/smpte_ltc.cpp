#include <Arduino.h>
#include "smpte_ltc.h"

// ---------------------------------------------------------------------------
// Biphase mark LTC decoder.
//
// Biphase mark rules:
//   - A transition always occurs at every bit boundary.
//   - An additional mid-bit transition = logic 1.
//   - No mid-bit transition = logic 0.
//
// Measuring edge-to-edge intervals with micros():
//   - Short interval (~T/2): first half of a 1-bit; wait for matching second half.
//   - Long interval  (~T):   a 0-bit.
//   - Two consecutive short intervals: a 1-bit.
//
// Nominal half-bit periods (us):  24fps=260  25fps=250  30fps=208
// Tolerance window: +/-25% of nominal.
//
// LTC sync word occupies bits 64-79 of the 80-bit frame.
// Bits 64-79 in transmission order are 0011 1111 1111 1101. Packed LSB first
// that is bit_buf[8]=0xFC, bit_buf[9]=0xBF (0xBFFC).
// The last 80 bits are kept in a sliding window and checked after every bit,
// so the decoder finds the frame boundary wherever it starts listening.
//
// CDJ handling: nominal_us is adaptive (IIR filter), so pitch changes are
// tracked frame-by-frame. Loops and jumps are handled naturally since the
// decoder re-locks on the next valid sync word without history dependency.
// ---------------------------------------------------------------------------

// Ring buffer for edge intervals written by ISR, consumed in loop().
// Power-of-two size allows cheap index masking.
#define EDGE_BUF_MASK   15u
static volatile uint32_t edge_buf[EDGE_BUF_MASK + 1];
static volatile uint8_t  edge_write = 0;
static volatile uint8_t  edge_read  = 0;
static volatile uint32_t last_us    = 0;

// Published frame - written only from loop() decode path, flagged here.
static volatile LTCFrame  v_frame;
static volatile bool      v_ready   = false;
static volatile uint32_t  v_last_ms = 0;
static uint32_t           v_timeout = 200;

// ---------------------------------------------------------------------------
// ISR - capture edge timestamp, push interval to ring buffer.
// Must stay as short as possible.
// ---------------------------------------------------------------------------
void ltc_isr_edge(void) {
    uint32_t now   = micros();
    uint32_t delta = now - last_us;
    last_us        = now;

    uint8_t next = (edge_write + 1u) & EDGE_BUF_MASK;
    if (next != edge_read) {
        edge_buf[edge_write] = delta;
        edge_write = next;
    }
}

// ---------------------------------------------------------------------------
// Decode state - only accessed from loop() via ltc_get_frame().
// ---------------------------------------------------------------------------
static uint32_t nominal_us    = 0;   // adaptive half-bit period estimate; 0 = hunting
static uint8_t  bit_buf[10];         // sliding window of the last 80 bits; bit 0 = oldest
static uint8_t  bit_count     = 0;
static bool     half_pending  = false;
static uint32_t half_interval = 0;

// Sync word check: bits 64-79 in bit_buf[8] and bit_buf[9]
#define SYNC_B8  0xFCu
#define SYNC_B9  0xBFu

// Shift the window down by one and add the newest bit at position 79.
static void push_bit(uint8_t b) {
    for (uint8_t i = 0; i < 9; i++)
        bit_buf[i] = (uint8_t)((bit_buf[i] >> 1) | (bit_buf[i + 1] << 7));
    bit_buf[9] = (uint8_t)((bit_buf[9] >> 1) | (b ? 0x80u : 0u));
    if (bit_count < 80) bit_count++;
}

// Classify nominal half-bit period to frame rate by nearest-nominal match.
// Rejects if the measured period is more than 25% from all known nominals.
static LTCFrameRate fps_from_nominal(uint32_t nom) {
    uint32_t d24 = (nom > 260) ? nom - 260 : 260 - nom;
    uint32_t d25 = (nom > 250) ? nom - 250 : 250 - nom;
    uint32_t d30 = (nom > 208) ? nom - 208 : 208 - nom;

    if (d30 <= d25 && d30 <= d24) return (d30 <= 52u) ? LTC_FPS_30_NDF : LTC_FPS_UNKNOWN;
    if (d25 <= d24)               return (d25 <= 62u) ? LTC_FPS_25     : LTC_FPS_UNKNOWN;
    return                               (d24 <= 65u) ? LTC_FPS_24     : LTC_FPS_UNKNOWN;
}

// Extract fields from bit_buf and publish if sync word and fps are valid.
static void try_publish(void) {
    if (bit_buf[8] != SYNC_B8 || bit_buf[9] != SYNC_B9) return;

    LTCFrameRate fps = fps_from_nominal(nominal_us);
    if (fps == LTC_FPS_UNKNOWN) return;

    // LTC bit layout (LSB of each field at the lower bit index):
    // bits  0- 3: frame units   bits  8- 9: frame tens
    // bit  10: drop frame flag  bits 16-19: seconds units
    // bits 24-26: seconds tens  bits 32-35: minutes units
    // bits 40-42: minutes tens  bits 48-51: hours units
    // bits 56-57: hours tens
    uint8_t fr_u = bit_buf[0] & 0x0F;
    uint8_t fr_t = bit_buf[1] & 0x03;
    bool    df   = (bit_buf[1] >> 2) & 0x01;
    uint8_t ss_u = bit_buf[2] & 0x0F;
    uint8_t ss_t = bit_buf[3] & 0x07;
    uint8_t mm_u = bit_buf[4] & 0x0F;
    uint8_t mm_t = bit_buf[5] & 0x07;
    uint8_t hh_u = bit_buf[6] & 0x0F;
    uint8_t hh_t = bit_buf[7] & 0x03;

    if (fps == LTC_FPS_30_NDF && df) fps = LTC_FPS_30_DF;

    // Disable interrupts only to protect v_last_ms from concurrent millis() update
    // and to ensure the struct copy appears atomic to ltc_get_frame().
    noInterrupts();
    v_frame.hours      = hh_t * 10 + hh_u;
    v_frame.minutes    = mm_t * 10 + mm_u;
    v_frame.seconds    = ss_t * 10 + ss_u;
    v_frame.frames     = fr_t * 10 + fr_u;
    v_frame.fps        = fps;
    v_frame.drop_frame = df;
    v_ready            = true;
    v_last_ms          = millis();
    interrupts();
}

static void reset_decoder(void) {
    nominal_us   = 0;
    bit_count    = 0;
    half_pending = false;
    memset(bit_buf, 0, sizeof(bit_buf));
}

// Process one edge interval through the biphase mark state machine.
static void decode_one(uint32_t interval) {
    if (nominal_us == 0) {
        // Hunting: seed nominal from first plausible interval.
        // Valid range: 30fps low (156us) to 24fps high (325us).
        if (interval >= 156u && interval <= 325u) {
            nominal_us = interval;
            bit_count  = 0;
            memset(bit_buf, 0, sizeof(bit_buf));
        }
        return;
    }

    uint32_t lo  = nominal_us * 75u  / 100u;
    uint32_t mid = nominal_us + (nominal_us >> 1);  // 1.5x: threshold between 1-bit and 0-bit

    // Reject if too short (glitch) or way too long (dropout/silence).
    if (interval < lo || interval > nominal_us * 250u / 100u) {
        reset_decoder();
        return;
    }

    bool pushed = false;

    if (half_pending) {
        if (interval <= mid) {
            // Second short half confirms a 1-bit.
            // Update nominal as IIR average of both halves to track CDJ pitch.
            nominal_us   = (nominal_us * 7u + ((half_interval + interval) >> 1)) >> 3;
            push_bit(1);
            half_pending = false;
            pushed       = true;
        } else {
            // Expected second short half, got long: we paired halves across a
            // bit boundary. The long interval is a whole 0-bit, so realign on
            // it and discard the bits collected while out of step.
            half_pending = false;
            nominal_us   = (nominal_us * 7u + (interval >> 1)) >> 3;
            bit_count    = 0;
            push_bit(0);
            pushed       = true;
        }
    } else {
        if (interval <= mid) {
            // First short half of a potential 1-bit; wait for confirmation.
            half_pending  = true;
            half_interval = interval;
        } else {
            // Long interval: a 0-bit. Nominal = half of this full-bit period.
            nominal_us = (nominal_us * 7u + (interval >> 1)) >> 3;
            push_bit(0);
            pushed = true;
        }
    }

    if (pushed && bit_count == 80) {
        try_publish();   // does nothing unless the sync word is at the end
    }
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void ltc_init(uint8_t pin, uint32_t signal_timeout_ms) {
    v_timeout = signal_timeout_ms;
    reset_decoder();
    pinMode(pin, INPUT);
    attachInterrupt(digitalPinToInterrupt(pin), ltc_isr_edge, CHANGE);
}

bool ltc_get_frame(LTCFrame *out) {
    while (edge_read != edge_write) {
        uint32_t interval = edge_buf[edge_read];
        edge_read = (edge_read + 1u) & EDGE_BUF_MASK;
        decode_one(interval);
    }

    if (!v_ready) return false;

    noInterrupts();
    *out    = (LTCFrame){ v_frame.hours, v_frame.minutes, v_frame.seconds,
                          v_frame.frames, v_frame.fps, v_frame.drop_frame };
    v_ready = false;
    interrupts();
    return true;
}

bool ltc_signal_valid(void) {
    return (uint32_t)(millis() - v_last_ms) < v_timeout;
}
