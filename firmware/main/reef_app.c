#include "reef_app.h"

#include "bsp_display.h"
#include "esp_log.h"
#include "esp_random.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "reef_assets.h"
#include "passport_footer.h"
#include "passport_battery_ui.h"
#include "passport_geometry.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

LV_FONT_DECLARE(passport_cjk_16);

enum { VIEW_WIDTH=REEF_W, VIEW_HEIGHT=320, NO_CLOCK=1440, GRID_COUNT=REEF_GRID_COUNT, GRID_W=48, GRID_H=44,
       FOREGROUND_COUNT=REEF_MAX_GROUP+6, SHADOW_MEMBERS=4,
       SILHOUETTE_COUNT=REEF_SHADOW_SLOTS*SHADOW_MEMBERS, CATALOGUE_REPEAT_MS=300,
       BUBBLES_PER_BURST=3, BUBBLE_LIFE_MS=1700, BUBBLE_STAGGER_MS=200,
       SHADOW_BUBBLE_LIFE_MS=16400, SHADOW_BUBBLE_STAGGER_MS=520 };
typedef struct {
    uint8_t species, count;
    uint32_t seed;
    int64_t born_ms, next_bubble;
    int height;
    reef_swim_t swim;
    reef_travel_t travel;
} visitor_t;
typedef struct {
    uint8_t species, count;
    uint32_t seed;
    int64_t born_ms;
    unsigned size;
    int height;
    reef_swim_t swim;
    reef_travel_t travel;
} silhouette_t;
typedef struct {
    int64_t born_ms;
    int x,y;
    uint8_t size;
} bubble_burst_t;
typedef struct { uint8_t r,g,b,opacity,sun; } reef_tone_t;
enum { MENU_OBSERVE, MENU_CATALOGUE, MENU_EXIT, MENU_COUNT };

static const char *const names[] = {
    "珊瑚礁", "外海", "深海"
};
static int battery=-1;
static const reef_camera_t far_camera={REEF_CENTER_X,REEF_CENTER_Y,REEF_FAR};
static const char *const phase_names[] = {"深夜", "清晨", "白天", "黄昏"};
static const reef_tone_t daytones[] = {
    {5,13,44,159,26}, {78,63,134,88,102}, {0,0,0,0,255}, {130,58,107,96,102},
};

enum { MANUAL_SWITCH_MS=2500, MANUAL_SWITCH_HELD=-1 };

static struct {
    reef_window_t window;
    nvs_handle_t storage;
    bool loaded, writable, active, sleeping;
    reef_page_t page, menu_from;
    unsigned menu_selected;
    uint8_t selected, focus, order[REEF_SLOTS], order_count;
    bool recorded_focus, near, via_wide;
    uint8_t reveal[REEF_SLOTS];
    int64_t live_ms, last_ms, next_arrival, focused_at, visible_since;
    reef_encounter_plan_t arrivals;
    int64_t stamp_until, mark_until, message_until, scale_until, last_light;
    int64_t move_started, order_until;
    unsigned move_ms;
    int64_t fast_turn_at, manual_switch_until;
    reef_rotation_t shadows;
    reef_mask_t large_species;
    reef_camera_t camera, camera_from;
    visitor_t visitors[REEF_SLOTS];
    silhouette_t silhouettes[REEF_SHADOW_SLOTS];
    bubble_burst_t bubbles[REEF_SLOTS], shadow_bubbles;
    int64_t next_shadow_bubbles;
    lv_obj_t *bubble_ring[REEF_SLOTS][BUBBLES_PER_BURST], *shadow_ring[BUBBLES_PER_BURST];
    lv_obj_t *screen, *background, *light, *light_clip;
    lv_obj_t *sprite[FOREGROUND_COUNT], *shadow[SILHOUETTE_COUNT], *marker, *reticle[8], *stamp, *caption, *scale, *detail;
    lv_obj_t *dimmed[FOREGROUND_COUNT];
    lv_obj_t *cell[GRID_COUNT], *thumb[GRID_COUNT], *grid_name;
    lv_obj_t *detail_bg, *detail_meta, *detail_name, *detail_size, *detail_intro;
    passport_keybar_t detail_actions;
    lv_obj_t *menu_battery;
    lv_obj_t *menu_card[MENU_COUNT], *menu_label[MENU_COUNT];
    uint8_t grid_start, grid_selected;
    reef_tone_t drawn_tone;
    int light_x,light_opacity;
} s;

static uint32_t epoch(void) {
    time_t current = time(NULL);
    return current >= 1700000000LL && (uint64_t)current <= UINT32_MAX ? (uint32_t)current : 0;
}

static unsigned game_time(void) {
    time_t now = epoch();
    struct tm local;
    if (!now || !localtime_r(&now,&local)) return NO_CLOCK;
    return reef_game_minute(local.tm_hour*60u+local.tm_min)+(local.tm_sec>=30);
}

static unsigned phase(unsigned minute) {
    if (minute < 300 || minute >= 1140) return 0;
    if (minute < 420) return 1;
    if (minute < 1020) return 2;
    return 3;
}

static uint8_t mix(uint8_t a, uint8_t b, unsigned n, unsigned den) {
    return (uint8_t)((a*(den-n)+b*n+den/2)/den);
}

static reef_tone_t tone(unsigned minute, unsigned habitat) {
    if (habitat==REEF_DEEP_SEA) return daytones[2];
    if (minute==NO_CLOCK) return (reef_tone_t){7,19,57,85,102};
    static const unsigned times[] = {0,240,360,480,960,1080,1200,1440};
    static const unsigned ids[] = {0,0,1,2,2,3,0,0};
    for(unsigned i=1;i<sizeof(times)/sizeof(times[0]);i++) {
        if(minute>=times[i]) continue;
        const reef_tone_t a=daytones[ids[i-1]], b=daytones[ids[i]];
        unsigned n=minute-times[i-1],d=times[i]-times[i-1];
        return (reef_tone_t){mix(a.r,b.r,n,d),mix(a.g,b.g,n,d),mix(a.b,b.b,n,d),
                             mix(a.opacity,b.opacity,n,d),mix(a.sun,b.sun,n,d)};
    }
    return daytones[0];
}

static bool save(void) {
    return s.writable &&
        nvs_set_blob(s.storage,"observation_v4",&s.window.saved,sizeof(s.window.saved))==ESP_OK &&
        nvs_commit(s.storage)==ESP_OK;
}

static void load(void) {
    if (s.loaded) return;
    s.loaded=true;
    s.writable=nvs_flash_init()==ESP_OK &&
        nvs_open("passport_reef",NVS_READWRITE,&s.storage)==ESP_OK;
    reef_saved_t stored={0};
    size_t size=sizeof(stored);
    bool found=s.writable && nvs_get_blob(s.storage,"observation_v4",&stored,&size)==ESP_OK &&
        size==sizeof(stored);
    if(s.writable && !found) {
        /* v4 appends the cycle anchor after the v3 payload and its padding. */
        stored=(reef_saved_t){0};
        size=offsetof(reef_saved_t,first_game_day);
        found=nvs_get_blob(s.storage,"observation_v3",&stored,&size)==ESP_OK &&
            size==offsetof(reef_saved_t,first_game_day);
    }
    if(s.writable && !found) {
        reef_saved_v2_t old={0};
        size=sizeof(old);
        if(nvs_get_blob(s.storage,"observation_v2",&old,&size)==ESP_OK && size==sizeof(old)) {
            reef_saved_migrate_v2(&stored,&old);
            found=true;
        }
    }
    if(s.writable && !found) {
        reef_saved_v1_t old={0};
        size=sizeof(old);
        if(nvs_get_blob(s.storage,"observation_v1",&old,&size)==ESP_OK && size==sizeof(old)) {
            reef_saved_migrate(&stored,&old);
            found=true;
        }
    }
    reef_window_init(&s.window,found?&stored:NULL);
}

static void visible(lv_obj_t *object, bool on) {
    if(on) lv_obj_remove_flag(object,LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(object,LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t *box(lv_obj_t *parent,int x,int y,int w,int h,uint32_t color) {
    lv_obj_t *o=lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o,x,y);
    lv_obj_set_size(o,w,h);
    lv_obj_set_style_bg_color(o,lv_color_hex(color),0);
    lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t *text(lv_obj_t *parent,int x,int y,int w,uint32_t color,const char *content) {
    lv_obj_t *o=lv_label_create(parent);
    lv_obj_set_pos(o,x,y);
    lv_obj_set_width(o,w);
    lv_obj_set_style_text_font(o,&passport_cjk_16,0);
    lv_obj_set_style_text_color(o,lv_color_hex(color),0);
    lv_obj_set_style_text_line_space(o,-7,0);
    lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);
    lv_label_set_text(o,content);
    return o;
}

static lv_obj_t *image(lv_obj_t *parent) {
    lv_obj_t *o=lv_image_create(parent);
    lv_image_set_pivot(o,0,0);
    lv_image_set_antialias(o,false);
    return o;
}

static int limit(int value,int low,int high) {
    return value<low?low:value>high?high:value;
}

static int abs_distance(int value) {
    return value<0?-value:value;
}

static bool is_large(unsigned id) {
    return reef_species[id].frames[0].canvas_w*reef_species[id].scale>=120 ||
           reef_species[id].frames[0].canvas_h*reef_species[id].scale>=96;
}

static int surface_anchor(unsigned id) {
    /* Percentage of the visible height where the sprite meets the waterline. */
    switch(id+1) {
        case 24: return 0;
        case 59: return 15;
        case 64: return 8;
        case 65: return 40;
        case 98: return 78;
        case 99: return 45;
        case 101: return 44;
        default: return -1;
    }
}

static reef_layer_t water_layer(unsigned id) {
    if(reef_species[id].bottom) return REEF_BOTTOM_BAND;
    return surface_anchor(id)>=0?REEF_SURFACE_BAND:REEF_WATER_COLUMN;
}

/* Vertical shift to keep differently sized sprites on one waterline or substrate. */
static int anchor_shift(int anchor,int height,unsigned size) {
    if(anchor<0) return 0;
    return (256-(int)size)*height*(anchor-50)/(256*100);
}

static reef_swim_t layer_swim(unsigned id,uint32_t seed,unsigned travel) {
    reef_swim_t swim=reef_swim(id,seed,travel);
    reef_layer_t layer=water_layer(id);
    if(layer==REEF_SURFACE_BAND && swim.sway>1) swim.sway=1;
    if(layer==REEF_BOTTOM_BAND && swim.sway>3) swim.sway=3;
    return swim;
}

static void spawn(unsigned slot,unsigned id,unsigned room) {
    const reef_species_asset_t *a=&reef_species[id];
    uint32_t seed=esp_random();
    unsigned count=reef_group_count(id,game_time(),esp_random());
    if(count>room) count=room;
    int width=a->frames[0].canvas_w*a->scale;
    int height=a->frames[0].canvas_h*a->scale;
    /* The maximum group offset, jitter, and largest member must start offscreen. */
    unsigned padding=count>1?112:12;
    reef_swim_t swim=layer_swim(id,seed,VIEW_WIDTH+width+2*padding);
    if(count>1 && water_layer(id)==REEF_WATER_COLUMN) {
        /* Keep schools cohesive and away from the bezel on their largest bends. */
        swim.sway=swim.sway*2/3;
    }
    int extent=0;
    reef_layer_t layer=water_layer(id);
    for(unsigned i=1;i<count;i++) {
        int dy=reef_group_member(id,layer,i,seed,0).dy;
        int reach=abs_distance(dy)+8; /* Allow the full excursion of the local wobble. */
        if(reach>extent) extent=reach;
    }
    int margin=height/2+swim.sway+extent;
    int water_top=s.window.saved.habitat==REEF_OPEN_SEA?82:REEF_WATER_TOP;
    int low=water_top+margin, high=REEF_WATER_BOTTOM-margin;
    int y=low<high?low+(seed>>12)%(high-low+1):(water_top+REEF_WATER_BOTTOM)/2;
    if(a->bottom) y=REEF_WATER_BOTTOM-height/2-swim.sway-6;
    int anchor=surface_anchor(id);
    if(anchor>=0) y=82+height*(50-anchor)/100;
    unsigned stay=(unsigned)swim.travel*1000/swim.speed;
    if(s.order_count) s.order_until=0;
    s.reveal[slot]=0;
    s.visitors[slot]=(visitor_t){
        .species=id,.count=count,.seed=seed,.born_ms=s.live_ms,.height=y,.swim=swim,
        .travel=reef_travel(swim,stay),
        .next_bubble=s.live_ms+3000+seed%7501,
    };
}

static void spawn_silhouette(unsigned slot,unsigned id,unsigned minute) {
    uint32_t seed=esp_random();
    const reef_species_asset_t *a=&reef_species[id];
    unsigned size=a->scale>1 || is_large(id)?220+seed%161:78+seed%87;
    unsigned count=reef_group_count(id,minute,esp_random());
    if(count>SHADOW_MEMBERS) count=SHADOW_MEMBERS;
    unsigned width=(a->silhouette->canvas_w*size+255)/256;
    unsigned padding=count>1?64:12;
    reef_swim_t swim=layer_swim(id,esp_random(),VIEW_WIDTH+width+2*padding);
    swim.turn=false;
    swim.home=false;
    unsigned stay=(uint32_t)swim.travel*2400/swim.speed;
    if(stay>105000) stay=105000;
    int top=s.window.saved.habitat==REEF_OPEN_SEA?114:72;
    int height=a->bottom?246:top+(int)(seed%96);
    int anchor=surface_anchor(id);
    if(anchor>=0) height=82+(int)(a->silhouette->canvas_h*size/256)*(50-anchor)/100;
    s.silhouettes[slot]=(silhouette_t){
        .species=id,.count=count,.seed=seed,.born_ms=s.live_ms,.size=size,.height=height,
        .swim=swim,.travel=reef_travel(swim,stay),
    };
}

static reef_mask_t visitor_pool(void) {
    return reef_habitat_species(s.window.saved.habitat);
}

static void reset_visitors(void) {
    for(unsigned i=0;i<REEF_SLOTS;i++) {
        s.visitors[i].species=REEF_NONE;
        s.reveal[i]=0;
    }
    memset(s.bubbles,0,sizeof(s.bubbles));
    s.shadow_bubbles=(bubble_burst_t){0};
    s.next_shadow_bubbles=s.live_ms+6000+esp_random()%12001;
    s.focus=REEF_NONE;
    s.near=false;
    s.move_ms=0;
    s.order_count=0;
    s.visible_since=-1;
    s.camera=far_camera;
    s.mark_until=0;
    s.message_until=0;
    s.scale_until=0;
    s.shadows=(reef_rotation_t){.last=REEF_NONE};
    reef_mask_t pool=visitor_pool();
    s.large_species=(reef_mask_t){0};
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        if(reef_has(pool,id) && is_large(id)) reef_mark(&s.large_species,id,true);
    }
    for(unsigned i=0;i<REEF_SHADOW_SLOTS;i++) s.silhouettes[i].species=REEF_NONE;
    s.arrivals=(reef_encounter_plan_t){0};
    bool coral=s.window.saved.habitat==REEF_NEARSHORE;
    unsigned min_wait=coral?1800:3000;
    unsigned max_wait=coral?4800:REEF_MAX_QUIET_MS;
    s.next_arrival=s.live_ms+min_wait+esp_random()%(max_wait-min_wait+1);
}

static bool update_encounters(bool draining) {
    reef_mask_t pool=visitor_pool(), eligible=pool;
    bool large_in_front=false;
    unsigned front_slot=REEF_SLOTS, shadow_slot=REEF_SHADOW_SLOTS, used=0;
    for(unsigned i=0;i<REEF_SLOTS;i++) {
        visitor_t *v=&s.visitors[i];
        if(v->species!=REEF_NONE && s.live_ms-v->born_ms>=v->travel.total_ms) v->species=REEF_NONE;
        if(v->species==REEF_NONE) {
            if(front_slot==REEF_SLOTS) front_slot=i;
        } else {
            reef_mark(&eligible,v->species,false);
            large_in_front|=reef_has(s.large_species,v->species);
            used+=v->count;
        }
    }
    bool active=used!=0;
    for(unsigned i=0;i<REEF_SHADOW_SLOTS;i++) {
        silhouette_t *v=&s.silhouettes[i];
        if(v->species!=REEF_NONE && s.live_ms-v->born_ms>=v->travel.total_ms) v->species=REEF_NONE;
        if(v->species==REEF_NONE) {
            if(shadow_slot==REEF_SHADOW_SLOTS) shadow_slot=i;
        } else {
            reef_mark(&eligible,v->species,false);
            active=true;
        }
    }
    if(draining) {
        s.arrivals=(reef_encounter_plan_t){0};
        s.next_arrival=0;
        return !active;
    }

    bool planned=s.arrivals.foreground || s.arrivals.shadows;
    if(!planned) {
        if(active) return false;
        /* Start the quiet interval after the last group has left. */
        if(!s.next_arrival) s.next_arrival=s.live_ms+reef_quiet_ms(s.window.saved.habitat,esp_random());
    }
    if(s.live_ms<s.next_arrival) return false;
    if(!planned) s.arrivals=reef_plan_encounters(s.window.saved.habitat,esp_random());

    unsigned minute=game_time();
    if(s.arrivals.foreground) {
        if(large_in_front) {
            for(unsigned w=0;w<REEF_MASK_WORDS;w++) eligible.words[w]&=~s.large_species.words[w];
        }
        uint8_t id=reef_draw_species(&s.window.saved.visitors,pool,eligible,s.window.saved.discovered,
                                     s.large_species,minute,esp_random());
        /* Reserve one foreground sprite for each still-planned encounter. */
        if(id!=REEF_NONE && front_slot<REEF_SLOTS && used+s.arrivals.foreground<=FOREGROUND_COUNT)
            spawn(front_slot,id,FOREGROUND_COUNT-used-s.arrivals.foreground+1);
        s.arrivals.foreground--;
    } else {
        uint8_t id=reef_draw_silhouette(&s.shadows,pool,eligible,s.large_species,minute,esp_random());
        if(id!=REEF_NONE && shadow_slot<REEF_SHADOW_SLOTS) spawn_silhouette(shadow_slot,id,minute);
        s.arrivals.shadows--;
    }
    s.next_arrival=s.arrivals.foreground || s.arrivals.shadows?s.live_ms+2000+esp_random()%2001:0;
    return false;
}

static unsigned frame_cycle(const reef_species_asset_t *a) {
    unsigned cycle=0;
    for(unsigned i=0;i<6;i++) cycle+=a->duration[i];
    return cycle;
}

static unsigned current_frame(const reef_species_asset_t *a,unsigned step) {
    for(unsigned i=0;i<6;i++) {
        if(step<a->duration[i]) return i;
        step-=a->duration[i];
    }
    return 0;
}

static reef_position_t location(unsigned slot) {
    const visitor_t *v=&s.visitors[slot];
    unsigned progress=reef_travel_progress(v->travel,(unsigned)(s.live_ms-v->born_ms));
    return reef_swim_position(v->swim,progress,v->height);
}

static bool eligible(unsigned slot) {
    if(slot>=REEF_SLOTS || s.visitors[slot].species==REEF_NONE) return false;
    reef_position_t point=location(slot);
    return point.x>=9 && point.x<=VIEW_WIDTH-9;
}

static uint8_t hint_slot(void) {
    for(unsigned i=0;i<REEF_SLOTS;i++) {
        const visitor_t *v=&s.visitors[i];
        if(!eligible(i) || reef_species[v->species].frames[0].canvas_w>24) continue;
        if(!reef_has(s.window.saved.discovered,v->species)) return i;
    }
    return REEF_NONE;
}

static uint8_t central_target(void) {
    uint8_t slot=REEF_NONE;
    int distance=VIEW_WIDTH+VIEW_HEIGHT;
    for(unsigned i=0;i<REEF_SLOTS;i++) {
        if(!eligible(i)) continue;
        reef_position_t point=location(i);
        int d=abs_distance(point.x-REEF_CENTER_X)+abs_distance(point.y-REEF_CENTER_Y);
        if(d<distance) {
            slot=i;
            distance=d;
        }
    }
    return slot;
}

static uint8_t next_target(int64_t now_ms) {
    if(now_ms>=s.order_until || !s.order_count) {
        s.order_count=0;
        for(unsigned i=0;i<REEF_SLOTS;i++) {
            if(!eligible(i)) continue;
            int x=location(i).x;
            unsigned index=s.order_count++;
            while(index && location(s.order[index-1]).x>x) {
                s.order[index]=s.order[index-1];
                index--;
            }
            s.order[index]=i;
        }
    }
    s.order_until=now_ms+4200;
    if(!s.order_count) return REEF_NONE;
    unsigned start=0;
    while(start<s.order_count && s.order[start]!=s.focus) start++;
    unsigned next=start<s.order_count?start+1:0;
    for(unsigned i=0;i<s.order_count;i++) {
        uint8_t candidate=s.order[(next+i)%s.order_count];
        if(candidate!=s.focus && eligible(candidate)) return candidate;
    }
    uint8_t newcomer=REEF_NONE;
    int leftmost=VIEW_WIDTH;
    for(unsigned i=0;i<REEF_SLOTS;i++) {
        if(i==s.focus || !eligible(i)) continue;
        int x=location(i).x;
        if(x<leftmost) {
            leftmost=x;
            newcomer=i;
        }
    }
    if(newcomer!=REEF_NONE) {
        s.order_count=0;
        return newcomer;
    }
    return eligible(s.focus)?s.focus:REEF_NONE;
}

static void begin_move(bool near,bool via_wide,int64_t now_ms) {
    s.near=near;
    s.via_wide=via_wide;
    s.camera_from=s.camera;
    s.move_started=now_ms;
    s.move_ms=via_wide?800:480;
}

static void paint_caption(int64_t now_ms) {
    const char *shown=lv_label_get_text(s.caption);
    if(now_ms>=s.message_until || !*shown) {
        unsigned id=s.focus<REEF_SLOTS?s.visitors[s.focus].species:REEF_NONE;
        const char *name=id<REEF_SPECIES?reef_species[id].name:"";
        if(strcmp(shown,name)!=0) lv_label_set_text_static(s.caption,name);
        shown=name;
    }
    visible(s.caption,*shown!=0);
}

static void target(unsigned slot,int64_t now_ms) {
    if(s.focus!=slot) {
        s.focus=slot;
        s.visible_since=-1;
        unsigned species=s.visitors[slot].species;
        s.recorded_focus=reef_has(s.window.saved.discovered,species);
    }
    s.mark_until=now_ms+1600;
    s.message_until=0;
    paint_caption(now_ms);
}

static int follow_axis(int old,int goal,int slack,int max_step) {
    int error=goal-old;
    if(abs_distance(error)<=slack) return old;
    int step=(error+(error>0?-slack:slack))/3;
    if(!step) step=error>0?1:-1;
    return old+limit(step,-max_step,max_step);
}

static void update_camera(int64_t now_ms,unsigned elapsed_ms) {
    reef_camera_t goal=far_camera;
    if(s.near && s.focus!=REEF_NONE) {
        const reef_species_asset_t *a=&reef_species[s.visitors[s.focus].species];
        reef_position_t point=location(s.focus);
        goal=(reef_camera_t){point.x,point.y,reef_near_zoom(a->frames[0].canvas_w*a->scale,
                                                           a->frames[0].canvas_h*a->scale)};
    }
    if(s.move_ms) {
        unsigned elapsed=(unsigned)(now_ms-s.move_started);
        if(elapsed>=s.move_ms) {
            s.camera=goal;
            s.move_ms=0;
        } else if(s.via_wide) {
            /* Distant target swaps travel through a wider halfway view. */
            reef_camera_t wide={(s.camera_from.x+goal.x)/2,(s.camera_from.y+goal.y)/2,
                                REEF_FAR+24};
            unsigned half=s.move_ms/2;
            s.camera=elapsed<half?reef_camera_blend(s.camera_from,wide,elapsed*1024/half):
                reef_camera_blend(wide,goal,(elapsed-half)*1024/half);
        } else s.camera=reef_camera_blend(s.camera_from,goal,elapsed*1024/s.move_ms);
    } else if(s.near) {
        s.camera.x=follow_axis(s.camera.x,goal.x,18,4);
        s.camera.y=follow_axis(s.camera.y,goal.y,14,4);
    }
    s.camera=reef_camera_fit(s.camera);
    if(s.window.saved.habitat==REEF_DEEP_SEA) {
        for(unsigned i=0;i<REEF_SLOTS;i++)
            s.reveal[i]=reef_deep_reveal(s.reveal[i],s.near && i==s.focus,
                                         s.camera.zoom,goal.zoom,elapsed_ms);
    }
}

static void show_stamp(int64_t now_ms) {
    unsigned minute=game_time();
    if(minute==NO_CLOCK) lv_label_set_text_fmt(s.stamp,"%s  时间待校准",names[s.window.saved.habitat]);
    else lv_label_set_text_fmt(s.stamp,"%s  %02u:%02u %s",names[s.window.saved.habitat],
                               minute/60,minute%60,phase_names[phase(minute)]);
    s.stamp_until=now_ms+3000;
}

static void paint_scene(int64_t now_ms);

static void make_scrim(lv_obj_t *parent,int y,int h,lv_opa_t top_opa,lv_opa_t bot_opa) {
    lv_obj_t *scrim=box(parent,0,y,VIEW_WIDTH,h,0x060e16);
    lv_obj_set_style_bg_opa(scrim,LV_OPA_COVER,0);
    lv_obj_set_style_bg_grad_dir(scrim,LV_GRAD_DIR_VER,0);
    lv_obj_set_style_bg_grad_color(scrim,lv_color_hex(0x060e16),0);
    lv_obj_set_style_bg_main_opa(scrim,top_opa,0);
    lv_obj_set_style_bg_grad_opa(scrim,bot_opa,0);
}

static lv_obj_t *make_bubble_ring(lv_obj_t *parent,uint32_t ink) {
    lv_obj_t *ring=box(parent,0,0,3,3,0);
    lv_obj_set_style_bg_opa(ring,LV_OPA_TRANSP,0);
    lv_obj_set_style_border_width(ring,1,0);
    lv_obj_set_style_border_color(ring,lv_color_hex(ink),0);
    lv_obj_set_style_radius(ring,LV_RADIUS_CIRCLE,0);
    visible(ring,false);
    return ring;
}

static void make_view(int64_t now_ms,bool arrival) {
    lv_obj_t *p=s.screen;
    s.background=image(p);
    lv_image_set_src(s.background,&reef_backgrounds[s.window.saved.habitat]);
    lv_image_set_scale(s.background,512);
    bool surface=s.window.saved.habitat==REEF_OPEN_SEA;
    s.light_clip=box(p,0,surface?80:0,VIEW_WIDTH,surface?240:VIEW_HEIGHT,0);
    lv_obj_set_style_bg_opa(s.light_clip,LV_OPA_TRANSP,0);
    bool deep=s.window.saved.habitat==REEF_DEEP_SEA;
    const reef_light_asset_t *light=&reef_lights[deep];
    s.light=image(s.light_clip);
    lv_image_set_src(s.light,&light->image);
    lv_obj_set_pos(s.light,light->x,(int)light->y-(surface?80:0));
    lv_obj_set_style_image_recolor(s.light,lv_color_hex(deep?0x6fbad5:0xc4ecff),0);
    lv_obj_set_style_image_recolor_opa(s.light,LV_OPA_COVER,0);
    lv_obj_set_style_image_opa(s.light,0,0);
    s.light_x=light->x;
    s.light_opacity=-1;
    static const uint32_t shadow_colors[]={0x183d53,0x1a425c,0x26344f};
    for(unsigned i=0;i<SILHOUETTE_COUNT;i++) {
        s.shadow[i]=image(p);
        lv_obj_set_style_image_recolor(s.shadow[i],lv_color_hex(shadow_colors[s.window.saved.habitat]),0);
        lv_obj_set_style_image_recolor_opa(s.shadow[i],LV_OPA_COVER,0);
        unsigned group=i/SHADOW_MEMBERS;
        lv_obj_set_style_image_opa(s.shadow[i],deep?38+6*group:91+12*group,0);
    }
    for(unsigned i=0;i<BUBBLES_PER_BURST;i++)
        s.shadow_ring[i]=make_bubble_ring(p,deep?0x617694:0x56788c);
    for(unsigned i=0;i<FOREGROUND_COUNT;i++) {
        s.dimmed[i]=deep?image(p):NULL;
        if(deep) {
            lv_obj_set_style_image_recolor(s.dimmed[i],lv_color_hex(0x83b7d1),0);
            lv_obj_set_style_image_recolor_opa(s.dimmed[i],LV_OPA_COVER,0);
        }
        s.sprite[i]=image(p);
    }

    for(unsigned slot=0;slot<REEF_SLOTS;slot++)
        for(unsigned i=0;i<BUBBLES_PER_BURST;i++)
            s.bubble_ring[slot][i]=make_bubble_ring(p,deep?0x83b7d1:0xb4e1e8);

    /* Cinema C4 top & bottom vertical gradient scrims (no heavy HUD boxes) */
    make_scrim(p,0,48,LV_OPA_50,LV_OPA_TRANSP);
    make_scrim(p,244,76,LV_OPA_TRANSP,LV_OPA_80);

    /* Delicate 4-corner L-tick reticle */
    s.marker=box(p,0,0,28,28,0);
    lv_obj_set_style_bg_opa(s.marker,LV_OPA_TRANSP,0);
    for(unsigned i=0;i<8;i++) s.reticle[i]=box(s.marker,0,0,2,2,0x9bf5e4);
    visible(s.marker,false);

    s.stamp=text(p,13,10,214,0xeefcf9,"");
    s.scale=text(p,182,10,46,0x9bf5e4,"");
    lv_obj_set_style_text_font(s.scale,&lv_font_montserrat_14,0);
    lv_obj_set_style_text_align(s.scale,LV_TEXT_ALIGN_RIGHT,0);
    s.caption=text(p,13,266,214,0xffffff,"");
    visible(s.stamp,false);
    visible(s.caption,false);
    visible(s.scale,false);

    passport_keybar_t bar=passport_keybar_create(p,0,0xffffff,0xd4eeea);
    passport_keybar_slot(&bar,0,"↑↓","缩放",0);
    passport_keybar_slot(&bar,1,"○","换目标",0);
    passport_keybar_slot(&bar,2,"○长","图鉴",0);
    passport_keybar_slot(&bar,3,"↑长","菜单",0);
    if(arrival) show_stamp(now_ms);
    else s.stamp_until=0;
    s.last_light=-1000;
    paint_scene(now_ms);
}

static void grid_cell_style(unsigned slot,bool selected) {
    lv_obj_set_style_bg_color(s.cell[slot],lv_color_hex(selected?0x1a4252:0x112331),0);
    lv_obj_set_style_border_color(s.cell[slot],lv_color_hex(selected?0x88d9c8:0x1c3546),0);
}

static void refresh_catalogue(void) {
    unsigned selected=reef_catalogue_index(s.selected);
    unsigned base=reef_catalogue_start(s.grid_start,selected);
    if(base!=s.grid_start || s.grid_selected==REEF_NONE) {
        for(unsigned i=0;i<GRID_COUNT;i++) {
            unsigned index=base+i;
            visible(s.cell[i],index<REEF_CATALOGUE_COUNT);
            if(index>=REEF_CATALOGUE_COUNT) continue;
            unsigned id=reef_catalogue_id(index);
            const reef_species_asset_t *a=&reef_species[id];
            bool known=reef_has(s.window.saved.discovered,id);
            unsigned scale=640;
            if(scale>38u*256/a->thumb.w) scale=38u*256/a->thumb.w;
            if(scale>34u*256/a->thumb.h) scale=34u*256/a->thumb.h;
            lv_obj_t *picture=s.thumb[i];
            reef_frame_source(picture,&a->frames[0]);
            lv_image_set_scale(picture,scale);
            lv_obj_set_pos(picture,a->frames[0].x+passport_center_visible(GRID_W-2,a->thumb.x,a->thumb.w,scale),
                           a->frames[0].y+passport_center_visible(GRID_H-2,a->thumb.y,a->thumb.h,scale));
            lv_obj_set_style_image_recolor_opa(picture,known?LV_OPA_TRANSP:LV_OPA_COVER,0);
            grid_cell_style(i,false);
        }
        s.grid_start=base;
        s.grid_selected=REEF_NONE;
    }
    if(s.grid_selected!=REEF_NONE) grid_cell_style(s.grid_selected-base,false);
    grid_cell_style(selected-base,true);
    s.grid_selected=selected;
    bool known=reef_has(s.window.saved.discovered,s.selected);
    lv_label_set_text(s.grid_name,known?reef_species[s.selected].name:"尚未相遇");
}

static void make_catalogue(void) {
    lv_obj_t *p=s.screen;
    lv_obj_t *title=text(p,14,11,130,0x88d9c8,"REEF DEX");
    lv_obj_set_style_text_font(title,&lv_font_montserrat_14,0);
    lv_obj_set_style_text_align(title,LV_TEXT_ALIGN_LEFT,0);
    lv_obj_t *count=text(p,154,11,72,0x9edbd7,"");
    lv_obj_set_style_text_font(count,&lv_font_montserrat_14,0);
    lv_obj_set_style_text_align(count,LV_TEXT_ALIGN_RIGHT,0);
    lv_label_set_text_fmt(count,"%u / %u",reef_seen_count(s.window.saved.discovered),REEF_CATALOGUE_COUNT);

    for(unsigned i=0;i<GRID_COUNT;i++) {
        lv_obj_t *cell=box(p,15+(i%REEF_GRID_COLUMNS)*(GRID_W+6),
                           36+(i/REEF_GRID_COLUMNS)*(GRID_H+5),GRID_W,GRID_H,0x112331);
        lv_obj_set_style_radius(cell,7,0);
        lv_obj_set_style_border_width(cell,1,0);
        s.cell[i]=cell;
        lv_obj_t *picture=image(cell);
        lv_obj_set_style_image_recolor(picture,lv_color_hex(0x6c909e),0);
        s.thumb[i]=picture;
    }

    lv_obj_t *name_bar=box(p,14,232,212,38,0x122533);
    lv_obj_set_style_radius(name_bar,7,0);
    s.grid_name=text(name_bar,6,3,200,0xeefaf7,"");
    lv_obj_center(s.grid_name);

    s.grid_selected=REEF_NONE;
    refresh_catalogue();
    passport_keybar_t bar=passport_keybar_create(p,0x1b3140,0xf4fbf9,0x86b1bc);
    passport_keybar_slot(&bar,0,"↑↓","移动",0);
    passport_keybar_slot(&bar,1,"↓长","翻两行",0);
    passport_keybar_slot(&bar,2,"○","查看",0);
    passport_keybar_slot(&bar,3,"↑长","菜单",0);
}

static void scroll_catalogue(int64_t now_ms) {
    unsigned offset=reef_catalogue_index(s.selected)-s.grid_start;
    s.grid_start=reef_catalogue_next_start(s.grid_start);
    unsigned index=s.grid_start+offset;
    if(index>=REEF_CATALOGUE_COUNT) index=REEF_CATALOGUE_COUNT-1;
    s.selected=reef_catalogue_id(index);
    s.grid_selected=REEF_NONE;
    s.fast_turn_at=now_ms+CATALOGUE_REPEAT_MS;
    refresh_catalogue();
}

static void paint_detail_frame(const reef_frame_t *frame) {
    if(lv_image_get_src(s.detail)==&frame->image) return;
    reef_frame_source(s.detail,frame);
    unsigned scale=768;
    if(frame->canvas_w*scale/256>186) scale=186*256/frame->canvas_w;
    if(frame->canvas_h*scale/256>88) scale=88*256/frame->canvas_h;
    lv_image_set_scale(s.detail,scale);
    lv_obj_set_pos(s.detail,120+frame->x-frame->canvas_w*scale/512,83+frame->y-frame->canvas_h*scale/512);
}

static void refresh_detail(int64_t now_ms) {
    const reef_species_asset_t *a=&reef_species[s.selected];
    char habitats[64]="";
    bool has_background=false;
    for(unsigned h=0;h<REEF_HABITATS;h++) {
        if(!reef_has(reef_habitat_species(h),s.selected)) continue;
        size_t used=strlen(habitats);
        snprintf(habitats+used,sizeof(habitats)-used,"%s%s",used?" / ":"",names[h]);
        if(!has_background) lv_image_set_src(s.detail_bg,&reef_backgrounds[h]);
        has_background=true;
    }
    bool known=reef_has(s.window.saved.discovered,s.selected);
    lv_label_set_text_fmt(s.detail_meta,"%s  #%02u",habitats,reef_catalogue_index(s.selected)+1);
    lv_label_set_text(s.detail_name,known?a->name:"尚未相遇");
    visible(s.detail_size,known);
    lv_label_set_text_static(s.detail_size,known?a->size_display:"");
    lv_obj_set_y(s.detail_intro,known?177:163);
    lv_label_set_text(s.detail_intro,known?a->introduction:"???");
    lv_obj_set_style_image_recolor_opa(s.detail,known?LV_OPA_TRANSP:LV_OPA_COVER,0);
    paint_detail_frame(&a->frames[0]);
    passport_keybar_slot(&s.detail_actions,0,"↑↓","换条目",0);
    passport_keybar_slot(&s.detail_actions,1,known?"○":"",known?"重播":"",0);
    passport_keybar_slot(&s.detail_actions,2,"○长","图鉴",0);
    passport_keybar_slot(&s.detail_actions,3,"↑长","菜单",0);
    s.focused_at=now_ms;
}

static void make_detail(int64_t now_ms) {
    lv_obj_t *p=s.screen;
    /* Variant D2: Real habitat pixel backdrop + smooth vertical cinema dark scrim */
    s.detail_bg=image(p);
    lv_image_set_scale(s.detail_bg,512);
    lv_obj_set_style_image_recolor(s.detail_bg,lv_color_hex(0x060f18),0);
    lv_obj_set_style_image_recolor_opa(s.detail_bg,LV_OPA_40,0);

    make_scrim(p,0,46,LV_OPA_60,LV_OPA_TRANSP);
    make_scrim(p,114,60,LV_OPA_TRANSP,LV_OPA_90);
    lv_obj_t *solid=box(p,0,174,VIEW_WIDTH,146,0x060e16);
    lv_obj_set_style_bg_opa(solid,LV_OPA_90,0);

    s.detail_meta=text(p,14,10,212,0xcceee9,"");

    s.detail=image(p);
    lv_obj_set_style_image_recolor(s.detail,lv_color_hex(0x6c909e),0);
    s.detail_name=text(p,15,128,210,0xffffff,"");
    s.detail_size=text(p,15,151,210,0x88d9c8,"");
    s.detail_intro=text(p,15,177,210,0xd8edf1,"");
    lv_obj_set_style_text_line_space(s.detail_intro,-11,0);

    s.detail_actions=passport_keybar_create(p,0,0xffffff,0xd4eeea);
    refresh_detail(now_ms);
}

static void paint_menu_selection(void) {
    for(unsigned i=0;i<MENU_COUNT;i++) {
        bool active=i==s.menu_selected;
        lv_obj_set_style_bg_color(s.menu_card[i],lv_color_hex(active?0x88d9c8:0x122533),0);
        lv_obj_set_style_text_color(s.menu_label[i],lv_color_hex(active?0x0d161f:0xd8edf1),0);
    }
}

static void make_menu(void) {
    static const char *const actions[]={"继续观察","打开图鉴","退出应用"};
    lv_obj_t *p=s.screen;
    text(p,15,34,210,0x88d9c8,"海洋菜单");
    s.menu_battery=passport_battery_label(p,174,11,0x8ab0bc,battery);
    for(unsigned i=0;i<MENU_COUNT;i++) {
        lv_obj_t *card=box(p,18,82+i*54,204,44,0x122533);
        lv_obj_set_style_radius(card,8,0);
        s.menu_card[i]=card;
        s.menu_label[i]=text(card,0,0,204,0xd8edf1,actions[i]);
        lv_obj_center(s.menu_label[i]);
    }
    paint_menu_selection();
    passport_keybar_t bar=passport_keybar_create(p,0x1b3140,0xf4fbf9,0x86b1bc);
    passport_keybar_slot(&bar,0,"↑↓","选择",0);
    passport_keybar_slot(&bar,1,"○","确认",0);
    passport_keybar_slot(&bar,2,"↑长","返回",0);
}

static void redraw_locked(reef_page_t page,int64_t now_ms,bool arrival) {
    lv_obj_t *old=lv_screen_active();
    s.screen=box(NULL,0,0,VIEW_WIDTH,VIEW_HEIGHT,0x0d161f);
    if(s.page==REEF_VIEW && page!=REEF_VIEW) s.visible_since=-1;
    if(page==REEF_MENU) s.menu_selected=MENU_OBSERVE;
    s.page=page;
    s.fast_turn_at=0;
    s.manual_switch_until=0;
    if(page==REEF_VIEW) make_view(now_ms,arrival);
    else if(page==REEF_CATALOGUE) make_catalogue();
    else if(page==REEF_DETAIL) make_detail(now_ms);
    else make_menu();
    lv_screen_load(s.screen);
    if(old) lv_obj_delete(old);
}

static bool redraw(reef_page_t page,int64_t now_ms,bool arrival) {
    if(!bsp_lvgl_lock(1000)) return false;
    redraw_locked(page,now_ms,arrival);
    bsp_lvgl_unlock();
    return true;
}

bool reef_app_open(int64_t now_ms) {
    load();
    reef_arrival_t arrival=reef_window_open(&s.window,now_ms,epoch());
    if(!s.last_ms || arrival!=REEF_RESUME) reset_visitors();
    (void)save();
    s.active=redraw(REEF_VIEW,now_ms,true);
    s.sleeping=false;
    s.last_ms=now_ms;
    return s.active;
}

void reef_app_leave(int64_t now_ms) {
    s.active=false;
    if(!s.sleeping) {
        reef_window_close(&s.window,now_ms,epoch());
        (void)save();
    }
}

void reef_app_sleep(int64_t now_ms) {
    if(!s.active || s.sleeping) return;
    reef_window_close(&s.window,now_ms,epoch());
    (void)save();
    s.sleeping=true;
    s.fast_turn_at=0;
    s.manual_switch_until=0;
}

void reef_app_wake(int64_t now_ms) {
    if(!s.active || !s.sleeping) return;
    reef_arrival_t arrival=reef_window_open(&s.window,now_ms,epoch());
    s.last_ms=now_ms;
    s.sleeping=false;
    if(arrival!=REEF_RESUME) reset_visitors();
    (void)save();
    (void)redraw(REEF_VIEW,now_ms,true);
}

static void update_light(int64_t now_ms) {
    if(now_ms-s.last_light<220) return;
    bool first=s.last_light<0;
    s.last_light=now_ms;
    static const uint8_t sun[]={41,56,67,70,67,56,41,26,15,11,15,26};
    static const uint8_t deep[]={11,14,15,16,15,14,11,9,8,7,8,9};
    static const uint8_t drift[]={6,9,11,12,11,9,6,3,1,0,1,3};
    unsigned habitat=s.window.saved.habitat;
    unsigned period=habitat==REEF_DEEP_SEA?2000:1000;
    unsigned phase_ms=(unsigned)(now_ms%(period*12));
    unsigned phase=phase_ms/period,next=(phase+1)%12,fraction=phase_ms%period;
    reef_tone_t t=tone(game_time(),habitat);
    if(first || t.r!=s.drawn_tone.r || t.g!=s.drawn_tone.g || t.b!=s.drawn_tone.b ||
       t.opacity!=s.drawn_tone.opacity) {
        lv_obj_set_style_image_recolor(s.background,lv_color_make(t.r,t.g,t.b),0);
        lv_obj_set_style_image_recolor_opa(s.background,t.opacity,0);
    }
    s.drawn_tone=t;
    uint8_t strength=habitat==REEF_DEEP_SEA?mix(deep[phase],deep[next],fraction,period):
        (mix(sun[phase],sun[next],fraction,period)*t.sun+127)/255;
    if(strength!=s.light_opacity) {
        lv_obj_set_style_image_opa(s.light,strength,0);
        s.light_opacity=strength;
    }
    int x=(int)reef_lights[0].x+(int)mix(drift[phase],drift[next],fraction,period)-6;
    if(habitat!=REEF_DEEP_SEA && x!=s.light_x) {
        lv_obj_set_x(s.light,x);
        s.light_x=x;
    }
}

static bool paint_sprite(lv_obj_t *o,const reef_frame_t *frame,
                         reef_position_t position,unsigned scale) {
    int w=frame->canvas_w*scale/256, h=frame->canvas_h*scale/256;
    int x=position.x-w/2, y=position.y-h/2;
    if(x+w<=0 || x>=VIEW_WIDTH || y+h<=0 || y>=VIEW_HEIGHT) {
        visible(o,false);
        return false;
    }
    reef_frame_source(o,frame);
    x+=frame->x;
    y+=frame->y;
    if(lv_image_get_scale(o)!=(int32_t)scale) lv_image_set_scale(o,scale);
    if(lv_obj_get_x(o)!=x || lv_obj_get_y(o)!=y) lv_obj_set_pos(o,x,y);
    visible(o,true);
    return true;
}

static bool paint_deep_sprite(unsigned index,const reef_frame_t *frame,
                              const reef_frame_t *dimmed,reef_position_t point,
                              unsigned scale,uint8_t reveal) {
    lv_obj_t *near=s.sprite[index], *far=s.dimmed[index];
    bool shown=false;
    if(reveal==255) visible(far,false);
    else {
        /* Let the near sprite cover its dimmed copy. Ease off the softened
           fringe only at the end, when the original already owns the body. */
        uint8_t opacity=reveal<=192?255:(255-reveal)*255/63;
        if(lv_obj_get_style_image_opa(far,0)!=opacity) lv_obj_set_style_image_opa(far,opacity,0);
        shown=paint_sprite(far,dimmed,point,scale);
    }
    if(!reveal) {
        visible(near,false);
        return shown;
    }
    if(lv_obj_get_style_image_opa(near,0)!=reveal) lv_obj_set_style_image_opa(near,reveal,0);
    return paint_sprite(near,frame,point,scale) || shown;
}

static bool faces_opposite(unsigned species,bool leftward) {
    bool native_left=species!=19 && species!=28 && species!=82 && species!=REEF_CARTOON_DUO;
    return reef_species[species].mirrored && leftward!=native_left;
}

static void paint_silhouettes(void) {
    for(unsigned i=0;i<REEF_SHADOW_SLOTS;i++) {
        const silhouette_t *v=&s.silhouettes[i];
        lv_obj_t **shadows=&s.shadow[i*SHADOW_MEMBERS];
        unsigned count=v->species==REEF_NONE?0:v->count;
        if(count) {
            unsigned age=(unsigned)(s.live_ms-v->born_ms);
            reef_position_t center=reef_swim_position(v->swim,reef_travel_progress(v->travel,age),v->height);
            const reef_frame_t *mask=reef_species[v->species].silhouette;
            mask+=faces_opposite(v->species,center.leftward);
            unsigned scale=v->size*(REEF_FAR+(s.camera.zoom-REEF_FAR)/4)/256;
            reef_layer_t layer=water_layer(v->species);
            int anchor=layer==REEF_BOTTOM_BAND?100:surface_anchor(v->species);
            for(unsigned member=0;member<count;member++) {
                reef_member_t geometry=reef_group_member(v->species,layer,member,v->seed,age);
                reef_position_t point=center;
                point.x+=(center.leftward?geometry.dx:-geometry.dx)/2;
                point.y+=geometry.dy/2;
                point.y+=anchor_shift(anchor,mask->canvas_h*v->size/256,geometry.size);
                point=reef_project(s.camera,point,63);
                paint_sprite(shadows[member],mask,point,scale*geometry.size/256);
            }
        }
        for(unsigned member=count;member<SHADOW_MEMBERS;member++) visible(shadows[member],false);
    }
}

static void paint_bubble_burst(lv_obj_t **rings,const bubble_burst_t *burst,bool shadow) {
    int duration=shadow?SHADOW_BUBBLE_LIFE_MS:BUBBLE_LIFE_MS;
    int stagger=shadow?SHADOW_BUBBLE_STAGGER_MS:BUBBLE_STAGGER_MS;
    bool deep=s.window.saved.habitat==REEF_DEEP_SEA;
    int opacity=shadow?(deep?48:75):(deep?100:175);
    int max_rise=shadow?370:45;
    for(unsigned i=0;i<BUBBLES_PER_BURST;i++) {
        lv_obj_t *ring=rings[i];
        int64_t age=s.live_ms-burst->born_ms-(int64_t)i*stagger;
        if(!burst->size || age<0 || age>=duration) {
            visible(ring,false);
            continue;
        }
        int offset=(int)i-1;
        reef_position_t point={burst->x+offset*(3+(int)(age/(shadow?1900:420))),burst->y-(int)age*max_rise/duration,false};
        point=reef_project(s.camera,point,shadow?46:256);
        int zoom=shadow?REEF_FAR:s.camera.zoom;
        int diameter=limit((burst->size+offset)*zoom/256,3,14);
        if(point.x+diameter<0 || point.x-diameter>=VIEW_WIDTH ||
           point.y+diameter<0 || point.y-diameter>=VIEW_HEIGHT) {
            visible(ring,false);
            continue;
        }
        int fade=duration-(int)age;
        int alpha=!shadow && fade<470?opacity*fade/470:opacity;
        if(lv_obj_get_style_border_opa(ring,0)!=alpha) lv_obj_set_style_border_opa(ring,alpha,0);
        lv_obj_set_size(ring,diameter,diameter);
        lv_obj_set_pos(ring,point.x-diameter/2,point.y-diameter/2);
        visible(ring,true);
    }
}

static void paint_shadow_bubbles(void) {
    if(s.live_ms>=s.next_shadow_bubbles) {
        uint32_t random=esp_random();
        s.shadow_bubbles=(bubble_burst_t){s.live_ms,24+(int)(random%192),VIEW_HEIGHT+20,5};
        s.next_shadow_bubbles=s.live_ms+22000+(random>>8)%19001;
    }
    paint_bubble_burst(s.shadow_ring,&s.shadow_bubbles,true);
}

static unsigned paint_encounter(unsigned slot,unsigned sprite,int64_t now_ms) {
    visitor_t *v=&s.visitors[slot];
    const reef_species_asset_t *a=&reef_species[v->species];
    unsigned cycle=frame_cycle(a);
    unsigned age=(unsigned)(s.live_ms-v->born_ms);
    unsigned progress=reef_travel_progress(v->travel,age);
    reef_position_t center=reef_swim_position(v->swim,progress,v->height);
    reef_layer_t layer=water_layer(v->species);
    int anchor=layer==REEF_BOTTOM_BAND?100:surface_anchor(v->species);
    if(s.live_ms>=v->next_bubble && reef_species_bubbles(v->species)) {
        int width=a->frames[0].canvas_w*a->scale;
        int mouth_x=center.x+(center.leftward?-width:width)*2/5;
        int mouth_y=center.y-a->frames[0].canvas_h*a->scale/10;
        reef_position_t mouth=reef_project(s.camera,(reef_position_t){mouth_x,mouth_y,false},256);
        if(mouth.x>=5 && mouth.x<VIEW_WIDTH-5 && mouth.y>REEF_WATER_TOP && mouth.y<REEF_WATER_BOTTOM) {
            s.bubbles[slot]=(bubble_burst_t){s.live_ms,mouth_x,mouth_y,reef_bubble_diameter(width)};
            v->next_bubble=s.live_ms+4200+esp_random()%8501;
        } else v->next_bubble=s.live_ms+350;
    }
    for(unsigned i=0;i<v->count;i++) {
        reef_member_t m=reef_group_member(v->species,layer,i,v->seed,age);
        reef_position_t world=center;
        bool mirrored=faces_opposite(v->species,world.leftward);
        const reef_frame_t *frames=mirrored?a->mirrored:a->frames;
        world.x+=v->swim.leftward?m.dx:-m.dx;
        world.y+=m.dy;
        world.y+=anchor_shift(anchor,a->frames[0].canvas_h*a->scale,m.size);
        /* Independent frame rates and phase offsets break up identical tail beats. */
        unsigned step=(age*m.frame_rate/100+cycle*i/v->count+(i?31*i:0))%cycle;
        unsigned frame=current_frame(a,step);
        reef_position_t point=reef_project(s.camera,world,256);
        unsigned scale=(unsigned)s.camera.zoom*a->scale*m.size/256;
        const reef_frame_t *dimmed=mirrored?a->dimmed_mirrored:a->dimmed;
        bool clear;
        if(s.dimmed[sprite+i] && dimmed) {
            clear=paint_deep_sprite(sprite+i,&frames[frame],&dimmed[frame],point,scale,s.reveal[slot]);
        } else {
            if(s.dimmed[sprite+i]) visible(s.dimmed[sprite+i],false);
            if(lv_obj_get_style_image_opa(s.sprite[sprite+i],0)!=LV_OPA_COVER)
                lv_obj_set_style_image_opa(s.sprite[sprite+i],LV_OPA_COVER,0);
            clear=paint_sprite(s.sprite[sprite+i],&frames[frame],point,scale);
        }
        if(i==0 && slot==s.focus && !s.recorded_focus) {
            clear=clear && point.x>=24 && point.x<216 && point.y>=REEF_WATER_TOP &&
                point.y<REEF_WATER_BOTTOM && !s.move_ms;
            if(!clear) s.visible_since=-1;
            else if(s.visible_since<0) s.visible_since=now_ms;
        }
    }
    return sprite+v->count;
}

static void paint_marker(int64_t now_ms) {
    uint8_t slot=s.focus;
    bool selected=slot!=REEF_NONE && !s.near && now_ms<s.mark_until;
    if(!selected) slot=s.focus==REEF_NONE&&!s.near?hint_slot():REEF_NONE;
    bool shown=false;
    if(slot!=REEF_NONE) {
        const visitor_t *v=&s.visitors[slot];
        reef_position_t point=reef_project(s.camera,location(slot),256);
        unsigned age=(unsigned)(s.live_ms-v->born_ms);
        unsigned width=reef_species[v->species].frames[0].canvas_w*reef_species[v->species].scale;
        bool early=age<v->travel.entry_ms+3200;
        shown=(selected||early) && point.x>=10 && point.x<=VIEW_WIDTH-10 &&
              point.y>=REEF_WATER_TOP && point.y<REEF_WATER_BOTTOM;
        if(shown) {
            int radius=selected?limit(width/2+6,12,24):12;
            int size=2*radius;
            int tick=7;
            lv_obj_set_size(s.marker,size,size);
            lv_obj_set_pos(s.marker,point.x-radius,point.y-radius);
            lv_obj_set_style_opa(s.marker,selected?LV_OPA_90:LV_OPA_40,0);
            /* 4-corner L-tick reticle (2 bars per corner) */
            lv_obj_set_pos(s.reticle[0],0,0);          lv_obj_set_size(s.reticle[0],tick,2);
            lv_obj_set_pos(s.reticle[1],0,0);          lv_obj_set_size(s.reticle[1],2,tick);
            lv_obj_set_pos(s.reticle[2],size-tick,0);  lv_obj_set_size(s.reticle[2],tick,2);
            lv_obj_set_pos(s.reticle[3],size-2,0);     lv_obj_set_size(s.reticle[3],2,tick);
            lv_obj_set_pos(s.reticle[4],0,size-2);     lv_obj_set_size(s.reticle[4],tick,2);
            lv_obj_set_pos(s.reticle[5],0,size-tick);  lv_obj_set_size(s.reticle[5],2,tick);
            lv_obj_set_pos(s.reticle[6],size-tick,size-2); lv_obj_set_size(s.reticle[6],tick,2);
            lv_obj_set_pos(s.reticle[7],size-2,size-tick); lv_obj_set_size(s.reticle[7],2,tick);
        }
    }
    visible(s.marker,shown);
}

static void paint_scene(int64_t now_ms) {
    update_light(now_ms);
    paint_silhouettes();
    paint_shadow_bubbles();
    unsigned sprite=0;
    for(unsigned i=0;i<REEF_SLOTS;i++) {
        if(s.visitors[i].species!=REEF_NONE) sprite=paint_encounter(i,sprite,now_ms);
    }
    for(;sprite<FOREGROUND_COUNT;sprite++) {
        visible(s.sprite[sprite],false);
        if(s.dimmed[sprite]) visible(s.dimmed[sprite],false);
    }
    for(unsigned slot=0;slot<REEF_SLOTS;slot++)
        paint_bubble_burst(s.bubble_ring[slot],&s.bubbles[slot],false);
    paint_marker(now_ms);
    paint_caption(now_ms);
    visible(s.stamp,now_ms<s.stamp_until);
    visible(s.scale,now_ms<s.scale_until && now_ms>=s.stamp_until && *lv_label_get_text(s.scale));
}

static bool redraw_observation_scene(int64_t now_ms,uint32_t now,bool manual) {
    if(!bsp_lvgl_lock(manual?1000:50)) return false;
    if(manual) (void)reef_window_next_habitat(&s.window,now);
    (void)reef_window_select_habitat(&s.window,now);
    reset_visitors();
    redraw_locked(REEF_VIEW,now_ms,true);
    bsp_lvgl_unlock();
    (void)save();
    return true;
}

void reef_app_battery(int soc) {
    if(soc==battery) return;
    if(s.page==REEF_MENU) {
        if(!bsp_lvgl_lock(50)) return;
        passport_battery_text(s.menu_battery,soc);
        bsp_lvgl_unlock();
    }
    battery=soc;
}

void reef_app_tick(int64_t now_ms) {
    if(!s.active || s.sleeping || now_ms-s.last_ms<(s.move_ms?45:70)) return;
    int64_t elapsed=now_ms-s.last_ms;
    s.last_ms=now_ms;
    if(s.page==REEF_VIEW) s.live_ms+=elapsed;
    if(s.page==REEF_VIEW) {
        if(s.focus!=REEF_NONE) {
            const visitor_t *v=&s.visitors[s.focus];
            bool gone=v->species==REEF_NONE || s.live_ms-v->born_ms>=v->travel.total_ms;
            if(!gone) {
                const reef_species_asset_t *a=&reef_species[v->species];
                int x=location(s.focus).x;
                int half_width=a->frames[0].canvas_w*a->scale/2;
                gone=x<-half_width || x>VIEW_WIDTH+half_width;
            }
            if(gone) {
                s.focus=REEF_NONE;
                s.visible_since=-1;
                s.message_until=0;
                if(s.near) begin_move(false,false,now_ms);
                if(s.order_count) s.order_until=0;
            }
        }
        uint32_t now=epoch();
        bool draining=reef_window_target_habitat(&s.window,now)!=s.window.saved.habitat;
        if(now && !draining && !s.window.saved.first_game_day) {
            (void)reef_window_select_habitat(&s.window,now);
            (void)save();
        }
        if(update_encounters(draining) && redraw_observation_scene(now_ms,now,false)) return;
        update_camera(now_ms,(unsigned)(elapsed>1000?1000:elapsed));
    }
    bool discovery=s.page==REEF_VIEW && s.focus!=REEF_NONE && !s.recorded_focus && !s.move_ms &&
                   s.visible_since>=0 && now_ms-s.visible_since>=REEF_DISCOVERY_MS;
    bool stored=false;
    if(discovery) {
        unsigned species=s.visitors[s.focus].species;
        reef_mark(&s.window.saved.discovered,species,true);
        stored=save();
        if(!stored) reef_mark(&s.window.saved.discovered,species,false);
        s.recorded_focus=true;
    }
    if(!bsp_lvgl_lock(50)) return;
    if(s.page==REEF_DETAIL) {
        const reef_species_asset_t *a=&reef_species[s.selected];
        int64_t elapsed_detail=now_ms-s.focused_at;
        bool known=reef_has(s.window.saved.discovered,s.selected);
        unsigned index=0;
        if(known && elapsed_detail<=4400) index=current_frame(a,(unsigned)elapsed_detail%frame_cycle(a));
        paint_detail_frame(&a->frames[index]);
    } else if(s.page==REEF_CATALOGUE && s.fast_turn_at && now_ms>=s.fast_turn_at) {
        scroll_catalogue(now_ms);
    } else if(s.page==REEF_VIEW) {
        if(discovery) {
            s.message_until=now_ms+1500;
            if(stored) lv_label_set_text_fmt(s.caption,"%s  记下了",reef_species[s.visitors[s.focus].species].name);
            else lv_label_set_text(s.caption,"这次未能保存");
        }
        paint_scene(now_ms);
    }
    bsp_lvgl_unlock();
}

static bool menu_key(bsp_btn_t button,bsp_btn_ev_t event,int64_t now_ms) {
    if(event==BSP_BTN_LONG && button==BSP_BTN_UP) {
        (void)redraw(s.menu_from,now_ms,false);
        return false;
    }
    if(event!=BSP_BTN_CLICK) return false;
    if(button==BSP_BTN_OK) {
        if(s.menu_selected==MENU_EXIT) return true;
        (void)redraw(s.menu_selected==MENU_CATALOGUE?REEF_CATALOGUE:REEF_VIEW,now_ms,false);
    } else if(bsp_lvgl_lock(50)) {
        s.menu_selected=(s.menu_selected+(button==BSP_BTN_UP?MENU_COUNT-1:1))%MENU_COUNT;
        paint_menu_selection();
        bsp_lvgl_unlock();
    }
    return false;
}

bool reef_app_key(bsp_btn_t button,bsp_btn_ev_t event,int64_t now_ms) {
    if(s.page==REEF_MENU) return menu_key(button,event,now_ms);
    if(button==BSP_BTN_DOWN && event==BSP_BTN_RELEASE) {
        s.fast_turn_at=0;
        if(s.manual_switch_until==MANUAL_SWITCH_HELD) s.manual_switch_until=now_ms+MANUAL_SWITCH_MS;
    }
    if(s.page==REEF_VIEW && (event==BSP_BTN_CLICK || event==BSP_BTN_LONG)) {
        bool switch_scene=button==BSP_BTN_OK && event==BSP_BTN_CLICK && now_ms<s.manual_switch_until;
        s.manual_switch_until=0;
        if(switch_scene) {
            (void)redraw_observation_scene(now_ms,epoch(),true);
            return false;
        }
    }
    if(event==BSP_BTN_LONG) {
        if(s.page==REEF_VIEW && button==BSP_BTN_DOWN) {
            s.manual_switch_until=MANUAL_SWITCH_HELD;
            return false;
        }
        if(s.page==REEF_CATALOGUE && button==BSP_BTN_DOWN) {
            if(bsp_lvgl_lock(50)) {
                scroll_catalogue(now_ms);
                bsp_lvgl_unlock();
            }
            return false;
        }
        if(button==BSP_BTN_UP) {
            s.menu_from=s.page;
            (void)redraw(REEF_MENU,now_ms,false);
            return false;
        }
        if(button==BSP_BTN_OK) {
            reef_page_t next=s.page==REEF_VIEW?REEF_CATALOGUE:s.page==REEF_CATALOGUE?REEF_VIEW:REEF_CATALOGUE;
            (void)redraw(next,now_ms,false);
        }
        return false;
    }
    if(event!=BSP_BTN_CLICK) return false;
    int direction=button==BSP_BTN_UP?-1:1;
    if(s.page==REEF_CATALOGUE) {
        if(button!=BSP_BTN_OK) {
            if(bsp_lvgl_lock(1000)) {
                s.selected=reef_catalogue_adjacent(s.selected,direction);
                refresh_catalogue();
                bsp_lvgl_unlock();
            }
        } else {
            (void)redraw(REEF_DETAIL,now_ms,false);
        }
        return false;
    }
    if(s.page==REEF_DETAIL) {
        if(button==BSP_BTN_OK) s.focused_at=now_ms;
        else if(bsp_lvgl_lock(1000)) {
            s.selected=reef_catalogue_adjacent(s.selected,direction);
            refresh_detail(now_ms);
            bsp_lvgl_unlock();
        }
        return false;
    }
    if(!bsp_lvgl_lock(1000)) return false;
    if(button==BSP_BTN_UP && !s.near) {
        uint8_t slot=s.focus!=REEF_NONE?s.focus:central_target();
        if(slot!=REEF_NONE) {
            target(slot,now_ms);
            begin_move(true,false,now_ms);
            lv_label_set_text(s.scale,"2.0x");
            s.scale_until=now_ms+1700;
        }
    } else if(button==BSP_BTN_DOWN && s.near) {
        begin_move(false,false,now_ms);
        s.mark_until=now_ms+1400;
        lv_label_set_text(s.scale,"1.0x");
        s.scale_until=now_ms+1700;
    } else if(button==BSP_BTN_OK) {
        uint8_t slot=next_target(now_ms);
        if(slot==REEF_NONE) {
            lv_label_set_text(s.caption,"慢慢看。");
            s.message_until=now_ms+1000;
        } else {
            if(s.near && s.focus!=slot) {
                reef_position_t point=location(slot);
                bool distant=abs_distance(point.x-s.camera.x)>82 || abs_distance(point.y-s.camera.y)>60;
                begin_move(true,distant,now_ms);
            }
            target(slot,now_ms);
        }
    }
    bsp_lvgl_unlock();
    return false;
}
