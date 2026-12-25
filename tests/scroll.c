// cc -std=c11 -Wall -Werror tests/scroll.c -o /tmp/test-scroll && /tmp/test-scroll
#include <assert.h>
#include <stdio.h>
#define CONFIG_PMW3610_SCROLL_Y_PRIORITY 2
#define CONFIG_PMW3610_SCROLL_AXIS_LOCK_COUNTS 4
#define CONFIG_PMW3610_SCROLL_AXIS_CONFIRM_COUNTS 4
#define CONFIG_PMW3610_SCROLL_AXIS_IDLE_MS 200
#include "../drivers/pmw3610/src/scroll_axis.h"
#include "../cmake/scroll_units.h"

int main(void) {
    struct scroll_gesture g = {0};
    int32_t d = 0;
    for (int i = 0; i < 3; ++i)
        assert(!scroll_feed(&g, i, 0, 1, &d));
    assert(scroll_feed(&g, 3, 0, 1, &d) == SCROLL_AXIS_Y && d == 4);
    assert(!scroll_expired(&g,202));
    assert(scroll_feed(&g, 202, 10, -1, &d) == SCROLL_AXIS_Y && d == -1);
    assert(scroll_expired(&g,402));
    assert(!scroll_finish(&g,&d));
    assert(scroll_feed(&g,402,-3,1,&d) == SCROLL_AXIS_X && d == -3);
    assert(!scroll_finish(&g,&d));
    assert(scroll_pick(4,2) == SCROLL_AXIS_Y);
    assert(scroll_feed(&g,403,6,3,&d) == SCROLL_AXIS_Y && d == 3);
    scroll_finish(&g,&d);
    assert(!scroll_feed(&g,403,1,0,&d));
    assert(!scroll_feed(&g,411,1,1,&d));
    assert(!scroll_feed(&g,428,1,1,&d));
    assert(!scroll_feed(&g,435,1,0,&d));
    assert(scroll_feed(&g,443,1,-1,&d) == SCROLL_AXIS_X && d == 5);
    scroll_finish(&g,&d);
    assert(!scroll_feed(&g,450,3,2,&d));
    assert(scroll_feed(&g,458,2,1,&d) == SCROLL_AXIS_Y && d == 3);
    scroll_finish(&g,&d);
    assert(!scroll_feed(&g,404,3,0,&d));
    assert(scroll_expired(&g,604));
    assert(scroll_finish(&g,&d) == SCROLL_AXIS_X && d == 3);
    assert(!scroll_feed(&g,604,0,1,&d));
    assert(scroll_feed(&g,605,0,3,&d) == SCROLL_AXIS_Y && d == 4);
    int64_t e = 0, total = 0;
    for (int i=0;i<1600;i++) {
        scroll_finish(&g,&d);
        assert(!scroll_feed(&g,1000+i*201,0,1,&d));
        assert(scroll_finish(&g,&d) == SCROLL_AXIS_Y && d==1);
        total += scroll_units(d,64,1600,&e);
        if (i==11) assert(total==0);
        if (i==12) assert(total==1);
    }
    assert(total==64 && !e);
    for (int m=1;m<=240;m++) {
        int64_t counts=0, out=0;
        for(int i=0;i<20000;i++) {
            int step = (i*127)%79-39;
            counts+=step;
            out+=scroll_units(step,m,1600,&e);
            assert(counts*m == 1600*out+e && llabs(e)<=800);
        }
        e=0;
    }
    puts("PASS axis, idle, short strokes, first step, 4800000 conservation checks");
}
