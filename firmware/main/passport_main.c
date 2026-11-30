#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_i2c.h"
#include "chat_app.h"
#include "chat_core.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "lvgl.h"
#include "reef_app.h"
#include "passport_footer.h"
#include "passport_input.h"
#include "passport_settings.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <time.h>

LV_FONT_DECLARE(passport_cjk_16);

enum { APP_LAUNCHER, APP_CHAT, APP_REEF, APP_SETTINGS };
enum { LAUNCHER_ITEMS=3, CARD_HEIGHT=55, CARD_GAP=10 };
enum { DISPLAY_TIMEOUT_MS=120000 };
typedef struct { bsp_btn_t button; bsp_btn_ev_t event; } key_event_t;
static atomic_int active;
static QueueHandle_t keys;
static unsigned selection;
static lv_obj_t *launcher_cards[LAUNCHER_ITEMS], *launcher_actions;

static lv_obj_t *panel(lv_obj_t *parent,int x,int y,int w,int h,unsigned color) {
    lv_obj_t *o=lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o,x,y);
    lv_obj_set_size(o,w,h);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(o,lv_color_hex(color),0);
    lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent,int x,int y,const char *text,unsigned color) {
    lv_obj_t *o=lv_label_create(parent);
    lv_obj_set_pos(o,x,y);
    lv_obj_set_style_text_font(o,&passport_cjk_16,0);
    lv_obj_set_style_text_color(o,lv_color_hex(color),0);
    lv_label_set_text(o,text);
    return o;
}

static void paint_selection(void) {
    for (unsigned i=0;i<LAUNCHER_ITEMS;i++) {
        bool selected=i==selection;
        lv_obj_set_style_bg_color(launcher_cards[i],lv_color_hex(selected?0x284954:0x1a2e3e),0);
        lv_obj_set_style_outline_width(launcher_cards[i],selected?1:0,0);
    }
    lv_label_set_text(launcher_actions,selection==1 ?
        "上下选择   确定进海洋   长按确定保持亮屏" :
        selection==0?"上下选择   确定进入随身问答":"上下选择   确定进入设备设置");
}

static bool launcher(void) {
    if (!bsp_lvgl_lock(1000)) return false;
    lv_obj_t *old=lv_screen_active();
    lv_obj_t *page=panel(NULL,0,0,240,320,0x111d28);
    label(page,24,28,"Passport",0xfaf4e8);
    static const char *const names[]={"Cubee  随身问答","海洋观察窗","设备设置"};
    static const char *const details[]={"按住说话 " CHAT_RECORD_LIMIT_TEXT,"看海  收集图鉴","配网与校时"};
    const int deck_height=LAUNCHER_ITEMS*CARD_HEIGHT+(LAUNCHER_ITEMS-1)*CARD_GAP;
    for(unsigned i=0;i<LAUNCHER_ITEMS;i++) {
        int y=(320-deck_height)/2+(CARD_HEIGHT+CARD_GAP)*i;
        lv_obj_t *card=panel(page,19,y,202,CARD_HEIGHT,0x1a2e3e);
        launcher_cards[i]=card;
        lv_obj_set_style_radius(card,9,0);
        lv_obj_set_style_outline_color(card,lv_color_hex(0x83caba),0);
        lv_obj_set_style_outline_pad(card,-1,0);
        lv_obj_t *name=label(card,0,0,names[i],0xeff8f7);
        lv_obj_t *detail=label(card,0,0,details[i],0xa9c4cc);
        lv_obj_align(name,LV_ALIGN_LEFT_MID,12,-13);
        lv_obj_align(detail,LV_ALIGN_LEFT_MID,12,9);
    }
    launcher_actions=passport_footer(page,0x111d28,0xb5c8ce,"");
    paint_selection();
    lv_screen_load(page);
    if(old) lv_obj_delete(old);
    bsp_lvgl_unlock();
    return true;
}

static void on_button(bsp_btn_t button,bsp_btn_ev_t event,void *user) {
    (void)user;
    if(atomic_load(&active)==APP_CHAT) chat_app_capture(button,event);
    key_event_t key={button,event};
    (void)xQueueSend(keys,&key,0);
}

void app_main(void) {
    if(bsp_i2c_init()!=ESP_OK || bsp_display_init()!=ESP_OK || !bsp_lvgl_init()) {
        ESP_LOGE("passport","Display init failed");
        return;
    }
    setenv("TZ","CST-8",1);
    tzset();
    bool battery_ok=bsp_battery_init()==ESP_OK;
    keys=xQueueCreate(24,sizeof(key_event_t));
    if(!keys || !launcher() || bsp_button_init(on_button,NULL)!=ESP_OK) {
        ESP_LOGE("passport","Launcher init failed");
        return;
    }
    bsp_display_backlight(75);
    bool blank=false, keep_awake=false;
    int battery=-1;
    passport_press_t press={0};
    int64_t battery_at=0, last_input=esp_timer_get_time()/1000;
    for(;;) {
        key_event_t key;
        bool input=xQueueReceive(keys,&key,pdMS_TO_TICKS(50))==pdTRUE;
        int64_t now=esp_timer_get_time()/1000;
        int app=atomic_load(&active);
        if(input && key.event!=BSP_BTN_CLICK && key.event!=BSP_BTN_DOUBLE) {
            last_input=now;
            bool waking=blank;
            if(waking) {
                blank=false;
                if(app==APP_REEF) reef_app_wake(now);
                bsp_display_backlight(75);
            }
            if(app==APP_REEF && key.button==BSP_BTN_DOWN && key.event==BSP_BTN_RELEASE)
                (void)reef_app_key(key.button,key.event,now);
            int action=passport_press_event(&press,key.button,key.event,waking);
            if(action!=PASSPORT_KEY_IGNORE) {
                key.event=(bsp_btn_ev_t)action;
                if(app==APP_CHAT && chat_app_key(key.button,key.event,now*1000)) {
                    chat_app_leave();
                    if(launcher()) atomic_store(&active,APP_LAUNCHER);
                } else if(app==APP_REEF && reef_app_key(key.button,key.event,now)) {
                    if(launcher()) {
                        reef_app_leave(now);
                        atomic_store(&active,APP_LAUNCHER);
                    }
                } else if(app==APP_SETTINGS && passport_settings_key(key.button,key.event)) {
                    if(launcher()) atomic_store(&active,APP_LAUNCHER);
                } else if(app==APP_LAUNCHER) {
                    if(key.event==BSP_BTN_CLICK && key.button!=BSP_BTN_OK && bsp_lvgl_lock(1000)) {
                        selection=(selection+(key.button==BSP_BTN_UP?LAUNCHER_ITEMS-1:1))%LAUNCHER_ITEMS;
                        paint_selection();
                        bsp_lvgl_unlock();
                    }
                    bool launch=key.button==BSP_BTN_OK &&
                        (key.event==BSP_BTN_CLICK || (selection==1 && key.event==BSP_BTN_LONG));
                    if(launch) {
                        keep_awake=selection==1 && key.event==BSP_BTN_LONG;
                        bool ok=selection==0?chat_app_open():selection==1?reef_app_open(now):passport_settings_open();
                        if(ok) atomic_store(&active,APP_CHAT+selection);
                        else (void)launcher();
                    }
                }
            }
        }
        app=atomic_load(&active);
        if(app==APP_CHAT) {
            if(battery_ok && now>=battery_at && chat_app_can_blank()) {
                battery=bsp_battery_soc();
                battery_at=now+60000;
            }
            chat_app_tick(now*1000,blank,battery);
            if(!chat_app_can_blank()) last_input=now;
        } else if(app==APP_REEF && !blank) {
            reef_app_tick(now);
        } else if(app==APP_SETTINGS && !blank) {
            passport_settings_tick(now);
            if(!passport_settings_can_blank()) last_input=now;
        }
        if(!blank && now-last_input>=DISPLAY_TIMEOUT_MS && !(app==APP_REEF && keep_awake)) {
            if(app==APP_REEF) reef_app_sleep(now);
            blank=true;
            bsp_display_backlight(0);
        }
    }
}
