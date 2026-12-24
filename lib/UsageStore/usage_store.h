#pragma once
#include <stdint.h>
#include "tube_care.h"

// Keeps the cathode lit times in flash, as a log of one record per page so
// that no block is rewritten more than it has to be. No Arduino dependency.

#define STORE_PAGE_BYTES      512u
#define STORE_PAGES_PER_BLOCK 16u
#define STORE_BLOCKS          8u
#define STORE_SLOTS           (STORE_BLOCKS * STORE_PAGES_PER_BLOCK)
#define STORE_BYTES           (STORE_SLOTS * STORE_PAGE_BYTES)     // 64 KB

// Offsets are from the start of the storage area. Writes and erases may
// return before they finish; each call waits for the one before.
class FlashIo {
public:
    virtual void read(uint32_t offset, void *out, uint32_t len) = 0;
    virtual void writePage(uint32_t offset, const void *data, uint32_t len) = 0;
    virtual void eraseBlock(uint32_t offset) = 0;
    virtual bool busy() = 0;
};

class UsageStore {
public:
    explicit UsageStore(FlashIo &io) : io_(io), next_(0), seq_(0) {}

    // Loads the newest good record into usage. False if there is none.
    bool load(TubeUsage &usage);
    // Writes one record to an erased page.
    void save(const TubeUsage &usage);

private:
    bool blank(uint32_t slot);
    void prepare();

    FlashIo &io_;
    uint32_t next_;          // slot the next save goes to, always erased
    uint32_t seq_;
};
