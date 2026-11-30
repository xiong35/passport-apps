#include "passport_settings.h"

#include "bsp_display.h"
#include "passport_footer.h"
#include "passport_net.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

LV_FONT_DECLARE(passport_cjk_16);

enum { HOTSPOT_TIMEOUT_MS = 5 * 60 * 1000, SETTINGS_ITEMS = 3 };
typedef enum { IDLE, START_HOTSPOT, STOP_HOTSPOT, SYNC_CLOCK, TEST_NETWORK } settings_job_t;
static atomic_bool s_finished;
static settings_job_t s_job;
static esp_err_t s_result;
typedef enum { PROBE_WIFI, PROBE_CLOCK, PROBE_HTTPS } probe_stage_t;
static probe_stage_t s_probe_stage;
static int s_probe_http;
static char s_hotspot_info[192];
static bool s_hotspot;
static unsigned s_revision, s_selected;
static int64_t s_hotspot_until, s_clock_at;
static lv_obj_t *s_card[SETTINGS_ITEMS], *s_idx[SETTINGS_ITEMS], *s_title[SETTINGS_ITEMS], *s_sub[SETTINGS_ITEMS];
static lv_obj_t *s_hotspot_card, *s_body, *s_status_box, *s_status, *s_time;
static passport_keybar_t s_actions;

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, unsigned color, int radius) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, int x, int y, int width, unsigned color, const char *value, bool latin) {
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_width(o, width);
    lv_obj_set_style_text_font(o, latin ? &lv_font_montserrat_14 : &passport_cjk_16, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(o, value);
    return o;
}

static void show(lv_obj_t *o, bool on) {
    if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void cards(void) {
    for (unsigned i = 0; i < SETTINGS_ITEMS; i++) {
        bool sel = i == s_selected;
        lv_obj_set_style_bg_color(s_card[i], lv_color_hex(sel ? 0xeef5f3 : 0x112230), 0);
        lv_obj_set_style_border_color(s_card[i], lv_color_hex(sel ? 0xeef5f3 : 0x1d3445), 0);
        lv_obj_set_style_border_width(s_card[i], sel ? 2 : 1, 0);
        lv_obj_set_style_text_color(s_idx[i], lv_color_hex(sel ? 0xe85d2a : 0x5e8394), 0);
        lv_obj_set_style_text_color(s_title[i], lv_color_hex(sel ? 0x0d161f : 0xe4f2f0), 0);
        lv_obj_set_style_text_color(s_sub[i], lv_color_hex(sel ? 0x455a64 : 0x7fa3b0), 0);
        show(s_card[i], !s_hotspot);
    }
    show(s_hotspot_card, s_hotspot);
    if (s_hotspot) {
        passport_keybar_slot(&s_actions, 0, "↑长", "关闭热点", 0xff8c5a);
        passport_keybar_slot(&s_actions, 1, "", "手机浏览器配网", 0);
        passport_keybar_slot(&s_actions, 2, "", "", 0);
    } else {
        passport_keybar_slot(&s_actions, 0, "↑↓", "选择", 0xf4fbf9);
        passport_keybar_slot(&s_actions, 1, "●", "确认", 0xff8c5a);
        passport_keybar_slot(&s_actions, 2, "↑长", "返回", 0xf4fbf9);
    }
}

static void refresh_time(void) {
    time_t now = time(NULL);
    struct tm local;
    if (!passport_clock_valid() || !localtime_r(&now, &local)) {
        lv_obj_set_style_text_font(s_time, &passport_cjk_16, 0);
        lv_label_set_text(s_time, "时间待校准");
        return;
    }
    lv_obj_set_style_text_font(s_time, &lv_font_montserrat_14, 0);
    lv_label_set_text_fmt(s_time, "%02d/%02d %02d:%02d",
                          local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min);
}

bool passport_settings_open(void) {
    if (!bsp_lvgl_lock(1000)) return false;
    lv_obj_t *old = lv_screen_active();
    lv_obj_t *page = box(NULL, 0, 0, 240, 320, 0x0d161f, 0);

    /* Top bar: orange indicator + SETTINGS + right clock */
    box(page, 14, 15, 6, 6, 0xe85d2a, LV_RADIUS_CIRCLE);
    lv_obj_t *heading = label(page, 25, 10, 100, 0xeef8f6, "SETTINGS", true);
    lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_LEFT, 0);
    s_time = label(page, 118, 10, 108, 0x7fa4b2, "", true);
    lv_obj_set_style_text_align(s_time, LV_TEXT_ALIGN_RIGHT, 0);

    static const char *const indices[] = {"01", "02", "03"};
    static const char *const titles[] = {"配网与方舟", "联网校时", "网络连接测试"};
    static const char *const details[] = {"热点网页设置", "使用已保存的 Wi-Fi", "检查 Wi-Fi 和方舟"};
    for (unsigned i = 0; i < SETTINGS_ITEMS; i++) {
        lv_obj_t *card = box(page, 13, 40 + i * 60, 214, 52, 0x112230, 7);
        s_card[i] = card;
        s_idx[i] = label(card, 11, 17, 26, 0x5e8394, indices[i], true);
        s_title[i] = label(card, 0, -2, lv_pct(100), 0xe4f2f0, titles[i], false);
        s_sub[i] = label(card, 0, 19, lv_pct(100), 0x7fa3b0, details[i], false);
    }

    /* Hotspot card (orange 2px border) */
    s_hotspot_card = box(page, 13, 40, 214, 174, 0x112331, 8);
    lv_obj_set_style_border_width(s_hotspot_card, 2, 0);
    lv_obj_set_style_border_color(s_hotspot_card, lv_color_hex(0xe85d2a), 0);
    box(s_hotspot_card, 12, 14, 6, 6, 0xff8c5a, LV_RADIUS_CIRCLE);
    label(s_hotspot_card, 0, 9, lv_pct(100), 0xff8c5a, "AP MODE", true);
    s_body = label(s_hotspot_card, 12, 34, 186, 0xe8f5f3, "", false);
    lv_obj_set_style_text_line_space(s_body, 1, 0);

    /* Recessed terminal status bar */
    s_status_box = box(page, 13, 226, 214, 52, 0x0a121a, 6);
    lv_obj_set_style_border_width(s_status_box, 1, 0);
    lv_obj_set_style_border_color(s_status_box, lv_color_hex(0x1d3546), 0);
    s_status = label(s_status_box, 9, 6, 194, 0x88d9c8, "", false);
    lv_obj_set_style_text_line_space(s_status, -2, 0);

    s_actions = passport_keybar_create(page, 0x1b3140, 0xf4fbf9, 0x86b1bc);
    s_selected = 0;
    s_clock_at = 0;
    cards();
    refresh_time();
    lv_screen_load(page);
    if (old) lv_obj_delete(old);
    bsp_lvgl_unlock();
    return true;
}

static void worker(void *arg) {
    switch ((settings_job_t)(uintptr_t)arg) {
        case START_HOTSPOT:
            s_result = passport_portal_start(s_hotspot_info, sizeof(s_hotspot_info));
            break;
        case STOP_HOTSPOT:
            passport_portal_stop();
            s_result = ESP_OK;
            break;
        case SYNC_CLOCK:
            s_result = passport_net_connect();
            if (s_result == ESP_OK) s_result = passport_clock_sync();
            passport_net_stop();
            break;
        case TEST_NETWORK:
            s_probe_stage = PROBE_WIFI;
            s_probe_http = 0;
            s_result = passport_net_connect();
            if (s_result == ESP_OK && !passport_clock_valid()) {
                s_probe_stage = PROBE_CLOCK;
                s_result = passport_clock_sync();
            }
            if (s_result == ESP_OK) {
                s_probe_stage = PROBE_HTTPS;
                s_result = passport_net_probe(&s_probe_http);
            }
            passport_net_stop();
            break;
        default: s_result = ESP_ERR_INVALID_ARG; break;
    }
    if (s_result != ESP_OK) ESP_LOGW("passport_settings", "Job failed: %s", esp_err_to_name(s_result));
    atomic_store(&s_finished, true);
    vTaskDelete(NULL);
}

static void start_job(settings_job_t job, const char *status) {
    s_job = job;
    atomic_store(&s_finished, false);
    unsigned stack = job == TEST_NETWORK ? 12288 : 6144;
    if (xTaskCreate(worker, "settings", stack, (void *)(uintptr_t)job, 5, NULL) != pdPASS) {
        s_job = IDLE;
        status = "任务初始化失败";
    }
    lv_label_set_text(s_status, status);
}

bool passport_settings_key(bsp_btn_t button, bsp_btn_ev_t event) {
    if (s_job != IDLE) return false;
    if (button == BSP_BTN_UP && event == BSP_BTN_LONG && !s_hotspot) return true;
    if (!bsp_lvgl_lock(30)) return false;
    if (s_hotspot) {
        if (button == BSP_BTN_UP && event == BSP_BTN_LONG) start_job(STOP_HOTSPOT, "正在关闭热点");
    } else if (event == BSP_BTN_CLICK) {
        if (button == BSP_BTN_OK) {
            static const settings_job_t jobs[] = {START_HOTSPOT, SYNC_CLOCK, TEST_NETWORK};
            static const char *const pending[] = {"正在开启热点", "正在联网校时", "正在测试连接"};
            start_job(jobs[s_selected], pending[s_selected]);
        } else {
            s_selected = (s_selected + (button == BSP_BTN_UP ? SETTINGS_ITEMS - 1 : 1)) % SETTINGS_ITEMS;
            cards();
        }
    }
    bsp_lvgl_unlock();
    return false;
}

bool passport_settings_can_blank(void) {
    return s_job == IDLE && !s_hotspot;
}

static const char *network_result(void) {
    if (s_result == ESP_OK) return s_probe_http < 500 ? "Wi-Fi 已连，方舟可达" : "Wi-Fi 已连，方舟服务异常";
    if (s_probe_stage == PROBE_CLOCK) return "Wi-Fi 已连，需先校时";
    if (s_probe_stage == PROBE_HTTPS) return "Wi-Fi 已连，方舟不可达";
    return s_result == ESP_ERR_NOT_FOUND ? "请先保存 Wi-Fi" : "无法连接 Wi-Fi";
}

void passport_settings_tick(int64_t now_ms) {
    bool finished = s_job != IDLE && atomic_load(&s_finished);
    unsigned revision = passport_portal_revision();
    bool changed = s_hotspot && revision != s_revision;
    bool expired = s_hotspot && s_job == IDLE && now_ms >= s_hotspot_until;
    if (!finished && !changed && !expired && now_ms < s_clock_at) return;
    if (!bsp_lvgl_lock(20)) return;
    if (finished) {
        settings_job_t job = s_job;
        s_job = IDLE;
        if (job == START_HOTSPOT && s_result == ESP_OK) {
            s_hotspot = true;
            s_hotspot_until = now_ms + HOTSPOT_TIMEOUT_MS;
            lv_label_set_text(s_body, s_hotspot_info);
            lv_label_set_text(s_status, "");
            cards();
        } else if (job == STOP_HOTSPOT) {
            s_hotspot = false;
            s_hotspot_info[0] = '\0';
            lv_label_set_text(s_body, "");
            lv_label_set_text(s_status, "热点已关闭");
            cards();
        } else if (job == SYNC_CLOCK) {
            lv_label_set_text(s_status, s_result == ESP_OK ? "时间已校对" : s_result == ESP_ERR_NOT_FOUND
                              ? "请先保存 Wi-Fi" : "校时失败，可用热点网页校对");
        } else if (job == TEST_NETWORK) {
            lv_label_set_text(s_status, network_result());
        } else {
            lv_label_set_text(s_status, "热点启动失败，请重试");
        }
    }
    if (changed && s_hotspot && s_job == IDLE) lv_label_set_text(s_status, "设置已保存");
    s_revision = revision;
    if (expired && s_hotspot) start_job(STOP_HOTSPOT, "正在关闭热点");
    if (now_ms >= s_clock_at || changed || finished) {
        refresh_time();
        s_clock_at = now_ms + 1000;
    }
    bsp_lvgl_unlock();
}
