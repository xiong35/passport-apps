#pragma once

#include "lvgl.h"

static inline void passport_battery_text(lv_obj_t *label, int soc) {
    if (soc < 0) lv_label_set_text(label, "--%");
    else lv_label_set_text_fmt(label, "%d%%", soc);
}

static inline lv_obj_t *passport_battery_label(lv_obj_t *parent, int x, int y,
                                               uint32_t ink, int soc) {
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, 52);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(ink), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
    passport_battery_text(label, soc);
    return label;
}
