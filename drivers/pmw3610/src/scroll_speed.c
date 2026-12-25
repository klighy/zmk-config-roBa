// SPDX-License-Identifier: MIT
#define DT_DRV_COMPAT zmk_behavior_roba_scroll_speed

#include <zephyr/device.h>
#include <zephyr/sys/atomic.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>

BUILD_ASSERT(DT_NUM_INST_STATUS_OKAY(DT_DRV_COMPAT) == 1, "Missing scroll speed keymap");
static atomic_t gain = ATOMIC_INIT(6);

int roba_scroll_gain(void);
int roba_scroll_gain(void) {
    return atomic_get(&gain);
}

static int set_speed(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    if (binding->param1 >= 1 && binding->param1 <= 12) {
        atomic_set(&gain, binding->param1);
    }
    return ZMK_BEHAVIOR_OPAQUE;
}

static int release_speed(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api speed_api = {
    .binding_pressed = set_speed,
    .binding_released = release_speed,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &speed_api);
