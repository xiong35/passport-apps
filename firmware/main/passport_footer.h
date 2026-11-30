#pragma once

#include "lvgl.h"

LV_FONT_DECLARE(passport_cjk_16);

/* Unified airy frameless keybar with optional 1px hairline top divider.
 * Pass divider == 0 for cinema / full-bleed ocean screens with no divider. */
static inline lv_obj_t *passport_keybar(lv_obj_t *screen, uint32_t divider, uint32_t ink,
                                        const char *text) {
    if (divider) {
        lv_obj_t *line = lv_obj_create(screen);
        lv_obj_remove_style_all(line);
        lv_obj_set_pos(line, 13, 290);
        lv_obj_set_size(line, 214, 1);
        lv_obj_set_style_bg_color(line, lv_color_hex(divider), 0);
        lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
        lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
    }
    lv_obj_t *label = lv_label_create(screen);
    lv_obj_set_pos(label, 12, 294);
    lv_obj_set_size(label, 216, 22);
    lv_obj_set_style_text_font(label, &passport_cjk_16, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(ink), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_bg_opa(label, LV_OPA_TRANSP, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(label, text);
    return label;
}

/* Legacy wrapper retained for call-site compatibility. */
static inline lv_obj_t *passport_footer(lv_obj_t *screen, uint32_t fill, uint32_t ink,
                                        const char *text) {
    (void)fill;
    return passport_keybar(screen, 0x1b3140, ink, text);
}
