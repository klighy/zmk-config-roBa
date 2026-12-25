#pragma once
#include <stdint.h>

#ifdef ROBA_SCROLL_TUNE
int roba_scroll_gain(void);
#endif

/* Round to nearest, exact ties toward zero. Keep the signed error so
 * monotonic travel has no long-term gain change, including on reversal. */
static inline int64_t scroll_units(int32_t counts, uint8_t multiplier, int32_t denominator,
                                   int64_t *error) {
    int64_t motion = (int64_t)counts * multiplier;
#ifdef ROBA_SCROLL_TUNE
    /* Constant denominator across presets, so even a mid-stroke gain change
     * preserves the exact fractional HID displacement on each axis. */
    motion *= roba_scroll_gain();
    denominator *= 12;
#endif
    int64_t n = motion + *error;
    int32_t bias = (denominator - 1) / 2;
    int64_t q = (n + (n < 0 ? -bias : bias)) / denominator;
    *error = n - q * denominator;
    return q;
}
