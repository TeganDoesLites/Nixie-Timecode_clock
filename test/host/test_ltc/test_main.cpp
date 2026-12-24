// PC tests for the LTC decoder and flywheel: pio test -e host
#include <stdlib.h>
#include <unity.h>
#include "ltc_decoder.h"
#include "flywheel.h"

void setUp(void) {}
void tearDown(void) {}

// --- Signal generator -------------------------------------------------------
static uint32_t buf[400000];
static int      n_edges;
static double   clock_exact;
static uint32_t clock_int;

static void gen_reset(void) { n_edges = 0; clock_exact = 0; clock_int = 0; srand(1); }

static void edge(double us, int jitter) {
    clock_exact += us;
    uint32_t t = (uint32_t)(clock_exact + 0.5);
    if (jitter) t = (uint32_t)((int)t + rand() % (2 * jitter + 1) - jitter);
    buf[n_edges++] = t - clock_int;
    clock_int = t;
}

static void gen_frame(Timecode t, bool df, double rate, int jitter) {
    uint8_t b[80] = {0};
    const int field[8][3] = {
        {0, 4, t.f % 10}, {8, 2, t.f / 10}, {16, 4, t.s % 10}, {24, 3, t.s / 10},
        {32, 4, t.m % 10}, {40, 3, t.m / 10}, {48, 4, t.h % 10}, {56, 2, t.h / 10}};
    for (int k = 0; k < 8; k++)
        for (int i = 0; i < field[k][1]; i++) b[field[k][0] + i] = (field[k][2] >> i) & 1;
    for (int u = 4; u < 64; u += 8)                    // random user bits
        for (int i = 0; i < 4; i++) b[u + i] = rand() & 1;
    b[10] = df;
    // Sync word, bits 64-79: 0011 1111 1111 1101.
    for (int i = 66; i < 78; i++) b[i] = 1;
    b[79] = 1;
    double half = 1e6 / (rate * 160.0);
    for (int i = 0; i < 80; i++) {
        if (b[i]) { edge(half, jitter); edge(half, jitter); }
        else      edge(2 * half, jitter);
    }
}

static Timecode next_tc(Timecode t, int fps, bool df) {
    if (++t.f < fps) return t;
    t.f = 0;
    if (++t.s == 60) {
        t.s = 0;
        if (++t.m == 60) { t.m = 0; t.h = (uint8_t)((t.h + 1) % 24); }
        if (df && t.m % 10) t.f = 2;
    }
    return t;
}

static bool equals(const Timecode &a, const LTCFrame &f) {
    return a.h == f.hours && a.m == f.minutes && a.s == f.seconds && a.f == f.frames;
}

// --- Decoder ----------------------------------------------------------------
static void run_decoder(double rate, int fps, bool df, double speed, int jitter) {
    static Timecode sent[200];
    gen_reset();
    Timecode t = {10, 0, 58, 0};
    for (int k = 0; k < 120; k++) { sent[k] = t; gen_frame(t, df, rate * speed, jitter); t = next_tc(t, fps, df); }

    for (int start = 0; start < 160; start += 7) {     // join mid-stream
        LtcDecoder d;
        LTCFrame f;
        int got = 0, at = 0;
        for (int i = start; i < n_edges; i++) {
            if (!d.feed(buf[i], &f)) continue;
            while (at < 120 && !equals(sent[at], f)) at++;
            TEST_ASSERT_TRUE_MESSAGE(at < 120, "wrong or out-of-order value");
            got++;
        }
        TEST_ASSERT_TRUE(got >= 115);
    }
}

static void test_decode_rates(void) {
    run_decoder(24, 24, false, 1.0, 6);
    run_decoder(25, 25, false, 1.0, 6);
    run_decoder(30, 30, false, 1.0, 6);
    run_decoder(30000.0 / 1001, 30, true, 1.0, 6);
}

static void test_decode_off_speed(void) {
    run_decoder(25, 25, false, 1.05, 4);
    run_decoder(25, 25, false, 0.95, 4);
}

static void test_flush_final_frame(void) {
    gen_reset();
    Timecode t = {1, 2, 3, 4};
    gen_frame(t, false, 25, 0);
    Timecode last = next_tc(t, 25, false);
    gen_frame(last, false, 25, 0);
    n_edges--;                                  // source stops: no closing edge
    LtcDecoder d;
    LTCFrame f;
    for (int i = 0; i < n_edges; i++) d.feed(buf[i], &f);
    TEST_ASSERT_TRUE(d.flush(&f));
    TEST_ASSERT_TRUE(equals(last, f));
    TEST_ASSERT_FALSE(d.flush(&f));
}

static void test_noise_never_wrong(void) {
    static Timecode sent[300];
    gen_reset();
    Timecode t = {23, 59, 55, 0};
    for (int k = 0; k < 300; k++) { sent[k] = t; gen_frame(t, false, 30, 3); t = next_tc(t, 30, false); }
    for (int i = 500; i < n_edges; i += 997) buf[i] = 20 + (uint32_t)(rand() % 2000);
    LtcDecoder d;
    LTCFrame f;
    int got = 0, wrong = 0;
    for (int i = 0; i < n_edges; i++) {
        if (!d.feed(buf[i], &f)) continue;
        bool found = false;
        for (int k = 0; k < 300; k++) found = found || equals(sent[k], f);
        if (found) got++; else wrong++;
    }
    TEST_ASSERT_EQUAL(0, wrong);
    TEST_ASSERT_TRUE(got > 150);
}

// --- Flywheel ----------------------------------------------------------------
struct Rig {
    Flywheel fly;
    uint32_t us;
    uint32_t period;
    bool df;
    int fps;
    Rig(int rate, bool drop = false) : us(1000000), period(1000000 / rate), df(drop), fps(rate) {}
    void frame(Timecode t) {
        us += period;
        LTCFrame f = {t.h, t.m, t.s, t.f, (LTCFrameRate)fps, df, us};
        fly.tick(false, us, us / 1000);
        fly.onFrame(f, us, us / 1000);
    }
    // Returns the next timecode after sending `count` frames from t.
    Timecode play(Timecode t, int count) {
        for (int i = 0; i < count; i++) { frame(t); t = next_tc(t, fps, df); }
        return t;
    }
    void silence(uint32_t ms) {
        for (uint32_t i = 0; i < ms; i++) { us += 1000; fly.tick(true, us, us / 1000); }
    }
};

static void expect_shows(Flywheel &fly, Timecode want) {
    Timecode got;
    TEST_ASSERT_TRUE(fly.display(&got));
    TEST_ASSERT_EQUAL(want.h, got.h);
    TEST_ASSERT_EQUAL(want.m, got.m);
    TEST_ASSERT_EQUAL(want.s, got.s);
    TEST_ASSERT_EQUAL(want.f, got.f);
}

static void test_locks_after_three_frames(void) {
    Rig r(30);
    Timecode t = r.play({1, 0, 0, 0}, 2), shown;
    TEST_ASSERT_EQUAL(FLY_LOCKING, r.fly.state());
    TEST_ASSERT_FALSE(r.fly.display(&shown));
    t = r.play(t, 1);
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    expect_shows(r.fly, t);                     // one ahead of the last frame
}

static void test_rate_confirmed_by_rollover(void) {
    const int rates[3] = {24, 25, 30};
    for (int i = 0; i < 3; i++) {
        Rig r(rates[i]);
        Timecode t = r.play({1, 0, 0, 0}, 10);
        TEST_ASSERT_FALSE(r.fly.fpsConfirmed());
        r.play(t, rates[i]);
        TEST_ASSERT_TRUE(r.fly.fpsConfirmed());
        TEST_ASSERT_EQUAL(rates[i], r.fly.fps());
        TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    }
}

static void test_wrong_hint_corrects_without_unlocking(void) {
    Rig r(24);
    Timecode t = {1, 0, 0, 0};
    for (int i = 0; i < 60; i++) {
        r.us += r.period;
        LTCFrame f = {t.h, t.m, t.s, t.f, LTC_FPS_25, false, r.us};
        r.fly.onFrame(f, r.us, r.us / 1000);
        if (i > 2) TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
        t = next_tc(t, 24, false);
    }
    TEST_ASSERT_EQUAL(24, r.fly.fps());
}

static void test_drop_frame_minute_and_midnight(void) {
    Rig r(30, true);
    Timecode t = r.play({23, 59, 58, 0}, 120);  // across midnight
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    expect_shows(r.fly, t);
    t = r.play({0, 0, 59, 20}, 10);             // across a dropped minute
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    expect_shows(r.fly, {0, 1, 0, 2});
}

static void test_one_bad_frame_ignored(void) {
    Rig r(25);
    Timecode t = r.play({1, 0, 0, 0}, 10);
    r.frame({17, 33, 44, 5});                   // garbage in place of one frame
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    t = next_tc(t, 25, false);
    expect_shows(r.fly, t);
    t = r.play(t, 3);
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    expect_shows(r.fly, t);
}

static void test_jump_after_three_frames(void) {
    Rig r(25);
    r.play({1, 0, 0, 0}, 10);
    Timecode t = r.play({5, 30, 0, 0}, 3);
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    expect_shows(r.fly, t);
}

static void test_stop_holds_last_received(void) {
    Rig r(25);
    r.play({1, 0, 0, 0}, 10);
    r.silence(5);
    TEST_ASSERT_EQUAL(FLY_HOLD, r.fly.state());
    expect_shows(r.fly, {1, 0, 0, 9});          // no +1 while held
}

static void test_freewheel_then_returns_to_last(void) {
    Rig r(25);
    r.fly.settings.freewheel_on_loss = true;
    r.play({1, 0, 0, 0}, 10);
    r.silence(500);
    TEST_ASSERT_EQUAL(FLY_FREEWHEEL, r.fly.state());
    Timecode shown;
    TEST_ASSERT_TRUE(r.fly.display(&shown));
    TEST_ASSERT_TRUE(shown.s == 0 && shown.f >= 21 && shown.f <= 23);   // ~12 on
    r.silence(600);
    TEST_ASSERT_EQUAL(FLY_HOLD, r.fly.state());
    expect_shows(r.fly, {1, 0, 0, 9});
}

static void test_freewheel_rejoins_source(void) {
    Rig r(25);
    r.fly.settings.freewheel_on_loss = true;
    Timecode t = r.play({1, 0, 0, 0}, 10);
    for (int i = 0; i < 10; i++) {              // source keeps going, we hear nothing
        r.us += r.period;
        r.fly.tick(true, r.us, r.us / 1000);
        t = next_tc(t, 25, false);
    }
    t = r.play(t, 4);
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    expect_shows(r.fly, t);
}

static void test_hold_expires_and_new_time_replaces_it(void) {
    Rig r(30);
    r.fly.settings.hold_ms = 2000;
    r.play({1, 0, 10, 0}, 10);
    r.silence(100);
    Timecode t = r.play({5, 30, 0, 0}, 2);      // two frames are not enough
    TEST_ASSERT_EQUAL(FLY_HOLD, r.fly.state());
    expect_shows(r.fly, {1, 0, 10, 9});
    t = r.play(t, 1);
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    expect_shows(r.fly, t);
    r.silence(2500);
    TEST_ASSERT_EQUAL(FLY_NO_SIGNAL, r.fly.state());
}

static void test_repeated_frame_is_a_pause(void) {
    Rig r(25);
    r.play({1, 0, 0, 0}, 10);
    for (int i = 0; i < 20; i++) r.frame({1, 0, 0, 9});
    TEST_ASSERT_EQUAL(FLY_HOLD, r.fly.state());
    expect_shows(r.fly, {1, 0, 0, 9});
}

static void test_lost_frame_keeps_lock(void) {
    for (int freewheel = 0; freewheel < 2; freewheel++) {
        Rig r(25);
        r.fly.settings.freewheel_on_loss = freewheel;
        Timecode t = r.play({1, 0, 0, 0}, 10);
        for (int i = 0; i < 40; i++) {          // one frame lost, edges present
            r.us += r.period;
            r.fly.tick(false, r.us, r.us / 1000);
            TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
            t = next_tc(t, 25, false);
            t = r.play(t, 1);
            TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
        }
        expect_shows(r.fly, t);
    }
}

static void test_dropout_does_not_confirm_rate(void) {
    Rig r(30);
    r.fly.settings.freewheel_on_loss = true;
    r.play({1, 0, 0, 10}, 15);                  // frames 10 to 24
    for (int i = 0; i < 5; i++) {               // frames 25 to 29 lost
        r.us += r.period;
        r.fly.tick(true, r.us, r.us / 1000);
    }
    r.frame({1, 0, 1, 0});
    TEST_ASSERT_EQUAL(FLY_LOCKED, r.fly.state());
    TEST_ASSERT_FALSE(r.fly.fpsConfirmed());
}

// The tube care logic then treats this like a stopped source.
static void test_long_pause_stops_showing(void) {
    Rig r(25);
    r.fly.settings.hold_ms = 2000;
    r.play({1, 0, 0, 0}, 10);
    for (int i = 0; i < 90; i++) r.frame({1, 0, 0, 9});
    Timecode shown;
    TEST_ASSERT_FALSE(r.fly.display(&shown));
}

static void test_detects_pulldown(void) {
    Rig r(30);
    r.period = 33367;
    r.play({1, 0, 0, 0}, 200);
    TEST_ASSERT_TRUE(r.fly.pulledDown());
    Rig s(30);
    s.period = 33333;
    s.play({1, 0, 0, 0}, 200);
    TEST_ASSERT_FALSE(s.fly.pulledDown());
}

// --- Scrubbing ---------------------------------------------------------------
// Frames from one timecode on, with a speed for each.
static Timecode sent_s[600];
static int      n_sent;

static void gen_run(Timecode t, int frames, int fps, double speed_from, double speed_to) {
    for (int k = 0; k < frames; k++) {
        double speed = speed_from + (speed_to - speed_from) * k / frames;
        sent_s[n_sent++] = t;
        gen_frame(t, false, fps * speed, 1);
        t = next_tc(t, fps, false);
    }
}

// Playing backwards is the same intervals in the opposite order.
static void reverse_edges(int from, int to) {
    for (int i = from, j = to - 1; i < j; i++, j--) {
        uint32_t x = buf[i]; buf[i] = buf[j]; buf[j] = x;
    }
}

struct Result { int got, wrong, rev; };

static Result decode_all(void) {
    LtcDecoder d;
    LTCFrame f;
    Result r = {0, 0, 0};
    for (int i = 0; i < n_edges; i++) {
        if (!d.feed(buf[i], &f)) continue;
        bool found = false;
        for (int k = 0; k < n_sent; k++) found = found || equals(sent_s[k], f);
        if (!found) r.wrong++;
        else { r.got++; if (f.reverse) r.rev++; }
    }
    return r;
}

static void test_reverse(void) {
    const int rates[3] = {24, 25, 30};
    for (int i = 0; i < 3; i++) {
        gen_reset(); n_sent = 0;
        gen_run({10, 0, 58, 0}, 120, rates[i], 1, 1);
        reverse_edges(0, n_edges);
        Result r = decode_all();
        TEST_ASSERT_EQUAL(0, r.wrong);
        TEST_ASSERT_TRUE(r.got >= 115);
        TEST_ASSERT_EQUAL(r.got, r.rev);
    }
}

static void test_speed_range_both_directions(void) {
    const double speeds[6] = {0.1, 0.25, 0.5, 2.0, 3.0, 4.0};
    for (int i = 0; i < 6; i++) {
        for (int back = 0; back < 2; back++) {
            gen_reset(); n_sent = 0;
            gen_run({1, 2, 3, 0}, 60, 30, speeds[i], speeds[i]);
            if (back) reverse_edges(0, n_edges);
            Result r = decode_all();
            TEST_ASSERT_EQUAL(0, r.wrong);
            TEST_ASSERT_TRUE(r.got >= 55);
        }
    }
}

static void test_speed_ramps(void) {
    const double ramps[4][2] = {{0.2, 2.0}, {2.0, 0.2}, {1.0, 4.0}, {4.0, 1.0}};
    for (int i = 0; i < 4; i++) {
        gen_reset(); n_sent = 0;
        gen_run({1, 2, 3, 0}, 200, 25, ramps[i][0], ramps[i][1]);
        Result r = decode_all();
        TEST_ASSERT_EQUAL(0, r.wrong);
        TEST_ASSERT_TRUE(r.got >= 180);
    }
}

// Forwards, then backwards from partway through a frame, then forwards.
static void test_direction_changes_mid_frame(void) {
    static uint32_t tape[40000];
    gen_reset(); n_sent = 0;
    gen_run({1, 2, 3, 0}, 100, 30, 1, 1);
    int n = n_edges;
    for (int i = 0; i < n; i++) tape[i] = buf[i];
    int turn1 = n / 2 + 37, turn2 = n / 4 + 11;
    n_edges = 0;
    for (int i = 0; i < turn1; i++)      buf[n_edges++] = tape[i];
    for (int i = turn1 - 1; i >= turn2; i--) buf[n_edges++] = tape[i];
    for (int i = turn2; i < n; i++)      buf[n_edges++] = tape[i];
    Result r = decode_all();
    TEST_ASSERT_EQUAL(0, r.wrong);
    TEST_ASSERT_TRUE(r.got >= 110);
    TEST_ASSERT_TRUE(r.rev >= 15);
}

// Decoder into flywheel, checking that nothing shown was never sent.
static void play_edges(Flywheel &fly, LtcDecoder &d, uint32_t &us, int from, int to) {
    LTCFrame f;
    for (int i = from; i < to; i++) {
        us += buf[i];
        fly.tick(false, us, us / 1000);
        if (d.feed(buf[i], &f)) fly.onFrame(f, us, us / 1000);
    }
}

static void test_shuttle_shows_reverse_then_relocks(void) {
    gen_reset(); n_sent = 0;
    gen_run({1, 2, 3, 0}, 60, 30, 1, 1);
    int forward = n_edges;
    gen_run({1, 2, 5, 0}, 40, 30, 1, 1);
    int back = n_edges;
    reverse_edges(forward, back);
    gen_run({1, 2, 9, 0}, 20, 30, 1, 1);

    Flywheel fly;
    LtcDecoder d;
    uint32_t us = 1000000;
    Timecode shown;
    play_edges(fly, d, us, 0, forward);
    TEST_ASSERT_EQUAL(FLY_LOCKED, fly.state());
    play_edges(fly, d, us, forward, back);
    TEST_ASSERT_EQUAL(FLY_SHUTTLE, fly.state());
    TEST_ASSERT_TRUE(fly.reverse());
    TEST_ASSERT_TRUE(fly.display(&shown));
    TEST_ASSERT_EQUAL(5, shown.s);
    TEST_ASSERT_TRUE(shown.f <= 2);
    fly.tick(true, us + 100000, us / 1000 + 100);       // platter stops
    TEST_ASSERT_EQUAL(FLY_HOLD, fly.state());
    TEST_ASSERT_TRUE(fly.reverse());
    play_edges(fly, d, us, back, n_edges);
    TEST_ASSERT_EQUAL(FLY_LOCKED, fly.state());
    TEST_ASSERT_FALSE(fly.reverse());
}

static void test_shuttle_fast_forward(void) {
    gen_reset(); n_sent = 0;
    gen_run({1, 2, 3, 0}, 90, 30, 2.5, 2.5);
    Flywheel fly;
    LtcDecoder d;
    uint32_t us = 1000000;
    Timecode shown;
    play_edges(fly, d, us, 0, n_edges);
    TEST_ASSERT_EQUAL(FLY_SHUTTLE, fly.state());
    TEST_ASSERT_UINT16_WITHIN(5, 250, fly.speedPercent());
    TEST_ASSERT_TRUE(fly.display(&shown));
    TEST_ASSERT_EQUAL(30, fly.fps());
    TEST_ASSERT_EQUAL(5, shown.s);
}

static void test_shuttle_ignores_one_stray_frame(void) {
    Rig r(30);
    r.play({1, 0, 0, 0}, 10);
    LTCFrame f = {1, 0, 0, 8, LTC_FPS_30_NDF, false, r.us, true, 0};
    r.fly.onFrame(f, r.us, r.us / 1000);
    TEST_ASSERT_EQUAL(FLY_SHUTTLE, r.fly.state());
    LTCFrame stray = {17, 33, 44, 5, LTC_FPS_30_NDF, false, r.us, true, 0};
    r.fly.onFrame(stray, r.us, r.us / 1000);
    expect_shows(r.fly, {1, 0, 0, 8});
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_decode_rates);
    RUN_TEST(test_decode_off_speed);
    RUN_TEST(test_flush_final_frame);
    RUN_TEST(test_noise_never_wrong);
    RUN_TEST(test_locks_after_three_frames);
    RUN_TEST(test_rate_confirmed_by_rollover);
    RUN_TEST(test_wrong_hint_corrects_without_unlocking);
    RUN_TEST(test_drop_frame_minute_and_midnight);
    RUN_TEST(test_one_bad_frame_ignored);
    RUN_TEST(test_jump_after_three_frames);
    RUN_TEST(test_stop_holds_last_received);
    RUN_TEST(test_freewheel_then_returns_to_last);
    RUN_TEST(test_freewheel_rejoins_source);
    RUN_TEST(test_hold_expires_and_new_time_replaces_it);
    RUN_TEST(test_repeated_frame_is_a_pause);
    RUN_TEST(test_lost_frame_keeps_lock);
    RUN_TEST(test_detects_pulldown);
    RUN_TEST(test_dropout_does_not_confirm_rate);
    RUN_TEST(test_long_pause_stops_showing);
    RUN_TEST(test_reverse);
    RUN_TEST(test_speed_range_both_directions);
    RUN_TEST(test_speed_ramps);
    RUN_TEST(test_direction_changes_mid_frame);
    RUN_TEST(test_shuttle_shows_reverse_then_relocks);
    RUN_TEST(test_shuttle_fast_forward);
    RUN_TEST(test_shuttle_ignores_one_stray_frame);
    return UNITY_END();
}
