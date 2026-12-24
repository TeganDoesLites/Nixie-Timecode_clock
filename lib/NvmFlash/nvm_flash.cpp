#include <Arduino.h>
#include <string.h>
#include "nvm_flash.h"

// The code runs from the lower half of flash and this area is in the upper
// half, so the CPU keeps running while a write or erase is in progress.

bool NvmFlash::busy() { return !NVMCTRL->STATUS.bit.READY; }

void NvmFlash::command(uint32_t cmd, uint32_t addr) {
    while (busy()) {}
    NVMCTRL->ADDR.reg  = addr;
    NVMCTRL->CTRLB.reg = NVMCTRL_CTRLB_CMDEX_KEY | cmd;
}

void NvmFlash::read(uint32_t offset, void *out, uint32_t len) {
    while (busy()) {}
    CMCC->CTRL.bit.CEN = 0;                     // do not read stale cache
    while (CMCC->SR.bit.CSTS) {}
    CMCC->MAINT0.bit.INVALL = 1;
    memcpy(out, (const void *)(STORE_BASE + offset), len);
    CMCC->CTRL.bit.CEN = 1;
}

void NvmFlash::writePage(uint32_t offset, const void *data, uint32_t len) {
    uint32_t words[STORE_PAGE_BYTES / 4];
    memset(words, 0xFF, sizeof(words));
    memcpy(words, data, len);

    while (busy()) {}
    NVMCTRL->CTRLA.bit.CACHEDIS0 = 1;           // as the bootloader does
    NVMCTRL->CTRLA.bit.CACHEDIS1 = 1;
    NVMCTRL->CTRLA.bit.WMODE = NVMCTRL_CTRLA_WMODE_MAN_Val;
    command(NVMCTRL_CTRLB_CMD_PBC, STORE_BASE + offset);
    while (busy()) {}
    volatile uint32_t *dst = (volatile uint32_t *)(STORE_BASE + offset);
    for (uint32_t i = 0; i < STORE_PAGE_BYTES / 4; i++) dst[i] = words[i];
    command(NVMCTRL_CTRLB_CMD_WP, STORE_BASE + offset);
}

void NvmFlash::eraseBlock(uint32_t offset) {
    command(NVMCTRL_CTRLB_CMD_EB, STORE_BASE + offset);
}
