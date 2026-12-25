// cc -std=c11 -Wall -Werror tests/scroll-gain.c -o /tmp/test-gain && /tmp/test-gain
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define ROBA_SCROLL_TUNE 1
#include "../cmake/scroll_units.h"

static int gain;
int roba_scroll_gain(void) { return gain; }

int main(void) {
    const int presets[] = {3,4,6,8,12};
    for (int k=0; k<5; ++k) {
        gain = presets[k];
        int64_t error = 0, sum = 0;
        for (int i=0; i<1920; ++i) {
            sum += scroll_units(1,64,640,&error);
            assert(7680*sum+error == (i+1)*64*gain);
            if (gain == 6 && i == 639) assert(sum == 32);
        }
        assert(sum == 16*gain && !error);
    }
    int64_t residual[2] = {0}, actual[2] = {0}, expected[2] = {0};
    for (int i=0; i<100000; ++i) {
        gain = presets[(i/7)%5];
        int axis = i%2;
        int counts = (i*131)%4096 - 2048;
        expected[axis] += counts * 64 * gain;
        actual[axis] += scroll_units(counts,64,640,&residual[axis]);
        assert(actual[axis]*7680 + residual[axis] == expected[axis]);
        assert(llabs(residual[axis]) <= 3840);
    }
    puts("PASS all five gains and 100000 mixed-axis samples with preset changes");
}
