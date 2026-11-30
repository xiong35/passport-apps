#include "chat_core.h"
#include "chat_store.h"
#include "chat_net.h"
#include "chat_ark.h"
#include "chat_ui.h"
#include "bsp_audio.h"
#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_i2c.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *TAG = "passport_chat";
static chat_history_t s_history;
static chat_config_t s_config;
static chat_answer_t s_current;
static chat_mood_t s_mood;
static const esp_partition_t *s_audio;
static QueueHandle_t s_keys, s_jobs;
static atomic_bool s_ok_held, s_released, s_busy;
static atomic_bool s_ready;
static bool s_audio_ok, s_storage_ok;
static size_t s_dirty;
typedef struct { bsp_btn_t button; bsp_btn_ev_t event; } chat_key_event_t;
typedef enum { HOME, HISTORY, READING, MENU, SETUP } page_t;
static _Atomic page_t s_page;
static int s_selected;
static int64_t s_last_input;
static const char *HOME_HINT = "短按确定逗一逗 / 长按说话 / 长下键历史";
static const char *const LOCAL_THOUGHTS[] = {"云今天，大概也不想上班。", "没什么大事，想发会儿呆。", "有些问题，睡醒再想。", "今天的风，像在赶末班车。"};

static void memory_log(const char *phase) {
    ESP_LOGI(TAG, "%s heap=%u largest=%u minimum=%u", phase,
        (unsigned)esp_get_free_heap_size(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
        (unsigned)esp_get_minimum_free_heap_size());
}
static esp_err_t wipe_audio(void) {
    if (!s_audio) return ESP_ERR_NOT_FOUND;
    size_t length = (s_dirty + 4095) & ~4095u;
    for (size_t pos = 0; pos < length;) {
        size_t n = length - pos < 65536 ? length - pos : 65536;
        esp_err_t e = esp_partition_erase_range(s_audio, pos, n);
        if (e != ESP_OK) return e;
        pos += n; vTaskDelay(1);
    }
    s_dirty = 0; return ESP_OK;
}
static void select_home(void) {
    const chat_answer_t *recent = chat_recent_home(&s_history, time(NULL));
    if (recent) s_current = *recent;
    else {
        memset(&s_current,0,sizeof(s_current));
        strcpy(s_current.text,LOCAL_THOUGHTS[esp_random()%4]);
        s_current.pose=s_history.last_pose<3?s_history.last_pose:0;
        s_current.expression=CHAT_NEUTRAL;
    }
}
static void show_home(const char *status) {
    s_page=HOME; s_mood.base=s_current.expression; chat_mood_touch(&s_mood,esp_timer_get_time(),false);
    if (status && *status) chat_ui_show("暂时遇到问题",status,s_current.text,HOME_HINT);
    else chat_ui_result(&s_current,false);
}
static void show_history(void) {
    s_page = HISTORY;
    char status[80];
    snprintf(status, sizeof(status), "第 %d / %u 条，最新在前", s_history.count ? s_selected + 1 : 0, (unsigned)s_history.count);
    chat_ui_show("最近回答", status,
        s_history.count ? s_history.answers[s_history.count - 1 - s_selected].text : "还没有保存的回答。",
        "上下切换 / 确定阅读全文\n长按上键返回");
}
static void show_menu(void) {
    s_page = MENU;
    char body[200];
    snprintf(body, sizeof(body), "%s 回到问答\n\n%s 新对话\n\n%s 连接设置",
        s_selected == 0 ? ">" : " ", s_selected == 1 ? ">" : " ", s_selected == 2 ? ">" : " ");
    chat_ui_show("问答设置", "短按确定逗一逗", body, "上下选择 / 确定进入\n新对话保留阅读记录");
}
static void setup(void) {
    if (!s_storage_ok) { chat_ui_status("存储异常，无法保存设置"); return; }
    char info[400];
    chat_ui_status("正在开启设置热点");
    esp_err_t e = chat_setup_start(info, sizeof(info));
    if (e != ESP_OK) { chat_ui_status("热点启动失败，请重启后重试"); return; }
    s_page = SETUP;
    chat_ui_show("连接设置", "仅支持 2.4 GHz Wi-Fi", info, "上下滚动查看\n长按上键关闭热点");
}
static esp_err_t record(size_t *bytes) {
    *bytes = 0;
    esp_err_t e = bsp_audio_wake();
    if (e == ESP_OK) e = bsp_audio_set_format(16000, 16, 1);
    if (e != ESP_OK) return e;
    uint8_t *chunk = malloc(2048);
    if (!chunk) { bsp_audio_sleep(); return ESP_ERR_NO_MEM; }
    chat_ui_message("我在听。\n\n松开确定键发送。",CHAT_NEUTRAL,s_current.pose);
    memory_log("record");
    while (*bytes < CHAT_MAX_PCM && atomic_load(&s_ok_held) && !atomic_load(&s_released)) {
        size_t n = CHAT_MAX_PCM - *bytes < 2048 ? CHAT_MAX_PCM - *bytes : 2048;
        if ((e = bsp_audio_read(chunk, n)) != ESP_OK) break;
        /* Pre-erased raw partition: no filesystem allocation or erase during capture. */
        s_dirty = *bytes + n; /* Also erase a partially failed write. */
        if ((e = esp_partition_write(s_audio, *bytes, chunk, n)) != ESP_OK) break;
        *bytes += n;

    }
    free(chunk);
    esp_err_t sleep_error = bsp_audio_sleep();
    return e == ESP_OK ? sleep_error : e;
}
static void ask(void) {
    size_t bytes = 0;
    esp_err_t e = record(&bytes);
    char *answer = calloc(1, CHAT_TEXT_CAP);
    char id[CHAT_ID_CAP] = {0}, error[160] = {0};
    uint8_t expression=CHAT_NEUTRAL; bool saved=false;
    if (!answer) { snprintf(error, sizeof(error), "内存不足，请重启后重试。"); goto done; }
    if (e != ESP_OK) { snprintf(error, sizeof(error), "录音失败，请重启设备后重试。"); goto done; }
    if (bytes < 6400) { snprintf(error, sizeof(error), "录音太短，请看到提示后再说话。"); goto done; }
    chat_ui_status("正在连接 Wi-Fi");
    e = chat_net_connect(&s_config);
    if (e != ESP_OK) { snprintf(error, sizeof(error), "联网或校时失败。请检查 Wi-Fi 后重试。"); goto done; }
    chat_ui_message("嗯，让我想想。",CHAT_INSPECTING,s_current.pose); memory_log("before_https");
    e = chat_ark_ask(&s_config, s_history.previous_id, s_audio, bytes, answer, id, error);
    chat_net_stop(); memory_log("after_https");
    if (e != ESP_OK) goto done;
    if (!chat_decode_reply(answer,&expression)) { answer[0]=0; snprintf(error,sizeof(error),"回答格式不符，请重新提问。"); goto done; }
    chat_history_t *next = malloc(sizeof(*next));
    if (!next) { snprintf(error, sizeof(error), "回答已返回，但保存内存不足。"); goto done; }
    memcpy(next, &s_history, sizeof(*next));
    bool appended = chat_history_reply(next, answer, id, time(NULL), expression, esp_random());
    if (appended && chat_store_history(next) == ESP_OK) {
        memcpy(&s_history, next, sizeof(s_history));
        s_current=s_history.answers[s_history.count-1]; saved=true;
    } else snprintf(error, sizeof(error), "回答未保存，会话未推进。请检查存储。");
    free(next);
done:
    chat_net_stop();
    if (saved) show_home("");
    else if (answer && *answer) chat_ui_show("回答未保存",error,answer,HOME_HINT);
    else show_home(*error ? error : "请求失败，请重新提问");
    /* No automatic paid retry. Remove local recording even after network errors. */
    if (wipe_audio() != ESP_OK) { s_audio_ok = false; chat_ui_status("录音清理失败，请重启后重试"); }
    free(answer); s_page = HOME;
}
/* One entry-time attempt, never a periodic paid timer or automatic retry. */
static void entry_thought(void) {
    esp_err_t e=chat_net_connect(&s_config);
    if (e!=ESP_OK) { chat_net_stop(); return; }
    select_home(); show_home("");
    int64_t now=time(NULL);
    if (!chat_thought_due(&s_history,now)) { chat_net_stop(); return; }
    int64_t old_attempt=s_history.thought_attempt_at;
    s_history.thought_attempt_at=now;
    /* Reserve the cooldown durably BEFORE dispatch. Failure blocks the paid call. */
    if (chat_store_history(&s_history)!=ESP_OK) {
        s_history.thought_attempt_at=old_attempt;chat_net_stop();show_home("想法计时未保存，本次不请求。");return;
    }
    char *text=calloc(1,CHAT_TEXT_CAP);char error[160]={0};uint8_t expression=CHAT_NEUTRAL;
    if (!text) {chat_net_stop();return;}
    chat_ui_message("让我想一句。",CHAT_INSPECTING,s_current.pose);
    e=chat_ark_think(&s_config,esp_random(),text,error);chat_net_stop();
    if (e==ESP_OK && chat_decode_reply(text,&expression) && strlen(text)<CHAT_THOUGHT_CAP) {
        chat_history_t *next=malloc(sizeof(*next));
        if (next) {
            memcpy(next,&s_history,sizeof(*next));
            if (chat_thought_save(next,text,time(NULL),expression,esp_random()) && chat_store_history(next)==ESP_OK) {
                memcpy(&s_history,next,sizeof(s_history));s_current=s_history.thought;
            }
            free(next);
        }
    }
    /* Failed automatic thoughts keep the local phrase/cache. No extra request. */
    free(text);show_home("");
}
static void worker(void *arg) {
    (void)arg;
    s_audio = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "audio_tmp");
    s_storage_ok = chat_store_open(&s_history, &s_config) == ESP_OK;
    if (!s_storage_ok) { chat_history_init(&s_history); memset(&s_config, 0, sizeof(s_config)); }
    select_home();
    s_audio_ok = bsp_audio_init() == ESP_OK && s_audio && s_audio->size >= CHAT_MAX_PCM;
    if (s_audio_ok) {
        bsp_audio_sleep(); s_dirty = s_audio->size;
        chat_ui_status("正在准备录音空间");
        s_audio_ok = wipe_audio() == ESP_OK;
    }
    bool net_ok = chat_net_init() == ESP_OK;
    if (!s_storage_ok || !net_ok) chat_ui_show("初始化失败", "请通过 USB 查看错误信息", "存储或网络初始化失败。原有设置和记录没有被自动擦除。", "请重启后重试");
    else if (!chat_config_valid(&s_config)) setup();
    else { select_home(); show_home(""); entry_thought(); }
    s_ready = s_storage_ok && net_ok;
    atomic_store(&s_busy, false);
    int job;
    for (;;) {
        xQueueReceive(s_jobs, &job, portMAX_DELAY);
        ask();
        atomic_store(&s_busy, false);
    }
}
static void on_key(bsp_btn_t b, bsp_btn_ev_t e, void *arg) {
    (void)arg;
    /* An atomic stop signal cannot be lost if the UI event queue is full. No I/O. */
    if (b == BSP_BTN_OK && e == BSP_BTN_PRESS) {
        atomic_store(&s_ok_held, true);
        if (!atomic_load(&s_busy)) atomic_store(&s_released, false);
    }
    if (b == BSP_BTN_OK && e == BSP_BTN_RELEASE) {
        atomic_store(&s_released, true); atomic_store(&s_ok_held, false);
    }
    chat_key_event_t key = {b, e}; (void)xQueueSend(s_keys, &key, 0);
}
static void handle(const chat_key_event_t *k) {
    if (!s_ready || atomic_load(&s_busy)) return;
    if (k->button == BSP_BTN_UP && k->event == BSP_BTN_LONG) {
        if (s_page == SETUP) { chat_setup_stop(); show_home(""); }
        else if (s_page != HOME) show_home("");
        else { s_selected = 0; show_menu(); }
        return;
    }
    if (s_page==HOME && k->button==BSP_BTN_DOWN && k->event==BSP_BTN_LONG) {s_selected=0;show_history();return;}
    if (s_page == HOME && k->button == BSP_BTN_OK && k->event == BSP_BTN_LONG) {
        if (!chat_config_valid(&s_config)) { setup(); return; }
        if (!s_audio_ok) { chat_ui_status("录音不可用，请重启设备"); return; }
        if (!atomic_load(&s_ok_held) || atomic_load(&s_released)) return;
        atomic_store(&s_busy, true);
        int job = 1;
        if (xQueueSend(s_jobs, &job, 0) != pdTRUE) atomic_store(&s_busy, false);
        return;
    }
    if (k->event != BSP_BTN_CLICK) return;
    if (s_page == HOME || s_page == READING || s_page == SETUP) {
        if (k->button == BSP_BTN_UP) chat_ui_scroll(90);
        else if (k->button == BSP_BTN_DOWN) chat_ui_scroll(-90);
        else if (s_page==HOME) {chat_mood_touch(&s_mood,esp_timer_get_time(),true);chat_ui_avatar(CHAT_HAPPY,s_current.pose);}
        else if (s_page==READING) show_history();
    } else if (s_page == MENU) {
        if (k->button != BSP_BTN_OK) { s_selected = (s_selected + (k->button == BSP_BTN_UP ? 2 : 1)) % 3; show_menu(); }
        else if (s_selected == 0) show_home("");
        else if (s_selected == 2) setup();
        else {
            char previous[CHAT_ID_CAP]; strcpy(previous, s_history.previous_id);
            s_history.previous_id[0] = 0;
            if (chat_store_history(&s_history) != ESP_OK) { strcpy(s_history.previous_id, previous); chat_ui_status("保存失败，仍保留原会话"); }
            else show_home("");
        }
    } else if (s_page == HISTORY && s_history.count) {
        if (k->button == BSP_BTN_OK) {
            s_page = READING;
            chat_ui_result(&s_history.answers[s_history.count-1-s_selected],true);
        } else {
            int count = s_history.count;
            s_selected = (s_selected + (k->button == BSP_BTN_UP ? count - 1 : 1)) % count;
            show_history();
        }
    }
}
void app_main(void) {
    if (bsp_i2c_init() != ESP_OK || bsp_display_init() != ESP_OK || !bsp_lvgl_init()) { ESP_LOGE(TAG, "Display init failed"); return; }
    bsp_display_backlight(75); chat_ui_init();
    chat_ui_message("嗯，我来了。",CHAT_NEUTRAL,0);
    bool battery_ok = bsp_battery_init() == ESP_OK;
    s_keys = xQueueCreate(24, sizeof(chat_key_event_t)); s_jobs = xQueueCreate(1, sizeof(int));
    atomic_store(&s_busy, true);
    if (!s_keys || !s_jobs || xTaskCreate(worker, "chat_worker", 12288, NULL, 5, NULL) != pdPASS ||
        bsp_button_init(on_key, NULL) != ESP_OK) { chat_ui_status("任务或按键初始化失败"); return; }
    s_last_input = esp_timer_get_time();
    int64_t battery_at = 0, wake_until = 0;
    bool blank = false;
    chat_key_event_t k;
    for (;;) {
        if (xQueueReceive(s_keys, &k, pdMS_TO_TICKS(100)) == pdTRUE) {
            s_last_input = esp_timer_get_time();
            if (blank) { blank = false; bsp_display_backlight(75); wake_until = s_last_input + 700000; }
            if (!atomic_load(&s_busy) && s_page==HOME && k.event==BSP_BTN_PRESS) {
                chat_mood_touch(&s_mood,s_last_input,false);chat_ui_avatar(s_mood.base,s_current.pose);
            }
            if (s_last_input > wake_until) handle(&k);
        }
        int64_t now = esp_timer_get_time();
        if (!atomic_load(&s_busy) && now - battery_at > 60000000) { chat_ui_battery(battery_ok ? bsp_battery_soc() : -1); battery_at = now; }
        if (atomic_load(&s_busy)) s_last_input = now;
        if (!atomic_load(&s_busy) && s_page==HOME && !blank) chat_ui_avatar(chat_mood_at(&s_mood,now),s_current.pose);
        if (!blank && s_page != SETUP && now - s_last_input > CHAT_BLANK_US) { blank = true; bsp_display_backlight(0); }
        if (chat_setup_saved()) { vTaskDelay(pdMS_TO_TICKS(1000)); esp_restart(); }
    }
}
