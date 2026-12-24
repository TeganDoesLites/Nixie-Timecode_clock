#pragma once
#include <stdint.h>
#include "nixie_frame.h"

// Cathode poisoning prevention and sleep. No Arduino dependency.

// Lit time of every cathode on every tube.
class TubeUsage {
public:
    TubeUsage() { reset(); }
    void reset();
    void add(const uint8_t cathode[NIXIE_TUBE_COUNT], uint32_t ms);
    uint64_t litMs(uint8_t tube, uint8_t cathode) const { return ms_[tube][cathode]; }
    void setLitMs(uint8_t tube, uint8_t cathode, uint64_t ms) { ms_[tube][cathode] = ms; }

    // The cathode furthest below `percent` of its tube's total, or NIXIE_BLANK
    // if none is below it.
    uint8_t mostNeeded(uint8_t tube, uint8_t percent) const;
    uint8_t leastUsed(uint8_t tube) const;

private:
    uint64_t ms_[NIXIE_TUBE_COUNT][NIXIE_CATHODES_PER_TUBE];
};

enum CareMode {
    CARE_CLOCK,     // showing timecode
    CARE_WAIT,      // no timecode since power-up, blank
    CARE_PREVENT,   // lighting under-used cathodes
    CARE_CYCLE,     // caught up, cycling the least used
    CARE_SLEEP      // caught up, everything off
};

struct CareSettings {
    uint32_t wait_ms;          // wait after power-up with no timecode
    uint32_t step_ms;
    uint8_t  target_percent;
    bool     sleep_when_done;
};

class TubeCare {
public:
    TubeCare();
    CareSettings settings;

    // Call every loop. showing = the flywheel has a time to display. The
    // flywheel's hold is the idle time, so prevention starts as soon as it ends.
    CareMode update(bool showing, uint32_t now_ms, const TubeUsage &usage);

    // What to light in CARE_PREVENT and CARE_CYCLE.
    const uint8_t *cathodes() const { return cathode_; }

private:
    bool pick(const TubeUsage &usage, uint32_t now_ms);

    CareMode mode_;
    bool     started_;
    uint32_t since_ms_;      // power-up, or the last step
    uint8_t  cathode_[NIXIE_TUBE_COUNT];
};
