#pragma once
#include <stdint.h>
#include <stdbool.h>

// Shared LTC types. No Arduino dependency, so PC tests can use them.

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
    LTCFrameRate fps;        // provisional: guessed from pulse length
    bool         drop_frame;
    uint32_t     end_us;     // time of the edge that completed the frame
} LTCFrame;
