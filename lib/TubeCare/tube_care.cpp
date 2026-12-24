#include <string.h>
#include "tube_care.h"

void TubeUsage::reset() { memset(ms_, 0, sizeof(ms_)); }

void TubeUsage::add(const uint8_t cathode[NIXIE_TUBE_COUNT], uint32_t ms) {
    for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++)
        if (cathode[t] < NIXIE_CATHODES_PER_TUBE) ms_[t][cathode[t]] += ms;
}

uint8_t TubeUsage::leastUsed(uint8_t tube) const {
    uint8_t best = 0;
    for (uint8_t c = 1; c < NIXIE_CATHODES_PER_TUBE; c++)
        if (ms_[tube][c] < ms_[tube][best]) best = c;
    return best;
}

uint8_t TubeUsage::mostNeeded(uint8_t tube, uint8_t percent) const {
    uint64_t total = 0;
    for (uint8_t c = 0; c < NIXIE_CATHODES_PER_TUBE; c++) total += ms_[tube][c];
    uint8_t c = leastUsed(tube);
    return ms_[tube][c] < total * percent / 100u ? c : NIXIE_BLANK;
}

TubeCare::TubeCare() : mode_(CARE_WAIT), started_(false), since_ms_(0) {
    settings.wait_ms         = 300000;
    settings.step_ms         = 500;
    settings.target_percent  = 2;
    settings.sleep_when_done = true;
    memset(cathode_, NIXIE_BLANK, sizeof(cathode_));
}

// Chooses the next cathodes. False when every tube has caught up.
bool TubeCare::pick(const TubeUsage &usage, uint32_t now_ms) {
    since_ms_ = now_ms;
    bool any = false;
    for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++) {
        cathode_[t] = usage.mostNeeded(t, settings.target_percent);
        any = any || cathode_[t] != NIXIE_BLANK;
    }
    return any;
}

CareMode TubeCare::update(bool showing, uint32_t now_ms, const TubeUsage &usage) {
    if (!started_) {
        started_  = true;
        since_ms_ = now_ms;
    }
    if (showing) return mode_ = CARE_CLOCK;

    bool start = mode_ == CARE_CLOCK ||
                 (mode_ == CARE_WAIT && now_ms - since_ms_ >= settings.wait_ms);
    bool step  = (mode_ == CARE_PREVENT || mode_ == CARE_CYCLE) &&
                 now_ms - since_ms_ >= settings.step_ms;
    // Changing the setting takes effect while already caught up.
    if (mode_ == CARE_SLEEP && !settings.sleep_when_done) start = true;
    if (!start && !step) return mode_;

    if (pick(usage, now_ms)) {
        mode_ = CARE_PREVENT;
    } else if (settings.sleep_when_done) {
        mode_ = CARE_SLEEP;
    } else {
        mode_ = CARE_CYCLE;
        for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++) cathode_[t] = usage.leastUsed(t);
    }
    return mode_;
}
