#pragma once

#include <stdint.h>
#include <stdlib.h>

enum pixart_scroll_axis { SCROLL_AXIS_NONE = 0, SCROLL_AXIS_X, SCROLL_AXIS_Y };

struct scroll_gesture {
    enum pixart_scroll_axis axis;
    int32_t x, y;
    int64_t last_ms;
};

static inline enum pixart_scroll_axis scroll_pick(int32_t x, int32_t y) {
    return abs(x) > CONFIG_PMW3610_SCROLL_Y_PRIORITY * abs(y) ? SCROLL_AXIS_X : SCROLL_AXIS_Y;
}

static inline int scroll_expired(const struct scroll_gesture *g, int64_t now) {
    return now - g->last_ms >= CONFIG_PMW3610_SCROLL_AXIS_IDLE_MS;
}

/* Finish an undecided short stroke separately, without biasing the next vote.
 * The caller feeds its projected counts into the normal fractional accumulator. */
static inline enum pixart_scroll_axis scroll_finish(struct scroll_gesture *g, int32_t *delta) {
    enum pixart_scroll_axis axis = SCROLL_AXIS_NONE;
    if (g->x || g->y) {
        axis = scroll_pick(g->x, g->y);
        *delta = axis == SCROLL_AXIS_X ? g->x : g->y;
    }
    *g = (struct scroll_gesture){0};
    return axis;
}

static inline enum pixart_scroll_axis scroll_feed(struct scroll_gesture *g, int64_t now,
                                                  int32_t x, int32_t y, int32_t *delta) {
    g->last_ms = now;
    if (g->axis == SCROLL_AXIS_NONE) {
        g->x += x;
        g->y += y;
        if (abs(g->x) + abs(g->y) < CONFIG_PMW3610_SCROLL_AXIS_LOCK_COUNTS) {
            return SCROLL_AXIS_NONE;
        }
        x = g->x;
        y = g->y;
        enum pixart_scroll_axis vote = scroll_pick(x, y);
        /* A slow horizontal start can look like (3,2). Keep both components
         * only while the vertical preference overrides the larger X. */
        if (vote == SCROLL_AXIS_Y && abs(x) > abs(y) &&
            abs(x) + abs(y) < CONFIG_PMW3610_SCROLL_AXIS_LOCK_COUNTS +
                                  CONFIG_PMW3610_SCROLL_AXIS_CONFIRM_COUNTS) {
            return SCROLL_AXIS_NONE;
        }
        g->axis = vote;
        g->x = g->y = 0;
    }
    *delta = g->axis == SCROLL_AXIS_X ? x : y;
    return g->axis;
}
