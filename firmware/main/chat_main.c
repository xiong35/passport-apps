#include "chat_core.h"
#include "chat_app.h"
#include "chat_store.h"
#include "passport_net.h"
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
static QueueHandle_t s_jobs;
static atomic_bool s_worker_live;
static atomic_bool s_ok_held, s_released, s_busy;
static atomic_bool s_ready;
static bool s_audio_ok, s_storage_ok;
enum { JOB_STOP, JOB_RECORD, JOB_THOUGHT };
static size_t s_dirty;
typedef struct { bsp_btn_t button; bsp_btn_ev_t event; } chat_key_event_t;
typedef enum { HOME, HISTORY, READING, MENU } page_t;
enum { MENU_HOME, MENU_THOUGHT, MENU_NEW_CHAT, MENU_EXIT, MENU_COUNT };
static _Atomic page_t s_page;
static char s_home_notice[160];
static int s_selected;
static int64_t s_battery_at;
static const char *HOME_HINT = "长按说话 " CHAT_RECORD_LIMIT_TEXT "   短按确定互动   长下键历史";
static const char *const ARK_SETUP_HINT="先在设备设置里连好方舟，我们就能聊了。";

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
        s_current.pose=s_history.last_pose<3?s_history.last_pose:0;
        s_current.expression=CHAT_NEUTRAL;
    }
}
static void show_home(void) {
    s_page=HOME;
    s_mood.base=s_current.expression;
    chat_mood_touch(&s_mood,esp_timer_get_time(),false);
    if(*s_home_notice) chat_ui_show("Cubee","",s_home_notice,HOME_HINT);
    else if(*s_current.text) chat_ui_result(&s_current,false);
    else chat_ui_message("按住确定，就可以和我说话。",CHAT_NEUTRAL,s_current.pose,HOME_HINT);
}

static void show_home_notice(const char *notice) {
    snprintf(s_home_notice,sizeof(s_home_notice),"%s",notice?notice:"");
    show_home();
}

static void show_history(void) {
    s_page = HISTORY;
    char status[80];
    snprintf(status, sizeof(status), "第 %d / %u 条，最新在前", s_history.count ? s_selected + 1 : 0, (unsigned)s_history.count);
    chat_ui_show("最近回答", status,
        s_history.count ? s_history.answers[s_history.count - 1 - s_selected].text : "这里会留着以后想回看的回答。",
        "上下切换   确定看全文   长按上回问答");
}
static void show_menu(void) {
    s_page = MENU;
    char body[220];
    snprintf(body,sizeof(body),"%s 回到问答\n%s 换一句想法\n%s 新对话\n%s 返回启动器",
        s_selected==MENU_HOME?">":" ",s_selected==MENU_THOUGHT?">":" ",
        s_selected==MENU_NEW_CHAT?">":" ",s_selected==MENU_EXIT?">":" ");
    chat_ui_show("问答菜单","",body,"上下选择   确定进入   长按上回问答");
}
static const char *connect_for_ark(void) {
    esp_err_t e=passport_net_connect();
    if(e==ESP_ERR_NOT_FOUND) return "还没设置 Wi-Fi，先到设备设置连上吧。";
    if(e!=ESP_OK) return "没连上 Wi-Fi，可以到设备设置检查连接。";
    if(!passport_clock_valid() && passport_clock_sync()!=ESP_OK)
        return "Wi-Fi 连上了，先到设备设置校对时间吧。";
    return NULL;
}

static esp_err_t record(size_t *bytes) {
    *bytes = 0;
    esp_err_t e = bsp_audio_wake();
    if (e == ESP_OK) e = bsp_audio_set_format(16000, 16, 1);
    if (e != ESP_OK) return e;
    uint8_t *chunk = malloc(2048);
    if (!chunk) { bsp_audio_sleep(); return ESP_ERR_NO_MEM; }
    chat_ui_message("在听呢，" CHAT_RECORD_LIMIT_TEXT "。",CHAT_NEUTRAL,s_current.pose,
                    "继续按住说话   松开或到时发送");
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
    if (!answer) { snprintf(error, sizeof(error), "这次内存不够，重启后再试试。"); goto done; }
    if (e != ESP_OK) { snprintf(error, sizeof(error), "刚才没录上，重启设备后再试试。"); goto done; }
    if (bytes < 6400) { snprintf(error, sizeof(error), "刚才没听清，看到提示再说一遍吧。"); goto done; }
    chat_ui_status("等我连上 Wi-Fi。");
    const char *network_issue=connect_for_ark();
    if(network_issue) {
        snprintf(error,sizeof(error),"%s",network_issue);
        goto done;
    }
    chat_ui_message("我想想，一会儿就好。",CHAT_INSPECTING,s_current.pose,"");
    memory_log("before_https");
    e = chat_ark_ask(&s_config, s_history.previous_id, s_audio, bytes, answer, id, error);
    passport_net_stop(); memory_log("after_https");
    if (e != ESP_OK) goto done;
    if (!chat_decode_reply(answer,&expression)) { answer[0]=0; snprintf(error,sizeof(error),"这次没接到完整的回答，可以再问一次。"); goto done; }
    chat_history_t *next = malloc(sizeof(*next));
    if (!next) { snprintf(error, sizeof(error), "回答收到了，这次暂时存不下来。"); goto done; }
    memcpy(next, &s_history, sizeof(*next));
    bool appended = chat_history_reply(next, answer, id, time(NULL), expression, esp_random());
    if (appended && chat_store_history(next) == ESP_OK) {
        memcpy(&s_history, next, sizeof(s_history));
        s_current=s_history.answers[s_history.count-1]; saved=true;
    } else snprintf(error, sizeof(error), "这次没存下来，原来的对话还在。");
    free(next);
done:
    passport_net_stop();
    if(saved) show_home_notice(NULL);
    else if(answer && *answer) chat_ui_show("这次没存下来",error,answer,HOME_HINT);
    else show_home_notice(*error?error:"刚才没接上，再问一次就好。");
    /* No automatic paid retry. Remove local recording even after network errors. */
    if (wipe_audio() != ESP_OK) { s_audio_ok = false; chat_ui_status("临时录音没清理完，重启后再试试。"); }
    free(answer); s_page = HOME;
}
/* Entry attempts are throttled. An explicit menu request can refresh immediately. */
static void generate_thought(bool manual) {
    char error[160]={0};
    char *text=NULL;
    const char *notice;
    chat_ui_message("等我连上 Wi-Fi。",CHAT_NEUTRAL,s_current.pose,"");
    notice=connect_for_ark();
    if(notice) goto done;
    if(!chat_config_valid(&s_config)) {
        notice=ARK_SETUP_HINT;
        goto done;
    }
    if(!manual) select_home();
    int64_t now=time(NULL);
    if(!manual && !chat_thought_due(&s_history,now)) goto done;

    text=calloc(1,CHAT_TEXT_CAP);
    if(!text) {
        notice="这次内存不够，过会儿再试试。";
        goto done;
    }
    int64_t old_attempt=s_history.thought_attempt_at;
    if(now>old_attempt) s_history.thought_attempt_at=now;
    /* A paid request must reserve the automatic cooldown durably. */
    if(chat_store_history(&s_history)!=ESP_OK) {
        s_history.thought_attempt_at=old_attempt;
        notice="这次准备时没存好，过会儿再试试。";
        goto done;
    }

    chat_ui_message("我想到一点小事。",CHAT_INSPECTING,s_current.pose,"");
    esp_err_t result=chat_ark_think(&s_config,esp_random(),text,error);
    passport_net_stop();
    if(result!=ESP_OK) {
        notice=*error?error:"刚才没接上，可以再换一句。";
        goto done;
    }
    uint8_t expression=CHAT_NEUTRAL;
    if(!chat_decode_reply(text,&expression) || strlen(text)>=CHAT_THOUGHT_CAP) {
        notice="这次没接到完整的想法，可以再换一句。";
        goto done;
    }
    chat_history_t *next=malloc(sizeof(*next));
    if(!next) {
        notice="这句暂时存不下来，可以再试试。";
        goto done;
    }
    memcpy(next,&s_history,sizeof(*next));
    bool saved=chat_thought_save(next,text,time(NULL),expression,esp_random()) &&
               chat_store_history(next)==ESP_OK;
    if(saved) {
        memcpy(&s_history,next,sizeof(s_history));
        s_current=s_history.thought;
    } else notice="这句暂时存不下来，可以再试试。";
    free(next);
done:
    passport_net_stop();
    free(text);
    show_home_notice(notice);
}
static void worker(void *arg) {
    (void)arg;
    static bool initialized;
    s_storage_ok=chat_store_open(&s_history,&s_config)==ESP_OK;
    if(!s_storage_ok) { chat_history_init(&s_history); memset(&s_config,0,sizeof(s_config)); }
    if (!initialized) {
        s_audio = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "audio_tmp");
        s_audio_ok = bsp_audio_init() == ESP_OK && s_audio && s_audio->size >= CHAT_MAX_PCM;
        if (s_audio_ok) {
            bsp_audio_sleep();
            s_dirty = s_audio->size;
            chat_ui_status("我在准备录音。");
            s_audio_ok = wipe_audio() == ESP_OK;
        }
        initialized = true;
    }
    select_home();
    if (!s_storage_ok) chat_ui_show("暂时打不开", "可以先重启设备。", "存储暂时没准备好。", "长按上回启动器");
    else generate_thought(false);
    s_ready = s_storage_ok;
    atomic_store(&s_busy, false);
    int job;
    for (;;) {
        if (xQueueReceive(s_jobs, &job, portMAX_DELAY) != pdTRUE) continue;
        if (job==JOB_STOP) break;
        if (job==JOB_RECORD) ask();
        else if(job==JOB_THOUGHT) generate_thought(true);
        atomic_store(&s_busy, false);
    }
    atomic_store(&s_worker_live, false);
    vTaskDelete(NULL);
}

void chat_app_capture(bsp_btn_t b, bsp_btn_ev_t e) {
    /* An atomic stop signal cannot be lost if the UI event queue is full. No I/O. */
    if (b == BSP_BTN_OK && e == BSP_BTN_PRESS) {
        atomic_store(&s_ok_held, true);
        if (!atomic_load(&s_busy)) atomic_store(&s_released, false);
    }
    if (b == BSP_BTN_OK && e == BSP_BTN_RELEASE) {
        atomic_store(&s_released, true); atomic_store(&s_ok_held, false);
    }
}

static void enqueue_job(int job) {
    atomic_store(&s_busy,true);
    if (xQueueSend(s_jobs,&job,0)!=pdTRUE) atomic_store(&s_busy,false);
}

bool chat_app_key(bsp_btn_t button, bsp_btn_ev_t event, int64_t now_us) {
    chat_key_event_t key = {button,event};
    const chat_key_event_t *k = &key;
    if (atomic_load(&s_busy)) return false;
    if (!s_ready) return k->button==BSP_BTN_UP && k->event==BSP_BTN_LONG;
    if (s_page==HOME && k->event==BSP_BTN_PRESS) {
        chat_mood_touch(&s_mood,now_us,false);
        chat_ui_avatar(s_mood.base,s_current.pose);
    }
    if (k->button == BSP_BTN_UP && k->event == BSP_BTN_LONG) {
        if (s_page != HOME) show_home();
        else { s_selected = 0; show_menu(); }
        return false;
    }
    if (s_page==HOME && k->button==BSP_BTN_DOWN && k->event==BSP_BTN_LONG) {s_selected=0;show_history();return false;}
    if (s_page == HOME && k->button == BSP_BTN_OK && k->event == BSP_BTN_LONG) {
        if (!chat_config_valid(&s_config)) { show_home_notice(ARK_SETUP_HINT); return false; }
        if (!s_audio_ok) { chat_ui_status("录音暂时用不了，重启后再试试。"); return false; }
        if (!atomic_load(&s_ok_held) || atomic_load(&s_released)) return false;
        enqueue_job(JOB_RECORD);
        return false;
    }
    if (k->event != BSP_BTN_CLICK) return false;
    if (s_page == HOME || s_page == READING) {
        if (k->button == BSP_BTN_UP) chat_ui_scroll(90);
        else if (k->button == BSP_BTN_DOWN) chat_ui_scroll(-90);
        else if (s_page==HOME) {chat_mood_touch(&s_mood,esp_timer_get_time(),true);chat_ui_avatar(CHAT_HAPPY,s_current.pose);}
        else if (s_page==READING) show_history();
    } else if (s_page == MENU) {
        if(k->button!=BSP_BTN_OK) {
            s_selected=(s_selected+(k->button==BSP_BTN_UP?MENU_COUNT-1:1))%MENU_COUNT;
            show_menu();
        } else if(s_selected==MENU_HOME) show_home();
        else if(s_selected==MENU_THOUGHT) enqueue_job(JOB_THOUGHT);
        else if(s_selected==MENU_EXIT) return true;
        else {
            char previous[CHAT_ID_CAP]; strcpy(previous, s_history.previous_id);
            s_history.previous_id[0] = 0;
            if (chat_store_history(&s_history) != ESP_OK) { strcpy(s_history.previous_id, previous); chat_ui_status("这次没存下来，上一段对话还在。"); }
            else show_home();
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
    return false;
}

bool chat_app_open(void) {
    if (!s_jobs) s_jobs=xQueueCreate(1,sizeof(int));
    if (!s_jobs || !chat_ui_init()) return false;
    xQueueReset(s_jobs);
    s_page=HOME;
    s_battery_at=0;
    s_home_notice[0]=0;
    atomic_store(&s_ok_held,false);
    atomic_store(&s_released,false);
    atomic_store(&s_ready,false);
    atomic_store(&s_busy,true);
    atomic_store(&s_worker_live,true);
    chat_ui_message("我准备一下。",CHAT_NEUTRAL,0,"");
    if (xTaskCreate(worker,"chat_worker",12288,NULL,5,NULL)!=pdPASS) {
        atomic_store(&s_worker_live,false);
        atomic_store(&s_busy,false);
        chat_ui_status("暂时没准备好，重试一下吧。");
        return false;
    }
    return true;
}

void chat_app_leave(void) {
    if (!atomic_load(&s_worker_live)) return;
    int stop=JOB_STOP;
    if (xQueueSend(s_jobs,&stop,0)==pdTRUE) {
        while (atomic_load(&s_worker_live)) vTaskDelay(1);
    }
}

bool chat_app_can_blank(void) {
    return !atomic_load(&s_busy);
}

void chat_app_tick(int64_t now, bool blank, int battery) {
    if (!atomic_load(&s_busy) && now-s_battery_at>=60000000) {
        chat_ui_battery(battery);
        s_battery_at=now;
    }
    if (!atomic_load(&s_busy) && s_page==HOME && !blank)
        chat_ui_avatar(chat_mood_at(&s_mood,now),s_current.pose);
}
