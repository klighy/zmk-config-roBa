// Replay sensor samples (S ms x y). Only use one continuous scroll session
// or segments separated by >=200 ms, as the trace does not record layer exits.
// Build with cc -std=c11 tests/scroll-replay.c -o /tmp/scroll-replay
#include <stdio.h>
#include <stdlib.h>

#define CONFIG_PMW3610_SCROLL_Y_PRIORITY 2
#define CONFIG_PMW3610_SCROLL_AXIS_LOCK_COUNTS 4
#define CONFIG_PMW3610_SCROLL_AXIS_IDLE_MS 200
#ifndef CONFIG_PMW3610_SCROLL_AXIS_CONFIRM_COUNTS
#define CONFIG_PMW3610_SCROLL_AXIS_CONFIRM_COUNTS 4
#endif
#include "../drivers/pmw3610/src/scroll_axis.h"
#include "../cmake/scroll_units.h"

static int64_t error[3];
static int multiplier;

static void emit(unsigned time, enum pixart_scroll_axis axis, int32_t delta) {
    if (!axis) return;
    int32_t counts = axis == SCROLL_AXIS_X ? delta : -delta;
    int q = (int)scroll_units(counts, multiplier, 640, &error[axis]);
    if (q) printf("%u %d %d\n", time, axis == SCROLL_AXIS_Y ? q : 0,
                  axis == SCROLL_AXIS_X ? q : 0);
}

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3 || ((multiplier = atoi(argv[1])) != 16 && multiplier != 64)) {
        fprintf(stderr, "usage: scroll-replay 16|64 [initial_vertical_counts] < sensor.log\n");
        return 2;
    }
    if (argc == 3) error[SCROLL_AXIS_Y] = (int64_t)atoi(argv[2]) * multiplier;
    struct scroll_gesture g = {0};
    char line[256];
    unsigned time;
    int x, y;
    int32_t delta = 0;
    while (fgets(line, sizeof(line), stdin)) {
        if (sscanf(line, "S %u %d %d", &time, &x, &y) != 3) continue;
        if (x < -2048 || x > 2048 || y < -2048 || y > 2048) return 2;
        enum pixart_scroll_axis axis;
        if (scroll_expired(&g, time)) {
            axis = scroll_finish(&g, &delta);
            emit(time, axis, delta);
        }
        axis = scroll_feed(&g, time, x, y, &delta);
        emit(time, axis, delta);
    }
    return 0;
}
