#include "flywheel.h"

#define LOCK_FRAMES  3u   // frames in sequence needed to lock or jump
#define BAD_LIMIT    3u   // bad or missing frames before lock is given up
// Longest gap between two frames received one after the other. Above one
// frame at 24 fps, below two at 30 fps.
#define BACK_TO_BACK_US  55000u

static bool same(const Timecode &a, const Timecode &b) {
    return a.h == b.h && a.m == b.m && a.s == b.s && a.f == b.f;
}

static void addSecond(Timecode &t) {
    if (++t.s < 60) return;
    t.s = 0;
    if (++t.m < 60) return;
    t.m = 0;
    if (++t.h >= 24) t.h = 0;
}

// Drop-frame skips numbers 0 and 1 each minute, except every tenth minute.
static uint8_t firstFrame(const Timecode &t, bool df) {
    return (df && t.s == 0 && t.m % 10 != 0) ? 2 : 0;
}

Flywheel::Flywheel() {
    settings.freewheel_on_loss = false;
    settings.freewheel_ms      = 1000;
    settings.hold_ms           = 60000;
    state_ = FLY_NO_SIGNAL;
    cur_ = last_rx_ = cand_ = Timecode();
    cand_count_ = repeats_ = bad_run_ = confirmed_fps_ = 0;
    hint_fps_ = 30;
    df_ = pulled_ = false;
    period_us_ = 33333;
    due_us_ = coast_start_ms_ = hold_start_ms_ = 0;
    meas_start_us_ = meas_last_us_ = 0;
    meas_count_ = 0;
}

uint8_t Flywheel::fps() const {
    return confirmed_fps_ ? confirmed_fps_ : hint_fps_;
}

Timecode Flywheel::increment(const Timecode &t) const {
    Timecode n = t;
    if (n.f + 1u < fps()) {
        n.f++;
    } else {
        addSecond(n);
        n.f = firstFrame(n, df_);
    }
    return n;
}

// Is n the frame after prev? While the rate is unconfirmed, a new second is
// accepted after frame 23 or higher.
bool Flywheel::isNext(const Timecode &prev, const Timecode &n, bool confirmed_only) const {
    if (n.h == prev.h && n.m == prev.m && n.s == prev.s) return n.f == prev.f + 1;
    Timecode t = prev;
    addSecond(t);
    if (n.h != t.h || n.m != t.m || n.s != t.s || n.f != firstFrame(n, df_)) return false;
    if (confirmed_only && confirmed_fps_) return prev.f == confirmed_fps_ - 1;
    return prev.f >= 23;
}

bool Flywheel::display(Timecode *out) const {
    // While running, show one frame ahead: a frame is decoded after it ends.
    switch (state_) {
        case FLY_LOCKED:
        case FLY_FREEWHEEL: *out = increment(cur_); return true;
        case FLY_HOLD:      *out = last_rx_;        return true;
        default:            return false;
    }
}

// Average the frame period over about two seconds of consecutive frames to
// tell 23.976 from 24 and 29.97 from 30.
void Flywheel::measure(uint32_t end_us) {
    uint32_t dt = end_us - meas_last_us_;
    meas_last_us_ = end_us;
    if (dt < 25000u || dt > 50000u) {           // gap: restart
        meas_start_us_ = end_us;
        meas_count_ = 0;
        return;
    }
    period_us_ = (period_us_ * 7u + dt + 4u) / 8u;
    if (++meas_count_ < 60) return;
    uint32_t avg = (end_us - meas_start_us_) / meas_count_;
    uint32_t nominal = 1000000u / fps();
    pulled_ = fps() != 25 && avg > nominal + nominal / 2000u;   // > 0.05% slow
    meas_start_us_ = end_us;
    meas_count_ = 0;
}

void Flywheel::accept(const Timecode &n, const LTCFrame &frame, uint32_t now_us) {
    // A rollover shows the true rate, but only if nothing was missed across it.
    bool adjacent = (uint32_t)(frame.end_us - meas_last_us_) < BACK_TO_BACK_US;
    if (adjacent && n.s != last_rx_.s && isNext(last_rx_, n, false)) {
        uint8_t count = (uint8_t)(last_rx_.f + 1);
        if (count == 24 || count == 25 || count == 30) confirmed_fps_ = count;
    }
    if (confirmed_fps_ && n.f >= confirmed_fps_) confirmed_fps_ = 0;
    df_ = frame.drop_frame;
    measure(frame.end_us);

    cur_ = last_rx_ = n;
    state_ = FLY_LOCKED;
    cand_count_ = repeats_ = bad_run_ = 0;
    due_us_ = now_us + period_us_ + period_us_ / 2u;
}

void Flywheel::startHold(uint32_t now_ms) {
    state_ = FLY_HOLD;
    hold_start_ms_ = now_ms;
    cand_count_ = bad_run_ = 0;
}

void Flywheel::startCoast(uint32_t now_ms) {
    if (state_ == FLY_FREEWHEEL) return;
    state_ = FLY_FREEWHEEL;
    coast_start_ms_ = now_ms;
}

void Flywheel::onFrame(const LTCFrame &frame, uint32_t now_us, uint32_t now_ms) {
    Timecode n = { frame.hours, frame.minutes, frame.seconds, frame.frames };
    hint_fps_ = frame.fps == LTC_FPS_30_DF ? 30 : (uint8_t)frame.fps;

    if (state_ == FLY_LOCKED || state_ == FLY_FREEWHEEL) {
        bool follows = isNext(cur_, n, true);
        if (follows || (state_ == FLY_FREEWHEEL && same(n, cur_))) {
            accept(n, frame, now_us);
            return;
        }
        if (same(n, cur_)) {                    // source is paused
            if (++repeats_ >= 2) {
                last_rx_ = n;
                startHold(now_ms);
            }
            return;
        }
    }

    // Not where we expected: collect frames that agree with each other.
    cand_count_ = (cand_count_ && isNext(cand_, n, false)) ? cand_count_ + 1 : 1;
    cand_ = n;

    if (cand_count_ >= LOCK_FRAMES) {
        confirmed_fps_ = 0;                     // may be a different source
        last_rx_ = n;                           // so a jump is not seen as a rollover
        accept(n, frame, now_us);
        return;
    }

    switch (state_) {
        case FLY_NO_SIGNAL:
            state_ = FLY_LOCKING;
            break;
        case FLY_LOCKED:                        // ride over a bad frame
        case FLY_FREEWHEEL:
            cur_ = increment(cur_);
            due_us_ = now_us + period_us_ + period_us_ / 2u;
            if (++bad_run_ >= BAD_LIMIT && cand_count_ == 1) {
                if (settings.freewheel_on_loss) startCoast(now_ms);
                else startHold(now_ms);
            }
            break;
        default:
            break;
    }
}

void Flywheel::tick(bool silent, uint32_t now_us, uint32_t now_ms) {
    if (state_ == FLY_LOCKING && silent) {
        state_ = FLY_NO_SIGNAL;
        cand_count_ = 0;
        return;
    }

    if (state_ == FLY_LOCKED || state_ == FLY_FREEWHEEL) {
        if (silent) {
            cand_count_ = 0;
            if (!settings.freewheel_on_loss) { startHold(now_ms); return; }
            startCoast(now_ms);
        }
        while ((int32_t)(now_us - due_us_) >= 0) {   // overdue frame
            cur_ = increment(cur_);
            due_us_ += period_us_;
            if (state_ == FLY_LOCKED) {
                // Edges are still arriving: tolerate a couple of lost frames
                // (an LED update can cost one) before giving up on lock.
                if (++bad_run_ >= BAD_LIMIT) {
                    if (settings.freewheel_on_loss) startCoast(now_ms);
                    else { startHold(now_ms); return; }
                }
            }
        }
        if (state_ == FLY_FREEWHEEL && settings.freewheel_ms != FLY_FOREVER &&
            (uint32_t)(now_ms - coast_start_ms_) >= settings.freewheel_ms) {
            startHold(now_ms);
        }
        return;
    }

    if (state_ == FLY_HOLD && (uint32_t)(now_ms - hold_start_ms_) >= settings.hold_ms) {
        state_ = FLY_NO_SIGNAL;
        confirmed_fps_ = 0;
        pulled_ = false;
        cand_count_ = 0;
    }
}
