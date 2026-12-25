#pragma once
#include <stdint.h>

/* Round to nearest, exact ties toward zero. Keep the signed error so
 * monotonic travel has no long-term gain change, including on reversal. */
static inline int64_t scroll_units(int32_t counts, uint8_t multiplier, int32_t denominator,
                                   int64_t *error) {
    int64_t n = (int64_t)counts * multiplier + *error;
    int32_t bias = (denominator - 1) / 2;
    int64_t q = (n + (n < 0 ? -bias : bias)) / denominator;
    *error = n - q * denominator;
    return q;
}
