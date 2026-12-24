// PC tests for the usage log and power detection: pio test -e host
#include <string.h>
#include <unity.h>
#include "usage_store.h"
#include "power_guard.h"

// Flash that behaves like flash: writing only clears bits.
struct FakeFlash : FlashIo {
    uint8_t mem[STORE_BYTES];
    int erases, dirty_writes;
    FakeFlash() : erases(0), dirty_writes(0) { memset(mem, 0xFF, sizeof(mem)); }
    void read(uint32_t o, void *out, uint32_t n) override { memcpy(out, mem + o, n); }
    void writePage(uint32_t o, const void *d, uint32_t n) override {
        const uint8_t *p = (const uint8_t *)d;
        for (uint32_t i = 0; i < n; i++) {
            if (mem[o + i] != 0xFF) dirty_writes++;
            mem[o + i] &= p[i];
        }
    }
    void eraseBlock(uint32_t o) override {
        memset(mem + o, 0xFF, STORE_PAGES_PER_BLOCK * STORE_PAGE_BYTES);
        erases++;
    }
    bool busy() override { return false; }
};

static FakeFlash flash;

void setUp(void) { flash = FakeFlash(); }
void tearDown(void) {}

static uint64_t reload(uint32_t *found) {
    TubeUsage u;
    UsageStore s(flash);
    *found = s.load(u);
    return u.litMs(3, 7);
}

static void test_empty(void) {
    uint32_t found;
    reload(&found);
    TEST_ASSERT_FALSE(found);
}

static void test_newest_wins_across_wraps(void) {
    TubeUsage u;
    UsageStore s(flash);
    s.load(u);
    for (uint32_t i = 1; i <= 3 * STORE_SLOTS + 5; i++) {
        u.setLitMs(3, 7, (uint64_t)i * 1000u);
        s.save(u);
        if (i % 37 == 0) {
            uint32_t found;
            TEST_ASSERT_EQUAL_UINT32(i * 1000u, (uint32_t)reload(&found));
            TEST_ASSERT_TRUE(found);
        }
    }
    TEST_ASSERT_EQUAL(0, flash.dirty_writes);
}

static void test_cut_off_save_keeps_the_one_before(void) {
    TubeUsage u;
    UsageStore s(flash);
    s.load(u);
    u.setLitMs(3, 7, 5000);
    s.save(u);
    memset(flash.mem + STORE_PAGE_BYTES, 0x00, 20);        // half-written page
    uint32_t found;
    TEST_ASSERT_EQUAL_UINT32(5000, (uint32_t)reload(&found));
    UsageStore after(flash);                               // saves past it
    after.load(u);
    u.setLitMs(3, 7, 9000);
    after.save(u);
    TEST_ASSERT_EQUAL_UINT32(9000, (uint32_t)reload(&found));
    TEST_ASSERT_EQUAL(0, flash.dirty_writes);
}

static PowerState feed(PowerGuard &p, uint32_t mv, int n) {
    PowerState s = POWER_UNSEEN;
    for (int i = 0; i < n; i++) s = p.update(mv);
    return s;
}

static void test_power(void) {
    PowerGuard usb;
    TEST_ASSERT_EQUAL(POWER_UNSEEN, feed(usb, 100, 100));  // never lost, never seen
    PowerGuard p;
    TEST_ASSERT_EQUAL(POWER_GOOD, feed(p, 11600, 5));
    TEST_ASSERT_EQUAL(POWER_GOOD, feed(p, 4000, 4));       // short dip
    TEST_ASSERT_EQUAL(POWER_GOOD, feed(p, 11600, 1));
    TEST_ASSERT_EQUAL(POWER_LOST, feed(p, 4000, 5));
    TEST_ASSERT_EQUAL(POWER_LOST, feed(p, 10000, 50));     // hysteresis
    TEST_ASSERT_EQUAL(POWER_GOOD, feed(p, 11000, 5));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_empty);
    RUN_TEST(test_newest_wins_across_wraps);
    RUN_TEST(test_cut_off_save_keeps_the_one_before);
    RUN_TEST(test_power);
    return UNITY_END();
}
