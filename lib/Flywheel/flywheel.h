#pragma once
#include "ltc_types.h"

// Decides what the clock shows: frame lock, freewheel and hold.
// No Arduino dependency.

struct Timecode {
    uint8_t h, m, s, f;
};

enum FlyState {
    FLY_NO_SIGNAL,   // nothing to show
    FLY_LOCKING,     // collecting frames, nothing to show
    FLY_LOCKED,      // following the source
    FLY_FREEWHEEL,   // source lost, still counting
    FLY_HOLD,        // showing the last frame received
    FLY_SHUTTLE      // scrubbing: showing each frame as read
};

struct FlySettings {
    bool     freewheel_on_loss;   // false = hold the last frame at once
    uint32_t freewheel_ms;        // FLY_FOREVER = never give up
    uint32_t hold_ms;             // then back to FLY_NO_SIGNAL
};

#define FLY_FOREVER 0xFFFFFFFFu

class Flywheel {
public:
    Flywheel();
    FlySettings settings;

    void onFrame(const LTCFrame &frame, uint32_t now_us, uint32_t now_ms);
    // Call every loop, after all pending frames. silent = no edges arriving.
    void tick(bool silent, uint32_t now_us, uint32_t now_ms);

    FlyState state() const { return state_; }
    // False when there is nothing to show (no signal, or still locking).
    bool display(Timecode *out) const;

    uint8_t fps() const;                       // 24, 25 or 30
    bool    fpsConfirmed() const { return confirmed_fps_ != 0; }
    bool    dropFrame() const { return df_; }
    bool    pulledDown() const { return pulled_; }   // 23.976 or 29.97
    // Of the last frame trusted. Kept while the source is too fast to read.
    bool     reverse() const { return reverse_; }
    uint16_t speedPercent() const { return speed_; }

private:
    // confirmed_only: once the rate is confirmed, require it at a new second.
    bool isNext(const Timecode &prev, const Timecode &n, bool confirmed_only) const;
    Timecode increment(const Timecode &t) const;
    void accept(const Timecode &n, const LTCFrame &frame, uint32_t now_us);
    void startHold(uint32_t now_ms);
    void startCoast(uint32_t now_ms);
    void measure(uint32_t end_us);
    uint16_t speedOf(const LTCFrame &frame) const;
    bool near(const Timecode &a, const Timecode &b) const;
    void shuttle(const Timecode &n, const LTCFrame &frame, uint32_t now_ms);

    FlyState state_;
    Timecode cur_;           // internal count
    Timecode last_rx_;       // last frame trusted as received
    Timecode cand_;          // possible new position
    uint8_t  cand_count_;
    uint8_t  repeats_;
    uint8_t  bad_run_;
    uint8_t  confirmed_fps_; // 0 until a rollover is seen
    uint8_t  hint_fps_;
    bool     df_;
    bool     pulled_;
    uint32_t period_us_;     // measured frame period
    uint32_t due_us_;        // when the internal count advances by itself
    uint32_t coast_start_ms_;
    uint32_t hold_start_ms_;
    uint32_t meas_start_us_;
    uint32_t meas_last_us_;
    uint16_t meas_count_;
    bool     reverse_;
    uint16_t speed_;         // percent of normal
    uint32_t shuttle_ms_;    // last frame trusted while shuttling
    uint32_t shuttle_end_us_;
};
