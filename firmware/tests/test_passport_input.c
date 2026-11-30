#include "passport_input.h"
#include "passport_geometry.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    passport_press_t key={0};
    assert(passport_press_event(&key,BSP_BTN_UP,BSP_BTN_RELEASE,false)==PASSPORT_KEY_IGNORE);
    assert(passport_press_event(&key,BSP_BTN_UP,BSP_BTN_PRESS,false)==BSP_BTN_PRESS);
    assert(passport_press_event(&key,BSP_BTN_UP,BSP_BTN_RELEASE,false)==BSP_BTN_CLICK);
    assert(passport_press_event(&key,BSP_BTN_UP,BSP_BTN_CLICK,false)==PASSPORT_KEY_IGNORE);
    assert(passport_press_event(&key,BSP_BTN_OK,BSP_BTN_PRESS,false)==BSP_BTN_PRESS);
    assert(passport_press_event(&key,BSP_BTN_OK,BSP_BTN_LONG,false)==BSP_BTN_LONG);
    assert(passport_press_event(&key,BSP_BTN_OK,BSP_BTN_LONG,false)==PASSPORT_KEY_IGNORE);
    assert(passport_press_event(&key,BSP_BTN_OK,BSP_BTN_RELEASE,false)==PASSPORT_KEY_IGNORE);
    assert(passport_press_event(&key,BSP_BTN_DOWN,BSP_BTN_PRESS,true)==PASSPORT_KEY_IGNORE);
    assert(passport_press_event(&key,BSP_BTN_DOWN,BSP_BTN_LONG,false)==PASSPORT_KEY_IGNORE);
    assert(passport_press_event(&key,BSP_BTN_DOWN,BSP_BTN_RELEASE,false)==PASSPORT_KEY_IGNORE);
    assert(passport_press_event(&key,BSP_BTN_UP,BSP_BTN_PRESS,false)==BSP_BTN_PRESS);
    assert(passport_press_event(&key,BSP_BTN_UP,BSP_BTN_RELEASE,false)==BSP_BTN_CLICK);
    assert(passport_scroll_after(0,-20,-90)==0);
    assert(passport_scroll_after(0,70,90)==0);
    assert(passport_scroll_after(0,70,-90)==70);
    assert(passport_scroll_after(70,0,-90)==70);
    assert(passport_scroll_after(70,0,90)==0);
    assert(passport_scroll_after(20,70,-40)==60);
    assert(passport_center_visible(64,6,20,512)==0);
    assert(passport_center_visible(54,4,16,512)==3);
    puts("Passport controls: PASS (immediate release, one long action, wake guard)");
}
