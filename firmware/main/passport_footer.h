#pragma once

#include "lvgl.h"

LV_FONT_DECLARE(passport_cjk_16);
LV_FONT_DECLARE(passport_cjk_12);

typedef struct {
    lv_obj_t *item;
    lv_obj_t *key;
    lv_obj_t *act;
} passport_key_slot_t;

typedef struct {
    lv_obj_t *row;
    passport_key_slot_t slot[4];
} passport_keybar_t;

static inline void passport_keybar_divider(lv_obj_t *screen, uint32_t divider) {
    if (!divider) return;
    lv_obj_t *line = lv_obj_create(screen);
    lv_obj_remove_style_all(line);
    lv_obj_set_pos(line, 13, 291);
    lv_obj_set_size(line, 214, 1);
    lv_obj_set_style_bg_color(line, lv_color_hex(divider), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
}

/* Single-label 12px keybar for dynamic/status hint text (Chat / Reef Detail). */
static inline lv_obj_t *passport_keybar(lv_obj_t *screen, uint32_t divider, uint32_t ink,
                                        const char *text) {
    passport_keybar_divider(screen, divider);
    lv_obj_t *label = lv_label_create(screen);
    lv_obj_set_pos(label, 12, 297);
    lv_obj_set_size(label, 216, 18);
    lv_obj_set_style_text_font(label, &passport_cjk_12, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(ink), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_bg_opa(label, LV_OPA_TRANSP, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(label, text);
    return label;
}

/* Multi-slot space-between 12px keybar with bright key + quiet action contrast. */
static inline passport_keybar_t passport_keybar_create(lv_obj_t *screen, uint32_t divider,
                                                       uint32_t key_ink, uint32_t text_ink) {
    passport_keybar_divider(screen, divider);
    passport_keybar_t bar = {0};
    lv_obj_t *row = lv_obj_create(screen);
    lv_obj_remove_style_all(row);
    lv_obj_set_pos(row, 13, 296);
    lv_obj_set_size(row, 214, 18);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    bar.row = row;

    for (unsigned i = 0; i < 4; i++) {
        lv_obj_t *item = lv_obj_create(row);
        lv_obj_remove_style_all(item);
        lv_obj_set_size(item, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_remove_flag(item, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(item, 2, 0);

        lv_obj_t *k = lv_label_create(item);
        lv_obj_set_style_text_font(k, &passport_cjk_12, 0);
        lv_obj_set_style_text_color(k, lv_color_hex(key_ink), 0);
        lv_label_set_text(k, "");

        lv_obj_t *a = lv_label_create(item);
        lv_obj_set_style_text_font(a, &passport_cjk_12, 0);
        lv_obj_set_style_text_color(a, lv_color_hex(text_ink), 0);
        lv_label_set_text(a, "");

        lv_obj_add_flag(item, LV_OBJ_FLAG_HIDDEN);
        bar.slot[i] = (passport_key_slot_t){item, k, a};
    }
    return bar;
}

static inline void passport_keybar_slot(passport_keybar_t *bar, unsigned index,
                                        const char *key, const char *action, uint32_t key_ink) {
    if (index >= 4) return;
    passport_key_slot_t *s = &bar->slot[index];
    bool has = (key && *key) || (action && *action);
    if (!has) {
        lv_obj_add_flag(s->item, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_remove_flag(s->item, LV_OBJ_FLAG_HIDDEN);
    if (key_ink) lv_obj_set_style_text_color(s->key, lv_color_hex(key_ink), 0);
    lv_label_set_text(s->key, key ? key : "");
    lv_label_set_text(s->act, action ? action : "");
    if (!key || !*key) lv_obj_add_flag(s->key, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(s->key, LV_OBJ_FLAG_HIDDEN);
    if (!action || !*action) lv_obj_add_flag(s->act, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(s->act, LV_OBJ_FLAG_HIDDEN);
}

/* Legacy wrapper retained for call-site compatibility. */
static inline lv_obj_t *passport_footer(lv_obj_t *screen, uint32_t fill, uint32_t ink,
                                        const char *text) {
    (void)fill;
    return passport_keybar(screen, 0x1b3140, ink, text);
}
