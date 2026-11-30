#pragma once

#include "lvgl.h"

LV_FONT_DECLARE(passport_cjk_16);

/* The footer is owned by the screen and its marquee stops with that screen. */
static inline lv_obj_t *passport_footer(lv_obj_t *screen, uint32_t fill, uint32_t ink,
                                         const char *text) {
    lv_obj_t *label = lv_label_create(screen);
    lv_obj_set_pos(label,18,280);
    lv_obj_set_size(label,204,32);
    lv_obj_set_style_text_font(label,&passport_cjk_16,0);
    lv_obj_set_style_text_color(label,lv_color_hex(ink),0);
    lv_obj_set_style_bg_color(label,lv_color_hex(fill),0);
    lv_obj_set_style_bg_opa(label,LV_OPA_90,0);
    lv_obj_set_style_radius(label,5,0);
    lv_obj_set_style_pad_hor(label,5,0);
    lv_label_set_long_mode(label,LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(label,text);
    return label;
}
