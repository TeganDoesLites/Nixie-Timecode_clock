// PC tests for tube frames, cathode usage, sleep and command parsing.
#include <string.h>
#include <unity.h>
#include "nixie_frame.h"
#include "tube_care.h"
#include "parse_uint.h"

void setUp(void) {}
void tearDown(void) {}

static int lit_count(const uint8_t *buf) {
    int n = 0;
    for (int i = 0; i < 128; i++) n += ((buf[i / 8] >> (i % 8)) & 1) == HV5530_LIT_BIT;
    return n;
}
static bool is_lit(const uint8_t *buf, int i) { return ((buf[i / 8] >> (i % 8)) & 1) == HV5530_LIT_BIT; }

static void fill(uint8_t *c, uint8_t v) { memset(c, v, NIXIE_TUBE_COUNT); }

static void test_frame_bits(void) {
    uint8_t c[8], buf[NIXIE_FRAME_BYTES];
    fill(c, NIXIE_BLANK);
    nixie_pack(c, false, buf);
    TEST_ASSERT_EQUAL(0, lit_count(buf));
    c[0] = 3;
    c[7] = NIXIE_COMMA_RIGHT;
    nixie_pack(c, true, buf);
    TEST_ASSERT_EQUAL(5, lit_count(buf));
    TEST_ASSERT_TRUE(is_lit(buf, 3));
    TEST_ASSERT_TRUE(is_lit(buf, 95));
    TEST_ASSERT_TRUE(is_lit(buf, 96) && is_lit(buf, 97) && is_lit(buf, 98));
}

static void test_usage_counts(void) {
    static TubeUsage u;
    u.reset();
    uint8_t c[8];
    fill(c, NIXIE_BLANK);
    c[2] = 5;
    u.add(c, 1000);
    u.add(c, 500);
    TEST_ASSERT_EQUAL(1500, (int)u.litMs(2, 5));
    TEST_ASSERT_EQUAL(0, (int)u.litMs(2, 4));
    TEST_ASSERT_EQUAL(NIXIE_BLANK, u.mostNeeded(0, 2));   // never used
    TEST_ASSERT_NOT_EQUAL(NIXIE_BLANK, u.mostNeeded(2, 2));
    TEST_ASSERT_EQUAL(NIXIE_BLANK, u.mostNeeded(2, 0));
}

// An hour of a tens-of-frames tube: only 0, 1 and 2 were used.
static void worn(TubeUsage &u) {
    u.reset();
    uint8_t c[8];
    for (uint8_t d = 0; d < 3; d++) { fill(c, d); u.add(c, 1200000); }
}

// Runs the care logic as main.cpp does, until it leaves CARE_PREVENT.
static CareMode run(TubeCare &care, TubeUsage &u, uint32_t &now) {
    CareMode m = care.update(false, now, u);
    for (int i = 0; i < 100000 && m == CARE_PREVENT; i++) {
        uint8_t c[8];
        memcpy(c, care.cathodes(), sizeof(c));
        now += 500;
        u.add(c, 500);
        m = care.update(false, now, u);
    }
    return m;
}

static void test_prevention_catches_up_then_sleeps(void) {
    static TubeUsage u;
    worn(u);
    TubeCare care;
    uint32_t now = 1000;
    TEST_ASSERT_EQUAL(CARE_CLOCK, care.update(true, now, u));
    TEST_ASSERT_EQUAL(CARE_PREVENT, care.update(false, now, u));   // no extra wait
    TEST_ASSERT_EQUAL(CARE_SLEEP, run(care, u, now));
    for (int t = 0; t < 8; t++) {
        uint64_t total = 0;
        for (int c = 0; c < 12; c++) total += u.litMs(t, c);
        for (int c = 0; c < 12; c++) TEST_ASSERT_TRUE(u.litMs(t, c) >= total * 2 / 100);
    }
    TEST_ASSERT_EQUAL(CARE_CLOCK, care.update(true, now, u));      // wakes
}

static void test_cycle_instead_of_sleep(void) {
    static TubeUsage u;
    worn(u);
    TubeCare care;
    care.settings.sleep_when_done = false;
    uint32_t now = 0;
    care.update(true, now, u);
    TEST_ASSERT_EQUAL(CARE_CYCLE, run(care, u, now));
    TEST_ASSERT_TRUE(care.cathodes()[0] < 12);
}

static void test_waits_after_power_up(void) {
    static TubeUsage u;
    u.reset();
    TubeCare care;
    care.settings.wait_ms = 30000;
    TEST_ASSERT_EQUAL(CARE_WAIT, care.update(false, 100, u));
    TEST_ASSERT_EQUAL(CARE_WAIT, care.update(false, 30099, u));
    TEST_ASSERT_EQUAL(CARE_SLEEP, care.update(false, 30100, u));   // nothing to do
}

static void test_parse_uint(void) {
    uint32_t n = 7;
    TEST_ASSERT_TRUE(parse_uint("3600", 3600, &n));
    TEST_ASSERT_EQUAL(3600, n);
    const char *bad[] = {"", "abc", "-1", "12x", " 5", "3601", "99999999999"};
    for (int i = 0; i < 7; i++) TEST_ASSERT_FALSE(parse_uint(bad[i], 3600, &n));
    TEST_ASSERT_FALSE(parse_uint("9", 5, &n));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_frame_bits);
    RUN_TEST(test_usage_counts);
    RUN_TEST(test_prevention_catches_up_then_sleeps);
    RUN_TEST(test_cycle_instead_of_sleep);
    RUN_TEST(test_waits_after_power_up);
    RUN_TEST(test_parse_uint);
    return UNITY_END();
}
