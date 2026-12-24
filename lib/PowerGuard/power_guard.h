#pragma once
#include <stdint.h>

// Decides from the input voltage whether the clock has lost power and is
// running down the hold-up capacitor. No Arduino dependency.

#define POWER_GOOD_MV  10500u
#define POWER_LOST_MV  9500u
#define POWER_SAMPLES  5u        // readings in a row before believing one

enum PowerState {
    POWER_UNSEEN,   // input never seen: on USB, or no divider fitted
    POWER_GOOD,
    POWER_LOST      // save while the capacitor lasts
};

class PowerGuard {
public:
    PowerGuard() : state_(POWER_UNSEEN), count_(0) {}
    PowerState update(uint32_t vin_mv) {
        bool change = state_ == POWER_GOOD ? vin_mv < POWER_LOST_MV
                                           : vin_mv >= POWER_GOOD_MV;
        count_ = change ? (uint8_t)(count_ + 1u) : 0;
        if (count_ >= POWER_SAMPLES) {
            state_ = state_ == POWER_GOOD ? POWER_LOST : POWER_GOOD;
            count_ = 0;
        }
        return state_;
    }

private:
    PowerState state_;
    uint8_t    count_;
};
