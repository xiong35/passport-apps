#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_i2c.h"
#include "chat_app.h"
#include "chat_core.h"
#include "cubee_assets.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "lvgl.h"
#include "reef_app.h"
#include "reef_assets.h"
#include "passport_footer.h"
#include "passport_battery_ui.h"
#include "passport_input.h"
#include "passport_settings.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <time.h>

LV_FONT_DECLARE(passport_cjk_16);

enum { APP_LAUNCHER, APP_CHAT, APP_REEF, APP_SETTINGS };
enum { LAUNCHER_ITEMS = 3 };
enum { DISPLAY_TIMEOUT_MS = 120000 };
typedef struct { bsp_btn_t button; bsp_btn_ev_t event; } key_event_t;
static atomic_int active;
static QueueHandle_t keys;
static unsigned selection;
static int battery=-1, launcher_battery_shown=-1;
static lv_obj_t *launcher_battery;
static lv_obj_t *launcher_index, *launcher_stage, *launcher_slides[LAUNCHER_ITEMS];
static lv_obj_t *launcher_title, *launcher_sub, *launcher_dots[LAUNCHER_ITEMS];
static passport_keybar_t launcher_actions;

static lv_obj_t *panel(lv_obj_t *parent, int x, int y, int w, int h, unsigned color) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, int x, int y, const char *text, unsigned color, bool latin) {
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_text_font(o, latin ? &lv_font_montserrat_14 : &passport_cjk_16, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_label_set_text(o, text);
    return o;
}

static void show(lv_obj_t *o, bool on) {
    if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void paint_selection(void) {
    static const char *const idx_labels[] = {"PASSPORT // 01", "PASSPORT // 02", "PASSPORT // 03"};
    static const char *const names[] = {"Cubee 随身问答", "海洋观察窗", "设备设置"};
    static const char *const details[] = {"开口问问，陪你聊聊", "片刻看海，记下相遇", "连接网络与校准时间"};
    uint32_t accent = selection == 0 ? 0xf0c987 : 0x88d9c8;

    lv_label_set_text(launcher_index, idx_labels[selection]);
    lv_obj_set_style_border_color(launcher_stage, lv_color_hex(accent), 0);
    lv_label_set_text(launcher_title, names[selection]);
    lv_label_set_text(launcher_sub, details[selection]);

    for (unsigned i = 0; i < LAUNCHER_ITEMS; i++) {
        show(launcher_slides[i], i == selection);
        lv_obj_set_size(launcher_dots[i], i == selection ? 18 : 6, 5);
        lv_obj_set_style_bg_color(launcher_dots[i], lv_color_hex(i == selection ? accent : 0x294252), 0);
    }
    int total_w = 18 + 6 + 6 + 12;
    int x = (240 - total_w) / 2;
    for (unsigned i = 0; i < LAUNCHER_ITEMS; i++) {
        int w = i == selection ? 18 : 6;
        lv_obj_set_pos(launcher_dots[i], x, 260);
        x += w + 6;
    }

    passport_keybar_slot(&launcher_actions, 0, "↑↓", "切换", 0xf4fbf9);
    passport_keybar_slot(&launcher_actions, 1, "○", selection == 1 ? "进入 · 长按常亮" : "进入", 0xf4fbf9);
}

static bool launcher(void) {
    if (!bsp_lvgl_lock(1000)) return false;
    lv_obj_t *old = lv_screen_active();
    lv_obj_t *page = panel(NULL, 0, 0, 240, 320, 0x0d161f);

    /* Top status bar */
    launcher_index = label(page, 14, 11, "PASSPORT // 01", 0x7fa4b2, true);
    launcher_battery=passport_battery_label(page,174,11,0x8ab0bc,battery);
    launcher_battery_shown=battery;
    lv_obj_t *clock_label=label(page,126,11,"",0x5c7f8e,true);
    lv_obj_set_width(clock_label,48);
    lv_obj_set_style_text_align(clock_label,LV_TEXT_ALIGN_RIGHT,0);
    time_t now = time(NULL);
    struct tm local;
    if (now >= 1700000000LL && localtime_r(&now, &local)) {
        lv_label_set_text_fmt(clock_label, "%02d:%02d", local.tm_hour, local.tm_min);
    }

    /* Hero preview stage (10px rounded frame, border drawn on top of clipped slides) */
    launcher_stage = panel(page, 15, 36, 210, 152, 0x142636);
    lv_obj_set_style_radius(launcher_stage, 10, 0);
    lv_obj_set_style_border_width(launcher_stage, 2, 0);
    lv_obj_set_style_border_color(launcher_stage, lv_color_hex(0xf0c987), 0);
    lv_obj_set_style_border_post(launcher_stage, true, 0);
    lv_obj_set_style_clip_corner(launcher_stage, true, 0);

    /* Slide 0: Cubee Voice AI */
    lv_obj_t *s0 = panel(launcher_stage, 0, 0, 206, 148, 0x221819);
    lv_obj_set_style_radius(s0, 8, 0);
    launcher_slides[0] = s0;
    lv_obj_t *s0_glow = panel(s0, 48, 24, 110, 100, 0x362422);
    lv_obj_set_style_radius(s0_glow, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *cubee_img = lv_image_create(s0);
    cubee_set_face(cubee_img, lv_image_create(cubee_img), CHAT_HAPPY, 1);
    lv_obj_center(cubee_img);
    lv_obj_t *s0_badge = panel(s0, 9, 9, 72, 19, 0x140f10);
    lv_obj_set_style_radius(s0_badge, 9, 0);
    lv_obj_t *s0_tag = label(s0_badge, 0, 2, "VOICE AI", 0xf0c987, true);
    lv_obj_set_width(s0_tag, lv_pct(100));
    lv_obj_set_style_text_align(s0_tag, LV_TEXT_ALIGN_CENTER, 0);

    /* Slide 1: Reef Ocean Window */
    lv_obj_t *s1 = panel(launcher_stage, 0, 0, 206, 148, 0x0b2230);
    lv_obj_set_style_radius(s1, 8, 0);
    lv_obj_set_style_clip_corner(s1, true, 0);
    launcher_slides[1] = s1;
    lv_obj_t *reef_bg = lv_image_create(s1);
    lv_image_set_src(reef_bg, &reef_backgrounds[0]);
    lv_image_set_pivot(reef_bg, 0, 0);
    lv_image_set_antialias(reef_bg, false);
    lv_image_set_scale(reef_bg, 512);
    lv_obj_set_pos(reef_bg, -16, -86);
    lv_obj_t *manta = lv_image_create(s1);
    const reef_frame_t *manta_frame = &reef_species[7].frames[0];
    reef_frame_source(manta, manta_frame);
    lv_image_set_antialias(manta, false);
    lv_image_set_scale(manta, 220);
    lv_obj_set_pos(manta, 32 + manta_frame->x, 48 + manta_frame->y);
    lv_obj_t *clown = lv_image_create(s1);
    const reef_frame_t *clown_frame = &reef_species[0].frames[0];
    reef_frame_source(clown, clown_frame);
    lv_image_set_antialias(clown, false);
    lv_image_set_scale(clown, 384);
    lv_obj_set_pos(clown, 134 + clown_frame->x, 72 + clown_frame->y);
    lv_obj_t *s1_badge = panel(s1, 9, 9, 78, 19, 0x081622);
    lv_obj_set_style_bg_opa(s1_badge, LV_OPA_80, 0);
    lv_obj_set_style_radius(s1_badge, 9, 0);
    lv_obj_t *s1_tag = label(s1_badge, 0, 2, "", 0xaef3e4, true);
    lv_label_set_text_fmt(s1_tag, "REEF %u", (unsigned)REEF_CATALOGUE_COUNT);
    lv_obj_set_width(s1_tag, lv_pct(100));
    lv_obj_set_style_text_align(s1_tag, LV_TEXT_ALIGN_CENTER, 0);

    /* Slide 2: Settings */
    lv_obj_t *s2 = panel(launcher_stage, 0, 0, 206, 148, 0x10202e);
    lv_obj_set_style_radius(s2, 8, 0);
    launcher_slides[2] = s2;
    lv_obj_t *s2_icon = panel(s2, 81, 34, 44, 44, 0x162d3f);
    lv_obj_set_style_radius(s2_icon, 10, 0);
    lv_obj_set_style_border_width(s2_icon, 2, 0);
    lv_obj_set_style_border_color(s2_icon, lv_color_hex(0x88d9c8), 0);
    lv_obj_t *s2_dot = panel(s2_icon, 15, 15, 10, 10, 0xe85d2a);
    lv_obj_set_style_radius(s2_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *s2_meta = label(s2, 0, 92, "WI-FI / CLOCK / ARK", 0x9ec2cc, true);
    lv_obj_set_width(s2_meta, 206);
    lv_obj_set_style_text_align(s2_meta, LV_TEXT_ALIGN_CENTER, 0);

    /* Centered title & subtitle */
    launcher_title = label(page, 16, 202, "", 0xf5fbfa, false);
    lv_obj_set_width(launcher_title, 208);
    lv_obj_set_style_text_align(launcher_title, LV_TEXT_ALIGN_CENTER, 0);

    launcher_sub = label(page, 16, 227, "", 0x8ab0bc, false);
    lv_obj_set_width(launcher_sub, 208);
    lv_obj_set_style_text_align(launcher_sub, LV_TEXT_ALIGN_CENTER, 0);

    for (unsigned i = 0; i < LAUNCHER_ITEMS; i++) {
        launcher_dots[i] = panel(page, 0, 260, 6, 5, 0x294252);
        lv_obj_set_style_radius(launcher_dots[i], 3, 0);
    }

    launcher_actions = passport_keybar_create(page, 0x1b3140, 0xf4fbf9, 0x86b1bc);
    paint_selection();
    lv_screen_load(page);
    if (old) lv_obj_delete(old);
    bsp_lvgl_unlock();
    return true;
}

static void on_button(bsp_btn_t button, bsp_btn_ev_t event, void *user) {
    (void)user;
    if (atomic_load(&active) == APP_CHAT) chat_app_capture(button, event);
    key_event_t key = {button, event};
    (void)xQueueSend(keys, &key, 0);
}

void app_main(void) {
    if (bsp_i2c_init() != ESP_OK || bsp_display_init() != ESP_OK || !bsp_lvgl_init()) {
        ESP_LOGE("passport", "Display init failed");
        return;
    }
    setenv("TZ", "CST-8", 1);
    tzset();
    bool battery_ok = bsp_battery_init() == ESP_OK;
    keys = xQueueCreate(24, sizeof(key_event_t));
    if (!keys || !launcher() || bsp_button_init(on_button, NULL) != ESP_OK) {
        ESP_LOGE("passport", "Launcher init failed");
        return;
    }
    bsp_display_backlight(75);
    bool blank = false, keep_awake = false;
    passport_press_t press = {0};
    int64_t battery_at = 0, last_input = esp_timer_get_time() / 1000;
    for (;;) {
        key_event_t key;
        bool input = xQueueReceive(keys, &key, pdMS_TO_TICKS(50)) == pdTRUE;
        int64_t now = esp_timer_get_time() / 1000;
        int app = atomic_load(&active);
        if (input && key.event != BSP_BTN_CLICK && key.event != BSP_BTN_DOUBLE) {
            last_input = now;
            bool waking = blank;
            if (waking) {
                blank = false;
                if (app == APP_REEF) reef_app_wake(now);
                bsp_display_backlight(75);
            }
            if (app == APP_REEF && key.button == BSP_BTN_DOWN && key.event == BSP_BTN_RELEASE)
                (void)reef_app_key(key.button, key.event, now);
            int action = passport_press_event(&press, key.button, key.event, waking);
            if (action != PASSPORT_KEY_IGNORE) {
                key.event = (bsp_btn_ev_t)action;
                if (app == APP_CHAT && chat_app_key(key.button, key.event, now * 1000)) {
                    chat_app_leave();
                    if (launcher()) atomic_store(&active, APP_LAUNCHER);
                } else if (app == APP_REEF && reef_app_key(key.button, key.event, now)) {
                    if (launcher()) {
                        reef_app_leave(now);
                        atomic_store(&active, APP_LAUNCHER);
                    }
                } else if (app == APP_SETTINGS && passport_settings_key(key.button, key.event)) {
                    if (launcher()) atomic_store(&active, APP_LAUNCHER);
                } else if (app == APP_LAUNCHER) {
                    if (key.event == BSP_BTN_CLICK && key.button != BSP_BTN_OK && bsp_lvgl_lock(1000)) {
                        selection = (selection + (key.button == BSP_BTN_UP ? LAUNCHER_ITEMS - 1 : 1)) % LAUNCHER_ITEMS;
                        paint_selection();
                        bsp_lvgl_unlock();
                    }
                    bool launch = key.button == BSP_BTN_OK &&
                        (key.event == BSP_BTN_CLICK || (selection == 1 && key.event == BSP_BTN_LONG));
                    if (launch) {
                        keep_awake = selection == 1 && key.event == BSP_BTN_LONG;
                        bool ok = selection == 0 ? chat_app_open() : selection == 1 ? reef_app_open(now) : passport_settings_open();
                        if (ok) atomic_store(&active, APP_CHAT + selection);
                        else (void)launcher();
                    }
                }
            }
        }
        app = atomic_load(&active);
        if (battery_ok && !blank && now >= battery_at &&
            (app != APP_CHAT || chat_app_can_blank())) {
            battery = bsp_battery_soc();
            battery_at = now + (battery < 0 ? 1000 : 60000);
        }
        if (app == APP_LAUNCHER && !blank && battery != launcher_battery_shown && bsp_lvgl_lock(50)) {
            passport_battery_text(launcher_battery,battery);
            launcher_battery_shown=battery;
            bsp_lvgl_unlock();
        } else if (app == APP_CHAT) {
            chat_app_tick(now * 1000, blank, battery);
            if (!chat_app_can_blank()) last_input = now;
        } else if (app == APP_REEF && !blank) {
            reef_app_battery(battery);
            reef_app_tick(now);
        } else if (app == APP_SETTINGS && !blank) {
            passport_settings_tick(now);
            if (!passport_settings_can_blank()) last_input = now;
        }
        if (!blank && now - last_input >= DISPLAY_TIMEOUT_MS && !(app == APP_REEF && keep_awake)) {
            if (app == APP_REEF) reef_app_sleep(now);
            blank = true;
            bsp_display_backlight(0);
        }
    }
}
