#pragma once
#include <stdint.h>
#include <stdbool.h>

// SMPTE 12M Linear Timecode biphase mark decoder.
// Edge timing is measured via micros() - portable across all Arduino platforms.
// The interrupt is attached internally by ltc_init(); caller just provides the pin.
// All decoding runs in ltc_get_frame() from loop() - never in ISR context.

typedef enum {
    LTC_FPS_UNKNOWN = 0,
    LTC_FPS_24      = 24,
    LTC_FPS_25      = 25,
    LTC_FPS_30_NDF  = 30,
    LTC_FPS_30_DF   = 31    // nominal fps is 30; drop_frame flag is set in LTCFrame
} LTCFrameRate;

typedef struct {
    uint8_t      hours;
    uint8_t      minutes;
    uint8_t      seconds;
    uint8_t      frames;
    LTCFrameRate fps;
    bool         drop_frame;
} LTCFrame;

// pin: interrupt-capable GPIO connected to LTC signal (after comparator frontend).
// signal_timeout_ms: ms without a valid frame before ltc_signal_valid() returns false.
void ltc_init(uint8_t pin, uint32_t signal_timeout_ms);

// Called internally via attachInterrupt - exposed so callers can wire a wrapper if needed.
void ltc_isr_edge(void);

// Call from loop(). Drains the edge buffer and runs the biphase decode state machine.
// Returns true and fills *out if a new complete frame is available since the last call.
bool ltc_get_frame(LTCFrame *out);

// Returns true if a valid frame was received within the configured timeout window.
bool ltc_signal_valid(void);
