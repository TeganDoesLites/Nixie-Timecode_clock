#pragma once
#include "usage_store.h"

// FlashIo on the SAMD51's own flash: the top 64 KB, which uploading with
// bossac (without --erase) leaves alone.
#define STORE_BASE (0x100000u - STORE_BYTES)

class NvmFlash : public FlashIo {
public:
    void read(uint32_t offset, void *out, uint32_t len) override;
    void writePage(uint32_t offset, const void *data, uint32_t len) override;
    void eraseBlock(uint32_t offset) override;
    bool busy() override;

private:
    void command(uint32_t cmd, uint32_t addr);
};
