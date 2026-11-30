#include "chat_ui.h"
#include "cubee_assets.h"
#include "bsp_display.h"
#include "lvgl.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
LV_FONT_DECLARE(passport_cjk_16);
static lv_obj_t *s_title, *s_panel, *s_body, *s_hint, *s_battery, *s_avatar;
static lv_obj_t *s_shadow, *s_shadow2, *s_tail, *s_margin, *s_footer, *s_history, *s_talk;
static uint8_t s_face = 255, s_pose = 255;
static bool s_conversation;
static lv_obj_t *label(lv_obj_t *parent, int x, int y, int w, uint32_t color, bool latin) {
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, x, y); lv_obj_set_width(o, w);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(o, latin ? &lv_font_montserrat_14 : &passport_cjk_16, 0);
    lv_obj_set_style_text_line_space(o, 1, 0);
    return o;
}
static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color, int radius) {
    lv_obj_t *o = lv_obj_create(parent); lv_obj_remove_style_all(o);
    lv_obj_set_pos(o,x,y); lv_obj_set_size(o,w,h);
    lv_obj_set_style_bg_color(o,lv_color_hex(color),0); lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
    lv_obj_set_style_radius(o,radius,0); lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
    return o;
}
static void visible(lv_obj_t *o, bool on) { if (on) lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN); }
void chat_ui_init(void) {
    if (!bsp_lvgl_lock(1000)) return;
    lv_obj_t *screen = lv_obj_create(NULL); lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen,lv_color_hex(0x302925),0); lv_obj_set_style_bg_opa(screen,LV_OPA_COVER,0);
    lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);
    box(screen,18,18,5,5,0xd99b7c,1);
    s_title = label(screen,29,12,128,0xf0e4d4,true); lv_label_set_text(s_title,"CUBEE");
    s_battery = label(screen,169,13,52,0xbdaa96,true); lv_obj_set_style_text_align(s_battery,LV_TEXT_ALIGN_RIGHT,0); lv_label_set_text(s_battery,"--%");
    s_shadow2 = box(screen,18,46,210,155,0x4b3d30,16);
    s_shadow = box(screen,16,44,210,155,0xad967b,16);
    s_panel = box(screen,12,40,210,155,0xeadfcb,16);
    lv_obj_set_style_border_color(s_panel,lv_color_hex(0xf8ecd8),0); lv_obj_set_style_border_width(s_panel,1,0);
    lv_obj_set_style_pad_left(s_panel,18,0); lv_obj_set_style_pad_right(s_panel,12,0);
    lv_obj_set_style_pad_top(s_panel,9,0); lv_obj_set_style_pad_bottom(s_panel,10,0);
    lv_obj_add_flag(s_panel,LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(s_panel,LV_DIR_VER);
    lv_obj_set_scrollbar_mode(s_panel,LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_bg_color(s_panel,lv_color_hex(0x91715c),LV_PART_SCROLLBAR);
    s_body = label(s_panel,0,0,177,0x3d3028,false);
    s_margin = box(screen,24,54,1,125,0xd2b49c,0);
    s_tail = box(screen,40,187,14,14,0xeadfcb,3);
    lv_obj_set_style_transform_pivot_x(s_tail,7,0); lv_obj_set_style_transform_pivot_y(s_tail,7,0); lv_obj_set_style_transform_rotation(s_tail,450,0);
    s_avatar = lv_image_create(screen); lv_obj_set_pos(s_avatar,16,190);
    s_footer = box(screen,15,276,209,1,0x675342,0);
    s_history = label(screen,17,282,105,0xccb397,false); lv_label_set_text(s_history,"长下 历史");
    s_talk = box(screen,119,281,105,32,0xc78267,8);
    lv_obj_set_style_border_color(s_talk,lv_color_hex(0xde9c7e),0); lv_obj_set_style_border_width(s_talk,1,0);
    lv_obj_t *talk_label = label(s_talk,0,-1,105,0xfff1df,false); lv_obj_set_style_text_align(talk_label,LV_TEXT_ALIGN_CENTER,0); lv_label_set_text(talk_label,"按住说话");
    s_hint = label(screen,17,278,205,0xbdaa96,false); lv_label_set_long_mode(s_hint,LV_LABEL_LONG_SCROLL_CIRCULAR); lv_obj_set_height(s_hint,32);
    lv_screen_load(screen); bsp_lvgl_unlock();
}
/* Stored text is untouched; unsupported display glyphs become explicit '?'. */
static void set_body(const char *text) {
    size_t len = strlen(text), out = 0;
    char *safe = malloc(len + 1);
    if (!safe) { lv_label_set_text(s_body,"显示内存不足"); return; }
    for (size_t i = 0; i < len;) {
        size_t start = i; unsigned char c = text[i++]; uint32_t cp = c;
        unsigned extra = c < 0x80 ? 0 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
        if (extra) { cp = c & ((1u << (6-extra))-1); for (unsigned n=0;n<extra&&i<len;n++) cp=(cp<<6)|(text[i++]&63); }
        lv_font_glyph_dsc_t glyph = {0};
        bool has = cp=='\n'||cp=='\r'||cp=='\t'||(lv_font_get_glyph_dsc(&passport_cjk_16,&glyph,cp,0)&&!glyph.is_placeholder);
        if (has) { memcpy(safe+out,text+start,i-start); out+=i-start; } else safe[out++]='?';
    }
    safe[out]=0; lv_label_set_text(s_body,safe); free(safe);
}
static void mode(bool conversation, bool history) {
    s_conversation=conversation;
    visible(s_avatar,conversation); visible(s_tail,conversation); visible(s_margin,conversation);
    visible(s_footer,conversation); visible(s_history,conversation&&!history); visible(s_talk,conversation&&!history);
    visible(s_hint,!conversation||history);
    int height=conversation?155:220;
    lv_obj_set_height(s_panel,height); lv_obj_set_height(s_shadow,height); lv_obj_set_height(s_shadow2,height);
    lv_obj_set_style_text_font(s_title,conversation?&lv_font_montserrat_14:&passport_cjk_16,0);
    lv_obj_set_pos(s_title,conversation?29:17,conversation?12:4);
}
static void avatar(uint8_t expression, uint8_t pose) {
    if (expression>=CHAT_EXPRESSION_COUNT) expression=CHAT_NEUTRAL;
    if (pose>2) pose=0;
    if (s_face==expression&&s_pose==pose) return;
    s_face=expression;s_pose=pose;lv_image_set_src(s_avatar,cubee_images[expression][pose]);
}
void chat_ui_result(const chat_answer_t *answer, bool history) {
    if (!bsp_lvgl_lock(1000)) return;
    mode(true,history);lv_label_set_text(s_title,"CUBEE");set_body(answer->text);avatar(answer->expression,answer->pose);
    if (history) lv_label_set_text(s_hint,"上下滚动 / 确定返回历史");
    lv_obj_scroll_to_y(s_panel,0,LV_ANIM_OFF);bsp_lvgl_unlock();
}
void chat_ui_message(const char *text, uint8_t expression, uint8_t pose) {
    if (!bsp_lvgl_lock(1000)) return;
    mode(true,true);lv_label_set_text(s_title,"CUBEE");set_body(text);avatar(expression,pose);
    lv_label_set_text(s_hint,"");lv_obj_scroll_to_y(s_panel,0,LV_ANIM_OFF);bsp_lvgl_unlock();
}
void chat_ui_avatar(uint8_t expression, uint8_t pose) {
    if (!bsp_lvgl_lock(1000)) return;
    if (s_conversation) avatar(expression,pose);
    bsp_lvgl_unlock();
}
void chat_ui_show(const char *title,const char *status,const char *body,const char *hint) {
    if (!bsp_lvgl_lock(1000)) return;
    mode(false,false);lv_label_set_text(s_title,title);
    /* Operational errors and settings belong in the page, not a permanent chat caption. */
    size_t n=strlen(status)+strlen(body)+3; char *text=malloc(n);
    if(text){snprintf(text,n,"%s%s%s",status,*status?"\n\n":"",body);set_body(text);free(text);}else set_body(body);
    char one_line[256];size_t size=strlen(hint);if(size>=sizeof(one_line))size=sizeof(one_line)-1;
    memcpy(one_line,hint,size);one_line[size]=0;for(size_t i=0;i<size;i++)if(one_line[i]=='\n')one_line[i]=' ';
    lv_label_set_text(s_hint,one_line);lv_obj_scroll_to_y(s_panel,0,LV_ANIM_OFF);bsp_lvgl_unlock();
}
void chat_ui_status(const char *status) {
    if (!bsp_lvgl_lock(1000)) return;
    set_body(status);lv_obj_scroll_to_y(s_panel,0,LV_ANIM_OFF);bsp_lvgl_unlock();
}
void chat_ui_scroll(int delta) {
    if (!bsp_lvgl_lock(1000)) return;
    lv_obj_scroll_by(s_panel,0,delta,LV_ANIM_OFF);bsp_lvgl_unlock();
}
void chat_ui_battery(int soc) {
    if (!bsp_lvgl_lock(1000)) return;
    if(soc<0)lv_label_set_text(s_battery,"--%");else lv_label_set_text_fmt(s_battery,"%d%%",soc);
    bsp_lvgl_unlock();
}
