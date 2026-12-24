#include <string.h>
#include "usage_store.h"

#define STORE_MAGIC 0x3145584Eu   // "NXE1"

struct Record {
    uint32_t magic;
    uint32_t seq;
    uint32_t seconds[NIXIE_TUBE_COUNT][NIXIE_CATHODES_PER_TUBE];
    uint32_t crc;
};
static_assert(sizeof(Record) <= STORE_PAGE_BYTES, "record must fit one page");

static uint32_t crc32(const void *data, uint32_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t c = 0xFFFFFFFFu;
    while (len--) {
        c ^= *p++;
        for (uint8_t i = 0; i < 8; i++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

static bool good(const Record &r) {
    return r.magic == STORE_MAGIC && r.crc == crc32(&r, sizeof(r) - sizeof(r.crc));
}

bool UsageStore::blank(uint32_t slot) {
    uint8_t chunk[64];
    for (uint32_t off = 0; off < STORE_PAGE_BYTES; off += sizeof(chunk)) {
        io_.read(slot * STORE_PAGE_BYTES + off, chunk, sizeof(chunk));
        for (uint32_t i = 0; i < sizeof(chunk); i++)
            if (chunk[i] != 0xFF) return false;
    }
    return true;
}

// Make sure next_ is an erased page. A save cut off by power loss leaves a
// used page behind, which is skipped.
void UsageStore::prepare() {
    while (next_ % STORE_PAGES_PER_BLOCK != 0 && !blank(next_))
        next_ = (next_ + 1u) % STORE_SLOTS;
    if (next_ % STORE_PAGES_PER_BLOCK == 0) {
        // Erasing now, not at save time, keeps a save down to one page write.
        for (uint32_t i = 0; i < STORE_PAGES_PER_BLOCK; i++) {
            if (!blank(next_ + i)) {
                io_.eraseBlock(next_ * STORE_PAGE_BYTES);
                return;
            }
        }
    }
}

bool UsageStore::load(TubeUsage &usage) {
    Record r, best = Record();
    bool found = false;
    uint32_t best_slot = 0;
    for (uint32_t slot = 0; slot < STORE_SLOTS; slot++) {
        io_.read(slot * STORE_PAGE_BYTES, &r, sizeof(r));
        if (good(r) && (!found || r.seq > best.seq)) {
            best = r;
            best_slot = slot;
            found = true;
        }
    }
    next_ = found ? (best_slot + 1u) % STORE_SLOTS : 0;
    seq_  = found ? best.seq : 0;
    prepare();
    if (!found) return false;
    for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++)
        for (uint8_t c = 0; c < NIXIE_CATHODES_PER_TUBE; c++)
            usage.setLitMs(t, c, (uint64_t)best.seconds[t][c] * 1000u);
    return true;
}

void UsageStore::save(const TubeUsage &usage) {
    Record r;
    r.magic = STORE_MAGIC;
    r.seq = ++seq_;
    for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++)
        for (uint8_t c = 0; c < NIXIE_CATHODES_PER_TUBE; c++)
            r.seconds[t][c] = (uint32_t)(usage.litMs(t, c) / 1000u);
    r.crc = crc32(&r, sizeof(r) - sizeof(r.crc));
    io_.writePage(next_ * STORE_PAGE_BYTES, &r, sizeof(r));
    next_ = (next_ + 1u) % STORE_SLOTS;
    prepare();
}
