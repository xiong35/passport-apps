#pragma once

#include "bsp_button.h"
#include <stdbool.h>

enum { PASSPORT_KEY_IGNORE = -1 };
typedef struct {
    bsp_btn_t button;
    bool held;
    bool consumed;
} passport_press_t;

/* Apps handle long presses but do not use double clicks. Dispatch a short
 * action at the debounced release, before the driver's multi-click timer. */
static inline int passport_press_event(passport_press_t *s, bsp_btn_t button,
                                        bsp_btn_ev_t event, bool waking) {
    if (event==BSP_BTN_PRESS) {
        *s=(passport_press_t){.button=button,.held=true,.consumed=waking};
        return waking?PASSPORT_KEY_IGNORE:BSP_BTN_PRESS;
    }
    if (!s->held || s->button!=button) return PASSPORT_KEY_IGNORE;
    if (event==BSP_BTN_LONG && !s->consumed) {
        s->consumed=true;
        return BSP_BTN_LONG;
    }
    if (event==BSP_BTN_RELEASE) {
        s->held=false;
        return s->consumed?PASSPORT_KEY_IGNORE:BSP_BTN_CLICK;
    }
    return PASSPORT_KEY_IGNORE;
}
