#include "chat_ui.h"
#include "cubee_assets.h"
#include "bsp_display.h"
#include "lvgl.h"
#include "passport_footer.h"
#include "passport_battery_ui.h"
#include "passport_geometry.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(passport_cjk_16);

enum { AVATAR_X = 14, AVATAR_Y = 194, MENU_ITEMS = 4, WAVE_BARS = 5 };
typedef enum { VIEW_CHAT, VIEW_TEXT, VIEW_MENU, VIEW_HISTORY } chat_view_t;

static lv_obj_t *s_dot, *s_title, *s_battery, *s_panel, *s_body, *s_hint, *s_avatar, *s_eyes;
static lv_obj_t *s_tail_outer, *s_tail_inner, *s_mood_pill, *s_mood_label, *s_waves[WAVE_BARS];
static lv_obj_t *s_menu_cards[MENU_ITEMS], *s_menu_titles[MENU_ITEMS], *s_menu_subs[MENU_ITEMS];
static lv_obj_t *s_hist_head, *s_hist_dots[CHAT_HISTORY_LIMIT];
static passport_keybar_t s_home_actions;
static uint8_t s_face = 255, s_pose = 255;
static chat_view_t s_view;

static lv_obj_t *label(lv_obj_t *parent, int x, int y, int w, uint32_t color, bool latin) {
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_width(o, w);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(o, latin ? &lv_font_montserrat_14 : &passport_cjk_16, 0);
    lv_obj_set_style_text_line_space(o, 2, 0);
    lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
    return o;
}

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color, int radius) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static void visible(lv_obj_t *o, bool on) {
    if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void show_footer(const char *hint) {
    visible(s_home_actions.row,hint==NULL);
    visible(s_hint,hint!=NULL);
    if(hint) lv_label_set_text(s_hint,hint);
}

static const char *mood_text(uint8_t expression) {
    switch (expression) {
        case CHAT_HAPPY: return "心情不错";
        case CHAT_SURPRISED: return "倾听中";
        case CHAT_INSPECTING: return "思考中";
        case CHAT_SLEEPY: return "有点困";
        case CHAT_CONFUSED: return "想想看";
        case CHAT_SAD: return "陪着你";
        default: return "在等你";
    }
}

static void set_accent(uint32_t accent) {
    lv_obj_set_style_bg_color(s_dot, lv_color_hex(accent), 0);
    lv_obj_set_style_text_color(s_title, lv_color_hex(accent), 0);
    lv_obj_set_style_border_color(s_panel, lv_color_hex(accent), 0);
    lv_obj_set_style_bg_color(s_tail_outer, lv_color_hex(accent), 0);
    static const int idle_h[WAVE_BARS] = {4, 7, 5, 8, 4};
    static const int live_h[WAVE_BARS] = {7, 14, 10, 15, 8};
    bool live = accent == 0xe65c5c;
    for (int i = 0; i < WAVE_BARS; i++) {
        int h = live ? live_h[i] : idle_h[i];
        lv_obj_set_size(s_waves[i], 3, h);
        lv_obj_set_pos(s_waves[i], 195 + i * 6, 240 - h);
        lv_obj_set_style_bg_color(s_waves[i], lv_color_hex(live ? 0xe65c5c : 0x5c4c47), 0);
    }
}

static void set_view(chat_view_t v) {
    s_view = v;
    bool is_chat = v == VIEW_CHAT;
    bool is_menu = v == VIEW_MENU;
    bool is_hist = v == VIEW_HISTORY;
    visible(s_panel, !is_menu);
    visible(s_avatar, is_chat);
    visible(s_tail_outer, is_chat);
    visible(s_tail_inner, is_chat);
    visible(s_mood_pill, is_chat);
    for (int i = 0; i < WAVE_BARS; i++) visible(s_waves[i], is_chat);
    for (int i = 0; i < MENU_ITEMS; i++) visible(s_menu_cards[i], is_menu);
    visible(s_hist_head, is_hist);
    for (int i = 0; i < CHAT_HISTORY_LIMIT; i++) visible(s_hist_dots[i], is_hist);

    if (is_chat) {
        lv_obj_set_pos(s_panel, 13, 34);
        lv_obj_set_size(s_panel, 214, 152);
        lv_obj_set_style_radius(s_panel, 12, 0);
        lv_obj_set_style_pad_top(s_panel, 11, 0);
    } else if (is_hist) {
        lv_obj_set_pos(s_panel, 13, 36);
        lv_obj_set_size(s_panel, 214, 214);
        lv_obj_set_style_radius(s_panel, 10, 0);
        lv_obj_set_style_pad_top(s_panel, 30, 0);
    } else if (v == VIEW_TEXT) {
        lv_obj_set_pos(s_panel, 13, 36);
        lv_obj_set_size(s_panel, 214, 236);
        lv_obj_set_style_radius(s_panel, 10, 0);
        lv_obj_set_style_pad_top(s_panel, 12, 0);
    }
    lv_obj_set_style_text_font(s_title, is_chat || is_menu || is_hist ? &lv_font_montserrat_14 : &passport_cjk_16, 0);
    lv_obj_set_pos(s_title, is_chat ? 25 : 14, is_chat || is_menu || is_hist ? 10 : 8);
    visible(s_dot, is_chat);
}

bool chat_ui_init(void) {
    if (!bsp_lvgl_lock(1000)) return false;
    lv_obj_t *old = lv_screen_active();
    s_face = 255;
    s_pose = 255;

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x1a1617), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    /* Top bar */
    s_dot = box(screen, 14, 15, 6, 6, 0xf0c987, LV_RADIUS_CIRCLE);
    s_title = label(screen, 25, 10, 148, 0xf0c987, true);
    lv_obj_set_style_text_align(s_title, LV_TEXT_ALIGN_LEFT, 0);
    lv_label_set_text(s_title, "CUBEE");
    s_battery = passport_battery_label(screen, 174, 10, 0xa89381, -1);

    /* Rounded dark-warm speech bubble (Variant C1-a) */
    s_panel = box(screen, 13, 34, 214, 152, 0x262022, 12);
    lv_obj_set_style_border_color(s_panel, lv_color_hex(0xf0c987), 0);
    lv_obj_set_style_border_width(s_panel, 2, 0);
    lv_obj_set_style_pad_left(s_panel, 7, 0);
    lv_obj_set_style_pad_right(s_panel, 7, 0);
    lv_obj_set_style_pad_top(s_panel, 11, 0);
    lv_obj_set_style_pad_bottom(s_panel, 10, 0);
    lv_obj_add_flag(s_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(s_panel, LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_set_scroll_dir(s_panel, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(s_panel, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_bg_color(s_panel, lv_color_hex(0xf0c987), LV_PART_SCROLLBAR);

    s_body = label(s_panel, 0, 0, lv_pct(100), 0xf8f1e5, false);

    /* Clean angled speech bubble pointer tail (outer border + inner fill) */
    s_tail_outer = box(screen, 38, 180, 12, 12, 0xf0c987, 2);
    lv_obj_set_style_transform_pivot_x(s_tail_outer, 6, 0);
    lv_obj_set_style_transform_pivot_y(s_tail_outer, 6, 0);
    lv_obj_set_style_transform_rotation(s_tail_outer, 450, 0);

    s_tail_inner = box(screen, 38, 177, 12, 12, 0x262022, 2);
    lv_obj_set_style_transform_pivot_x(s_tail_inner, 6, 0);
    lv_obj_set_style_transform_pivot_y(s_tail_inner, 6, 0);
    lv_obj_set_style_transform_rotation(s_tail_inner, 450, 0);

    /* Cubee avatar + right-side wave bars & mood pill */
    s_avatar = lv_image_create(screen);
    s_eyes = lv_image_create(s_avatar);
    for (int i = 0; i < WAVE_BARS; i++) {
        s_waves[i] = box(screen, 195 + i * 6, 234, 3, 6, 0x5c4c47, 1);
    }
    s_mood_pill = box(screen, 146, 248, 80, 24, 0x292224, 12);
    lv_obj_set_style_border_width(s_mood_pill, 1, 0);
    lv_obj_set_style_border_color(s_mood_pill, lv_color_hex(0x5a4a40), 0);
    s_mood_label = label(s_mood_pill, 0, 0, lv_pct(100), 0xead9c4, false);
    lv_obj_center(s_mood_label);

    /* Plan C Menu cards (8px rounded, 4 compact rows) */
    static const char *const menu_names[MENU_ITEMS] = {"回到问答", "换一句想法", "新对话", "返回启动器"};
    static const char *const menu_subs[MENU_ITEMS] = {"继续当前对话", "让它再想一句小事", "清空上下文重新开始", "切换其他应用"};
    for (int i = 0; i < MENU_ITEMS; i++) {
        lv_obj_t *card = box(screen, 13, 38 + i * 58, 214, 50, 0x262022, 8);
        lv_obj_set_style_border_width(card, 2, 0);
        lv_obj_set_style_border_color(card, lv_color_hex(0x3a3032), 0);
        s_menu_cards[i] = card;
        s_menu_titles[i] = label(card, 0, -3, lv_pct(100), 0xefe7da, false);
        lv_label_set_text(s_menu_titles[i], menu_names[i]);
        s_menu_subs[i] = label(card, 0, 17, lv_pct(100), 0xb8a391, false);
        lv_label_set_text(s_menu_subs[i], menu_subs[i]);
        visible(card, false);
    }

    /* Plan C History header & 10-dot progress strip */
    s_hist_head = label(screen, 26, 44, 188, 0xf0c987, true);
    visible(s_hist_head, false);
    for (int i = 0; i < CHAT_HISTORY_LIMIT; i++) {
        s_hist_dots[i] = box(screen, 48 + i * 14, 262, 6, 4, 0x3e3436, 2);
        visible(s_hist_dots[i], false);
    }

    s_hint = passport_keybar(screen, 0x332924, 0xb49d88, "我准备一下，很快就好");
    s_home_actions = passport_keybar_create(screen, 0, 0xf0c987, 0xb49d88);
    passport_keybar_slot(&s_home_actions, 0, "○长", "说话", 0);
    passport_keybar_slot(&s_home_actions, 1, "○", "互动", 0);
    passport_keybar_slot(&s_home_actions, 2, "↓长", "历史", 0);
    passport_keybar_slot(&s_home_actions, 3, "↑长", "菜单", 0);
    visible(s_home_actions.row,false);
    set_view(VIEW_CHAT);
    set_accent(0xf0c987);

    lv_screen_load(screen);
    if (old) lv_obj_delete(old);
    bsp_lvgl_unlock();
    return true;
}

/* Stored text is untouched; unsupported display glyphs become explicit '?'. */
static void set_body(const char *text) {
    size_t len = strlen(text), out = 0;
    char *safe = malloc(len + 1);
    if (!safe) { lv_label_set_text(s_body, "这段文字暂时显示不了。"); return; }
    for (size_t i = 0; i < len;) {
        size_t start = i;
        unsigned char c = text[i++];
        uint32_t cp = c;
        unsigned extra = c < 0x80 ? 0 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
        if (extra) {
            cp = c & ((1u << (6 - extra)) - 1);
            for (unsigned n = 0; n < extra && i < len; n++) cp = (cp << 6) | (text[i++] & 63);
        }
        lv_font_glyph_dsc_t glyph = {0};
        bool has = cp == '\n' || cp == '\r' || cp == '\t' ||
                   (lv_font_get_glyph_dsc(&passport_cjk_16, &glyph, cp, 0) && !glyph.is_placeholder);
        if (has) { memcpy(safe + out, text + start, i - start); out += i - start; }
        else safe[out++] = '?';
    }
    safe[out] = 0;
    lv_label_set_text(s_body, safe);
    free(safe);
}

static void avatar(uint8_t expression, uint8_t pose) {
    if (expression >= CHAT_EXPRESSION_COUNT) expression = CHAT_NEUTRAL;
    if (pose > 2) pose = 0;
    lv_label_set_text(s_mood_label, mood_text(expression));
    if (s_face == expression && s_pose == pose) return;
    const cubee_image_t *body = &cubee_bodies[pose];
    s_face = expression;
    s_pose = pose;
    cubee_set_face(s_avatar, s_eyes, expression, pose);
    lv_obj_set_pos(s_avatar, AVATAR_X + body->x, AVATAR_Y + body->y);
}

void chat_ui_result(const chat_answer_t *answer, bool history) {
    if (!bsp_lvgl_lock(1000)) return;
    set_view(VIEW_CHAT);
    set_accent(0xf0c987);
    lv_label_set_text(s_title, history ? "CUBEE / LOG" : "CUBEE");
    set_body(answer->text);
    avatar(answer->expression, answer->pose);
    show_footer(history ? "↑↓ 滚动   ○ 回历史   ↑长 回问答" : NULL);
    lv_obj_scroll_to_y(s_panel, 0, LV_ANIM_OFF);
    bsp_lvgl_unlock();
}

void chat_ui_message(const char *text, uint8_t expression, uint8_t pose, const char *hint) {
    if (!bsp_lvgl_lock(1000)) return;
    set_view(VIEW_CHAT);
    bool recording = hint && strstr(hint, "松开") != NULL;
    set_accent(recording ? 0xe65c5c : 0xf0c987);
    lv_label_set_text(s_title, recording ? "CUBEE / REC" : expression == CHAT_INSPECTING ? "CUBEE / THINK" : "CUBEE");
    set_body(text);
    avatar(recording ? CHAT_SURPRISED : expression, pose);
    show_footer(hint);
    lv_obj_scroll_to_y(s_panel, 0, LV_ANIM_OFF);
    bsp_lvgl_unlock();
}

void chat_ui_avatar(uint8_t expression, uint8_t pose) {
    if (!bsp_lvgl_lock(1000)) return;
    if (s_view == VIEW_CHAT) avatar(expression, pose);
    bsp_lvgl_unlock();
}

void chat_ui_menu(int selected) {
    if (!bsp_lvgl_lock(1000)) return;
    set_view(VIEW_MENU);
    lv_label_set_text(s_title, "MENU // CUBEE");
    lv_obj_set_style_text_color(s_title, lv_color_hex(0xf0c987), 0);
    for (int i = 0; i < MENU_ITEMS; i++) {
        bool sel = i == selected;
        lv_obj_set_style_bg_color(s_menu_cards[i], lv_color_hex(sel ? 0xf0c987 : 0x262022), 0);
        lv_obj_set_style_border_color(s_menu_cards[i], lv_color_hex(sel ? 0xf0c987 : 0x3a3032), 0);
        lv_obj_set_style_text_color(s_menu_titles[i], lv_color_hex(sel ? 0x1a1516 : 0xefe7da), 0);
        lv_obj_set_style_text_color(s_menu_subs[i], lv_color_hex(sel ? 0x453524 : 0xb8a391), 0);
    }
    show_footer("↑↓ 切换   ○ 进入   ↑长 返回");
    bsp_lvgl_unlock();
}

void chat_ui_history(int index, int count, const char *body) {
    if (!bsp_lvgl_lock(1000)) return;
    set_view(VIEW_HISTORY);
    set_accent(0x8a7352);
    lv_obj_set_style_text_color(s_title, lv_color_hex(0xf0c987), 0);
    if (count > 0) {
        lv_label_set_text_fmt(s_title, "LOG // %02d OF %02d", index + 1, count);
        lv_label_set_text_fmt(s_hist_head, "#%02d", index + 1);
    } else {
        lv_label_set_text(s_title, "LOG // EMPTY");
        lv_label_set_text(s_hist_head, "EMPTY");
    }
    set_body(body);
    int shown = count > CHAT_HISTORY_LIMIT ? CHAT_HISTORY_LIMIT : count;
    int total_w = shown > 0 ? (shown - 1) * 10 + 16 : 0;
    int x = (240 - total_w) / 2;
    for (int i = 0; i < CHAT_HISTORY_LIMIT; i++) {
        visible(s_hist_dots[i], i < shown);
        if (i >= shown) continue;
        bool sel = i == index;
        int w = sel ? 16 : 6;
        lv_obj_set_size(s_hist_dots[i], w, 4);
        lv_obj_set_pos(s_hist_dots[i], x, 264);
        lv_obj_set_style_bg_color(s_hist_dots[i], lv_color_hex(sel ? 0xf0c987 : 0x3e3436), 0);
        x += w + 4;
    }
    show_footer("↑↓ 切换   ○ 全文   ↑长 返回");
    lv_obj_scroll_to_y(s_panel, 0, LV_ANIM_OFF);
    bsp_lvgl_unlock();
}

void chat_ui_show(const char *title, const char *status, const char *body, const char *hint) {
    if (!bsp_lvgl_lock(1000)) return;
    set_view(VIEW_TEXT);
    set_accent(0x8a7352);
    lv_obj_set_style_text_color(s_title, lv_color_hex(0xf0c987), 0);
    lv_label_set_text(s_title, title);
    size_t n = strlen(status) + strlen(body) + 3;
    char *text = malloc(n);
    if (text) {
        snprintf(text, n, "%s%s%s", status, *status ? "\n\n" : "", body);
        set_body(text);
        free(text);
    } else {
        set_body(body);
    }
    char one_line[256];
    if (hint) {
        size_t size = strlen(hint);
        if (size >= sizeof(one_line)) size = sizeof(one_line) - 1;
        memcpy(one_line, hint, size);
        one_line[size] = 0;
        for (size_t i = 0; i < size; i++) if (one_line[i] == '\n') one_line[i] = ' ';
    }
    show_footer(hint ? one_line : NULL);
    lv_obj_scroll_to_y(s_panel, 0, LV_ANIM_OFF);
    bsp_lvgl_unlock();
}

void chat_ui_status(const char *status) {
    if (!bsp_lvgl_lock(1000)) return;
    set_body(status);
    lv_obj_scroll_to_y(s_panel, 0, LV_ANIM_OFF);
    bsp_lvgl_unlock();
}

void chat_ui_scroll(int delta) {
    if (!bsp_lvgl_lock(1000)) return;
    lv_obj_update_layout(s_panel);
    int current = lv_obj_get_scroll_y(s_panel);
    int next = passport_scroll_after(current, lv_obj_get_scroll_bottom(s_panel), delta);
    if (next != current) lv_obj_scroll_to_y(s_panel, next, LV_ANIM_OFF);
    bsp_lvgl_unlock();
}

bool chat_ui_battery(int soc) {
    if (!bsp_lvgl_lock(50)) return false;
    passport_battery_text(s_battery,soc);
    bsp_lvgl_unlock();
    return true;
}
