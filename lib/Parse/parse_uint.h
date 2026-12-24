#pragma once
#include <stdint.h>

// Whole string of digits, no larger than max. No sign, spaces or suffix.
inline bool parse_uint(const char *s, uint32_t max, uint32_t *out) {
    uint32_t v = 0;
    if (!*s) return false;
    for (; *s; s++) {
        if (*s < '0' || *s > '9') return false;
        uint32_t d = (uint32_t)(*s - '0');
        if (d > max || v > (max - d) / 10u) return false;
        v = v * 10u + d;
    }
    *out = v;
    return true;
}
