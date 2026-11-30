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

enum { HOTSPOT_TIMEOUT_MS=5*60*1000, SETTINGS_ITEMS=3 };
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
static lv_obj_t *s_card[SETTINGS_ITEMS], *s_body, *s_actions, *s_time, *s_status;

static lv_obj_t *label(lv_obj_t *parent,int x,int y,int width,unsigned color,const char *value) {
    lv_obj_t *o=lv_label_create(parent);
    lv_obj_set_pos(o,x,y);
    lv_obj_set_width(o,width);
    lv_obj_set_style_text_font(o,&passport_cjk_16,0);
    lv_obj_set_style_text_color(o,lv_color_hex(color),0);
    lv_label_set_text(o,value);
    return o;
}

static void show(lv_obj_t *o,bool on) {
    if(on) lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
}

static void cards(void) {
    for(unsigned i=0;i<SETTINGS_ITEMS;i++) {
        lv_obj_set_style_bg_color(s_card[i],lv_color_hex(i==s_selected?0x284954:0x1a2e3e),0);
        lv_obj_set_style_border_width(s_card[i],i==s_selected?1:0,0);
        show(s_card[i],!s_hotspot);
    }
    show(s_body,s_hotspot);
    lv_label_set_text(s_actions,s_hotspot?"长按上关闭热点   在浏览器完成设置":
                     "上下选择   确定进入   长按上回启动器");
}

static void refresh_time(void) {
    time_t now=time(NULL);
    struct tm local;
    if(!passport_clock_valid() || !localtime_r(&now,&local)) {
        lv_label_set_text(s_time,"时间待校准");
        return;
    }
    lv_label_set_text_fmt(s_time,"%04d-%02d-%02d  %02d:%02d",
                         local.tm_year+1900,local.tm_mon+1,local.tm_mday,local.tm_hour,local.tm_min);
}

bool passport_settings_open(void) {
    if(!bsp_lvgl_lock(1000)) return false;
    lv_obj_t *old=lv_screen_active(),*page=lv_obj_create(NULL);
    lv_obj_remove_style_all(page);
    lv_obj_set_style_bg_color(page,lv_color_hex(0x111d28),0);
    lv_obj_set_style_bg_opa(page,LV_OPA_COVER,0);
    lv_obj_remove_flag(page,LV_OBJ_FLAG_SCROLLABLE);
    label(page,24,24,192,0xfaf4e8,"设备设置");
    s_time=label(page,24,54,192,0xa9c4cc,"");
    static const char *const titles[]={"配网与方舟","联网校时","网络连接测试"};
    static const char *const details[]={"热点网页设置","使用已保存的 Wi-Fi","检查 Wi-Fi 和方舟"};
    for(unsigned i=0;i<SETTINGS_ITEMS;i++) {
        lv_obj_t *card=lv_obj_create(page);
        s_card[i]=card;
        lv_obj_remove_style_all(card);
        lv_obj_remove_flag(card,LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(card,19,83+i*51);
        lv_obj_set_size(card,202,46);
        lv_obj_set_style_bg_opa(card,LV_OPA_COVER,0);
        lv_obj_set_style_radius(card,9,0);
        lv_obj_set_style_border_color(card,lv_color_hex(0x83caba),0);
        label(card,12,0,181,0xeff8f7,titles[i]);
        label(card,12,20,181,0xa9c4cc,details[i]);
    }
    s_body=label(page,24,91,192,0xe8f5f3,"");
    lv_obj_set_style_text_line_space(s_body,-4,0);
    s_status=label(page,24,233,192,0xaed7c8,"");
    lv_obj_set_style_text_line_space(s_status,-5,0);
    s_actions=passport_footer(page,0x111d28,0xb5c8ce,"");
    s_selected=0;
    s_clock_at=0;
    cards();
    refresh_time();
    lv_screen_load(page);
    if(old) lv_obj_delete(old);
    bsp_lvgl_unlock();
    return true;
}

static void worker(void *arg) {
    switch((settings_job_t)(uintptr_t)arg) {
        case START_HOTSPOT:
            s_result=passport_portal_start(s_hotspot_info,sizeof(s_hotspot_info));
            break;
        case STOP_HOTSPOT:
            passport_portal_stop();
            s_result=ESP_OK;
            break;
        case SYNC_CLOCK:
            s_result=passport_net_connect();
            if(s_result==ESP_OK) s_result=passport_clock_sync();
            passport_net_stop();
            break;
        case TEST_NETWORK:
            s_probe_stage=PROBE_WIFI;
            s_probe_http=0;
            s_result=passport_net_connect();
            if(s_result==ESP_OK && !passport_clock_valid()) {
                s_probe_stage=PROBE_CLOCK;
                s_result=passport_clock_sync();
            }
            if(s_result==ESP_OK) {
                s_probe_stage=PROBE_HTTPS;
                s_result=passport_net_probe(&s_probe_http);
            }
            passport_net_stop();
            break;
        default: s_result=ESP_ERR_INVALID_ARG; break;
    }
    if(s_result!=ESP_OK) ESP_LOGW("passport_settings","Job failed: %s",esp_err_to_name(s_result));
    atomic_store(&s_finished,true);
    vTaskDelete(NULL);
}

static void start_job(settings_job_t job,const char *status) {
    s_job=job;
    atomic_store(&s_finished,false);
    unsigned stack=job==TEST_NETWORK?12288:6144;
    if(xTaskCreate(worker,"settings",stack,(void *)(uintptr_t)job,5,NULL)!=pdPASS) {
        s_job=IDLE;
        status="任务初始化失败";
    }
    lv_label_set_text(s_status,status);
}

bool passport_settings_key(bsp_btn_t button,bsp_btn_ev_t event) {
    if(s_job!=IDLE) return false;
    if(button==BSP_BTN_UP && event==BSP_BTN_LONG && !s_hotspot) return true;
    if(!bsp_lvgl_lock(30)) return false;
    if(s_hotspot) {
        if(button==BSP_BTN_UP && event==BSP_BTN_LONG) start_job(STOP_HOTSPOT,"正在关闭热点");
    } else if(event==BSP_BTN_CLICK) {
        if(button==BSP_BTN_OK) {
            static const settings_job_t jobs[]={START_HOTSPOT,SYNC_CLOCK,TEST_NETWORK};
            static const char *const pending[]={"正在开启热点","正在联网校时","正在测试连接"};
            start_job(jobs[s_selected],pending[s_selected]);
        } else {
            s_selected=(s_selected+(button==BSP_BTN_UP?SETTINGS_ITEMS-1:1))%SETTINGS_ITEMS;
            cards();
        }
    }
    bsp_lvgl_unlock();
    return false;
}

bool passport_settings_can_blank(void) {
    return s_job==IDLE && !s_hotspot;
}

static const char *network_result(void) {
    if(s_result==ESP_OK) return s_probe_http<500?"Wi-Fi 已连，方舟可达":"Wi-Fi 已连，方舟服务异常";
    if(s_probe_stage==PROBE_CLOCK) return "Wi-Fi 已连，需先校时";
    if(s_probe_stage==PROBE_HTTPS) return "Wi-Fi 已连，方舟不可达";
    return s_result==ESP_ERR_NOT_FOUND?"请先保存 Wi-Fi":"无法连接 Wi-Fi";
}

void passport_settings_tick(int64_t now_ms) {
    bool finished=s_job!=IDLE && atomic_load(&s_finished);
    unsigned revision=passport_portal_revision();
    bool changed=s_hotspot && revision!=s_revision;
    bool expired=s_hotspot && s_job==IDLE && now_ms>=s_hotspot_until;
    if(!finished && !changed && !expired && now_ms<s_clock_at) return;
    if(!bsp_lvgl_lock(20)) return;
    if(finished) {
        settings_job_t job=s_job;
        s_job=IDLE;
        if(job==START_HOTSPOT && s_result==ESP_OK) {
            s_hotspot=true;
            s_hotspot_until=now_ms+HOTSPOT_TIMEOUT_MS;
            lv_label_set_text(s_body,s_hotspot_info);
            lv_label_set_text(s_status,"");
            cards();
        } else if(job==STOP_HOTSPOT) {
            s_hotspot=false;
            s_hotspot_info[0]='\0';
            lv_label_set_text(s_body,"");
            lv_label_set_text(s_status,"热点已关闭");
            cards();
        } else if(job==SYNC_CLOCK) {
            lv_label_set_text(s_status,s_result==ESP_OK?"时间已校对":s_result==ESP_ERR_NOT_FOUND?
                              "请先保存 Wi-Fi":"校时失败，可用热点网页校对");
        } else if(job==TEST_NETWORK) lv_label_set_text(s_status,network_result());
        else lv_label_set_text(s_status,"热点启动失败，请重试");
    }
    if(changed && s_hotspot && s_job==IDLE) lv_label_set_text(s_status,"设置已保存");
    s_revision=revision;
    if(expired && s_hotspot) start_job(STOP_HOTSPOT,"正在关闭热点");
    if(now_ms>=s_clock_at || changed || finished) {
        refresh_time();
        s_clock_at=now_ms+1000;
    }
    bsp_lvgl_unlock();
}
