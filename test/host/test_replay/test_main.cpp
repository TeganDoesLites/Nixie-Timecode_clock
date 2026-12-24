// Replays captured edge intervals through the decoder and flywheel:
// python tools/replay.py <serial log>. Skipped when no capture is given.
#include <stdio.h>
#include <stdlib.h>
#include <unity.h>
#include "ltc_decoder.h"
#include "flywheel.h"

void setUp(void) {}
void tearDown(void) {}

static void test_replay(void) {
    const char *path = getenv("LTC_CAPTURE");
    if (!path) TEST_IGNORE_MESSAGE("set LTC_CAPTURE to replay a capture");
    FILE *f = fopen(path, "r");
    TEST_ASSERT_NOT_NULL(f);
    Flywheel fly;
    LtcDecoder d;
    LTCFrame frame;
    unsigned interval, us = 0, frames = 0;
    while (fscanf(f, "%u", &interval) == 1) {
        us += interval;
        fly.tick(interval > 5000, us, us / 1000);
        if (!d.feed(interval, &frame)) continue;
        frames++;
        fly.onFrame(frame, us, us / 1000);
        printf("%02d:%02d:%02d:%02d %s %u%% state=%d\n", frame.hours, frame.minutes,
               frame.seconds, frame.frames, frame.reverse ? "rev" : "fwd",
               (unsigned)fly.speedPercent(), (int)fly.state());
    }
    fclose(f);
    printf("%u frames\n", frames);
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_replay);
    return UNITY_END();
}
