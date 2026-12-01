#include "reef_core.h"

#define LEGACY_SPECIES_MASK UINT32_C(0x3fffffff)
#define ALL_HABITATS ((1u << REEF_HABITATS) - 1u)
static const reef_mask_t all_species={{UINT32_C(0xf7ffffff), UINT32_C(0xffffffff), UINT32_C(0xffffffff), UINT32_C(0x0000003f)}};

/* Atlas IDs, including the retired slot, match the v3.0 catalogue. */
static const reef_mask_t pools[REEF_HABITATS] = {
    [REEF_NEARSHORE]={{UINT32_C(0xf131a007), UINT32_C(0x001fffff), UINT32_C(0x00000000), UINT32_C(0x00000001)}},
    [REEF_OPEN_SEA]={{UINT32_C(0x00c074f8), UINT32_C(0xffe00000), UINT32_C(0x000001ff), UINT32_C(0x00000016)}},
    [REEF_DEEP_SEA]={{UINT32_C(0x060e0b00), UINT32_C(0x00000000), UINT32_C(0xfffffe00), UINT32_C(0x00000028)}},
};

static reef_mask_t intersect(reef_mask_t lhs, reef_mask_t rhs) {
    for(unsigned w=0;w<REEF_MASK_WORDS;w++) lhs.words[w]&=rhs.words[w];
    return lhs;
}

reef_mask_t reef_habitat_species(unsigned habitat) {
    return habitat<REEF_HABITATS?pools[habitat]:(reef_mask_t){0};
}

void reef_saved_migrate(reef_saved_t *out,const reef_saved_v1_t *old) {
    *out=(reef_saved_t){.discovered={{old->discovered&LEGACY_SPECIES_MASK}},.habitat=REEF_NONE,.visitors={.last=REEF_NONE}};
    if(old->habitat>=2*REEF_HABITATS) return;
    out->habitat=old->habitat/2;
    out->entered_at=old->entered_at;
    out->left_at=old->left_at;
    for(unsigned habitat=0;habitat<REEF_HABITATS;habitat++) {
        unsigned old_pair=3u<<(2*habitat);
        if((old->bag&old_pair)==old_pair) out->bag|=1u<<habitat;
    }
}

void reef_saved_migrate_v2(reef_saved_t *out,const reef_saved_v2_t *old) {
    *out=(reef_saved_t){.discovered={{old->discovered&LEGACY_SPECIES_MASK}},.entered_at=old->entered_at,.left_at=old->left_at,
        .visitors={.remaining={{old->visitors.remaining&LEGACY_SPECIES_MASK}},.last=old->visitors.last},
        .habitat=old->habitat,.bag=old->bag};
}

void reef_window_init(reef_window_t *window,const reef_saved_t *saved) {
    *window=(reef_window_t){0};
    window->saved.habitat=REEF_NONE;
    window->saved.visitors.last=REEF_NONE;
    if(!saved) return;
    window->saved.discovered=intersect(saved->discovered,all_species);
    if(saved->habitat>=REEF_HABITATS) return;
    reef_mask_t pool=reef_habitat_species(saved->habitat);
    window->saved=*saved;
    window->saved.discovered=intersect(saved->discovered,all_species);
    window->saved.bag&=ALL_HABITATS&~(1u<<saved->habitat);
    window->saved.visitors.remaining=intersect(saved->visitors.remaining,pool);
    if(!reef_has(pool,saved->visitors.last))
        window->saved.visitors.last=REEF_NONE;
}

static bool aged(int64_t now_ms, int64_t before_ms, bool same_boot,
                 uint32_t now_epoch, uint32_t before_epoch, uint32_t seconds) {
    if (same_boot) return now_ms >= before_ms && now_ms-before_ms >= (int64_t)seconds*1000;
    return before_epoch && now_epoch >= before_epoch && now_epoch-before_epoch >= seconds;
}

static unsigned word_count(uint32_t mask) {
    unsigned n = 0;
    for (; mask; mask &= mask-1) n++;
    return n;
}

unsigned reef_seen_count(reef_mask_t mask) {
    unsigned count=0;
    for(unsigned w=0;w<REEF_MASK_WORDS;w++) count+=word_count(mask.words[w]);
    return count;
}

static uint32_t game_day(uint32_t epoch) {
    enum { LOCAL_OFFSET_SEC = 8 * 60 * 60 };
    return ((uint64_t)epoch+LOCAL_OFFSET_SEC)/REEF_GAME_DAY_SEC;
}

reef_habitat_t reef_window_target_habitat(reef_window_t *w,uint32_t epoch) {
    uint32_t day=game_day(epoch);
    if(!epoch) {
        if(w->manual_habitat_set) return w->manual_habitat;
        return w->saved.first_game_day && w->saved.habitat<REEF_HABITATS
            ?w->saved.habitat:REEF_NEARSHORE;
    }
    if(w->manual_habitat_set && w->manual_day!=day) w->manual_habitat_set=false;
    if(w->manual_habitat_set) return w->manual_habitat;
    uint32_t first=w->saved.first_game_day;
    return first && day>=first?(day-first)%REEF_HABITATS:REEF_NEARSHORE;
}

reef_habitat_t reef_window_next_habitat(reef_window_t *w,uint32_t epoch) {
    unsigned current=reef_window_target_habitat(w,epoch);
    if(!w->manual_habitat_set && w->saved.habitat<REEF_HABITATS) current=w->saved.habitat;
    w->manual_habitat=(current+1)%REEF_HABITATS;
    w->manual_day=game_day(epoch);
    w->manual_habitat_set=true;
    return w->manual_habitat;
}

bool reef_window_select_habitat(reef_window_t *w,uint32_t epoch) {
    reef_habitat_t habitat=reef_window_target_habitat(w,epoch);
    if(epoch && !w->saved.first_game_day) w->saved.first_game_day=game_day(epoch);
    if(w->saved.habitat==habitat) return false;
    w->saved.habitat=habitat;
    w->saved.entered_at=epoch;
    w->saved.visitors=(reef_rotation_t){.last=REEF_NONE};
    return true;
}

reef_arrival_t reef_window_open(reef_window_t *w,int64_t now_ms,uint32_t epoch) {
    bool first=w->saved.habitat==REEF_NONE;
    bool away=aged(now_ms,w->left_ms,w->left_this_boot,epoch,w->saved.left_at,REEF_AWAY_SEC);
    bool changed=reef_window_select_habitat(w,epoch);
    w->saved.left_at=0;
    w->left_this_boot=false;
    return first?REEF_FIRST:changed?REEF_ROTATE:away?REEF_REFRESH:REEF_RESUME;
}

void reef_window_close(reef_window_t *w,int64_t now_ms,uint32_t epoch) {
    w->left_ms=now_ms;
    w->left_this_boot=true;
    w->saved.left_at=epoch;
}

uint16_t reef_game_minute(unsigned local_minutes) {
    return (uint16_t)((2u * (local_minutes % 1440u)) % 1440u);
}

reef_encounter_plan_t reef_plan_encounters(reef_habitat_t habitat,uint32_t random) {
    static const uint16_t cutoff[][4]={{900,975,992,997},{720,925,980,996}};
    const uint16_t *weights=cutoff[habitat==REEF_NEARSHORE];
    unsigned roll=random%1000;
    unsigned count=1;
    while(count<=4 && roll>=weights[count-1]) count++;
    unsigned mix=random/1000;
    if(count==1) {
        return mix%5==0?(reef_encounter_plan_t){0,1}:(reef_encounter_plan_t){1,0};
    }
    unsigned min=count>REEF_SHADOW_SLOTS?count-REEF_SHADOW_SLOTS:1;
    unsigned max=count<REEF_SLOTS?count:REEF_SLOTS;
    unsigned foreground=min+mix%(max-min+1);
    return (reef_encounter_plan_t){foreground,count-foreground};
}

unsigned reef_quiet_ms(reef_habitat_t habitat,uint32_t random) {
    if(habitat==REEF_NEARSHORE)
        return random%3==0?0:2000+(random/3)%3001;
    return random%5==0?0:4000+(random/5)%(REEF_MAX_QUIET_MS-4000+1);
}

/* Relative encounter weights, in catalogue order. Common fish stay common
 * even when the variety adjustment is active. Slot 28 is retired. */
static const uint8_t encounter_weight[REEF_SPECIES]={
    14,7,12,16,6,3,7,4,5,4,4,3,7,8,5,8,5,8,5,5,8,6,8,6,12,7,2,0,7,10,
    6,6,3,4,5,6,8,4,3,8,
    11,7,5,9,5,4,7,6,8,5,
    4,4,5,2,2,3,10,7,5,3,
    9,4,2,6,8,8,8,5,9,8,
    9,6,5,2,4,4,6,4,7,9,
    5,6,5,6,5,7,6,6,10,5,
    7,8,7,6,6,6,3,3,2,1,
    2,1,
};

static unsigned visitor_weight(unsigned id,const reef_rotation_t *rotation,
                               reef_mask_t discovered,reef_mask_t large,unsigned large_percent,unsigned minute) {
    unsigned weight=encounter_weight[id]*(reef_has(discovered,id)?4u:5u);
    weight*=reef_has(rotation->remaining,id)?4u:3u;
    if(id==rotation->last) weight=(weight+3)/4;
    /* Sea kraits and bobtail squid are more active around twilight or at night. */
    if(minute<1440 && (id==15 || id==20)) {
        bool low_light=minute<420 || minute>=1020;
        if(low_light) weight*=2;
        else if(id==20) weight=(weight+3)/4;
    }
    enum { FIRST_SPECIAL_VISITOR = 96 };
    if(id>=FIRST_SPECIAL_VISITOR) weight=(weight+2)/3;
    if(reef_has(large,id)) weight=(weight*large_percent+99)/100;
    return weight;
}

static uint8_t draw_species(reef_rotation_t *rotation,reef_mask_t pool,reef_mask_t eligible,
                            reef_mask_t discovered,reef_mask_t large,unsigned large_percent,
                            unsigned minute,uint32_t random) {
    pool=intersect(pool,all_species);
    eligible=intersect(eligible,pool);
    rotation->remaining=intersect(rotation->remaining,pool);
    if(!reef_seen_count(rotation->remaining)) rotation->remaining=pool;
    unsigned weight=0;
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        if(reef_has(eligible,id)) weight+=visitor_weight(id,rotation,discovered,large,large_percent,minute);
    }
    if(!weight) return REEF_NONE;
    unsigned choice=random%weight;
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        if(!reef_has(eligible,id)) continue;
        unsigned w=visitor_weight(id,rotation,discovered,large,large_percent,minute);
        if(choice<w) {
            reef_mark(&rotation->remaining,id,false);
            rotation->last=id;
            return id;
        }
        choice-=w;
    }
    return REEF_NONE;
}

uint8_t reef_draw_species(reef_rotation_t *rotation,reef_mask_t pool,reef_mask_t eligible,
                          reef_mask_t discovered,reef_mask_t large,unsigned minute,uint32_t random) {
    return draw_species(rotation,pool,eligible,discovered,large,60,minute,random);
}

uint8_t reef_draw_silhouette(reef_rotation_t *rotation,reef_mask_t pool,reef_mask_t eligible,
                             reef_mask_t large,unsigned minute,uint32_t random) {
    return draw_species(rotation,pool,eligible,(reef_mask_t){0},large,80,minute,random);
}

enum {
    REEF_GRID_TOTAL_ROWS = (REEF_CATALOGUE_COUNT+REEF_GRID_COLUMNS-1)/REEF_GRID_COLUMNS,
    REEF_GRID_LAST_START = (REEF_GRID_TOTAL_ROWS-REEF_GRID_ROWS)*REEF_GRID_COLUMNS,
};

unsigned reef_catalogue_start(unsigned start, unsigned selected) {
    unsigned row_start=selected-selected%REEF_GRID_COLUMNS;
    if(row_start<start) return row_start;
    if(row_start>=start+REEF_GRID_COUNT) return row_start-(REEF_GRID_COUNT-REEF_GRID_COLUMNS);
    return start;
}

unsigned reef_catalogue_next_start(unsigned start) {
    if(start==REEF_GRID_LAST_START) return 0;
    unsigned next=start+2*REEF_GRID_COLUMNS;
    return next<REEF_GRID_LAST_START?next:REEF_GRID_LAST_START;
}

unsigned reef_catalogue_id(unsigned index) {
    return index<REEF_RETIRED_SPIDER_CRAB?index:index+1;
}

unsigned reef_catalogue_index(unsigned species) {
    return species<REEF_RETIRED_SPIDER_CRAB?species:species-1;
}

unsigned reef_catalogue_adjacent(unsigned species, int direction) {
    unsigned index=reef_catalogue_index(species);
    unsigned step=direction<0?REEF_CATALOGUE_COUNT-1:1;
    return reef_catalogue_id((index+step)%REEF_CATALOGUE_COUNT);
}

/* Encounter tuning, in screen pixels per second and pixels of vertical travel.
 * Counts below describe game encounters, not observed population frequencies. */
static const struct { uint8_t speed, sway, waves, turn; } motion[REEF_SPECIES] = {
    {13,12,3,60}, {7,12,2,15}, {12,14,2,45}, {23,21,2,55}, {9,24,1,12},
    {10,16,1, 0}, {17,21,2,25}, {12,24,1,12}, {6,14,2,22}, {7,15,2,20},
    {10,16,1, 0}, {11,26,1, 0}, {24,27,2,40}, {10,16,1,12}, {12,18,1,0},
    {16,22,3,35}, {5,4,2, 0}, {20,29,3,32}, {8,20,2,16}, {8,17,2,19},
    {14,11,3,16}, {13,12,2,25}, {8,24,3, 0}, {7,3,2, 0}, {7,26,2, 0},
    {7,21,2, 0}, {5,22,1, 0}, {5,4,2, 0}, {6,4,2, 0}, {3,2,1, 0},
    {11,9,2,13}, {9,12,2,30}, {14,21,2,14}, {7,4,2,12}, {11,5,3,25},
    {6,11,2,16}, {5,4,2,0}, {8,3,2,16}, {8,4,2,22}, {15,17,2,30},
    {17,15,3,26}, {9,6,2,24}, {10,17,2,15}, {7,4,2,20}, {6,3,2,12},
    {8,13,2,8}, {7,4,2,10}, {6,4,2,10}, {7,7,2,8}, {5,3,2,8},
    {10,12,2,12}, {6,4,2,16}, {5,3,2,0}, {16,19,2,0}, {18,14,2,10},
    {25,18,2,22}, {26,20,3,12}, {24,19,3,28}, {8,3,2,0}, {20,23,2,10},
    {23,21,2,8}, {10,5,2,0}, {12,15,2,0}, {8,3,2,0}, {8,3,2,0},
    {10,21,2,0}, {11,16,2,0}, {13,17,3,6}, {14,15,2,10}, {16,12,3,24},
    {19,20,3,30}, {10,18,2,15}, {8,5,2,4}, {9,17,2,0}, {8,16,2,8},
    {10,14,2,12}, {6,5,2,0}, {7,18,2,0}, {9,12,2,15}, {13,18,2,18},
    {9,16,2,7}, {10,22,2,6}, {15,20,3,16}, {9,19,2,12}, {10,13,2,0},
    {9,17,2,0}, {7,20,2,0}, {8,23,2,0}, {5,4,2,0}, {8,21,3,0},
    {7,5,2,13}, {5,3,2,6}, {4,3,2,0}, {4,3,2,0}, {7,17,2,0},
    {6,20,2,0}, {12,17,2,5}, {22,3,2,0}, {9,3,2,0}, {11,10,2,0},
    {8,3,2,0}, {11,3,2,0},
};

/* Sorted by catalogue ID. Patch is independent individuals in the same
 * area, drift follows the same current, home stays near one shelter. */
static const struct { reef_group_t mode; uint8_t chance, min, max; } groups[REEF_SPECIES] = {
    {REEF_HOME,  82,  2, 4},  /* 01 Clownfish */
    {REEF_PATCH, 12,  2, 2},  /* 02 Leafy seadragon */
    {REEF_HOME,  78,  3, 7},  /* 03 Banggai cardinalfish */
    {REEF_SCHOOL,94, 12,16},  /* 04 Pacific sardine */
    {REEF_PATCH,  8,  2, 2},  /* 05 Ocean sunfish */
    {REEF_PATCH,  8,  2, 2},  /* 06 Whale shark */
    {REEF_SCHOOL,48,  2, 4},  /* 07 Scalloped hammerhead */
    {REEF_PATCH, 12,  2, 3},  /* 08 Giant manta */
    {REEF_SOLO,   0,  1, 1},  /* 09 Barreleye */
    {REEF_SOLO,   0,  1, 1},  /* 10 Blackdevil */
    {REEF_CALF,  13,  2, 2},  /* 11 Humpback */
    {REEF_CALF,  10,  2, 2},  /* 12 Sperm whale */
    {REEF_SCHOOL,82,  2, 5},  /* 13 Bottlenose dolphin */
    {REEF_PATCH, 24,  2, 3},  /* 14 Green turtle */
    {REEF_SOLO,   0,  1, 1},  /* 15 Leatherback */
    {REEF_PATCH, 16,  2, 2},  /* 16 Banded sea krait */
    {REEF_SOLO,   0,  1, 1},  /* 17 Giant Pacific octopus */
    {REEF_SCHOOL,42,  2, 4},  /* 18 Humboldt squid */
    {REEF_SOLO,   0,  1, 1},  /* 19 Vampire squid */
    {REEF_PATCH, 16,  2, 3},  /* 20 Chambered nautilus */
    {REEF_PATCH, 16,  2, 3},  /* 21 Hawaiian bobtail squid */
    {REEF_PATCH, 18,  2, 3},  /* 22 Common cuttlefish */
    {REEF_PATCH, 42,  2, 5},  /* 23 Sea angel */
    {REEF_DRIFT, 65,  2, 5},  /* 24 Blue dragon */
    {REEF_DRIFT, 75,  3, 7},  /* 25 Pacific sea nettle */
    {REEF_PATCH,  8,  2, 2},  /* 26 Bloody-belly comb jelly */
    {REEF_SOLO,   0,  1, 1},  /* 27 Giant phantom jelly */
    {REEF_SOLO,   0,  1, 1},  /* 28 retired */
    {REEF_SOLO,   0,  1, 1},  /* 29 Peacock mantis shrimp */
    {REEF_PATCH, 28,  2, 4},  /* 30 Blue sea star */
    {REEF_PATCH, 15, 2, 3},  /* 31 蓝点条尾魟 */
    {REEF_SOLO, 0, 1, 1},  /* 32 红狮子鱼 */
    {REEF_PATCH, 22, 2, 3},  /* 33 海獭 */
    {REEF_SOLO, 0, 1, 1},  /* 34 斑点须鲨 */
    {REEF_SOLO, 0, 1, 1},  /* 35 斑马裸胸鳝 */
    {REEF_PATCH, 26, 2, 3},  /* 36 大腹海马 */
    {REEF_HOME, 90, 4, 7},  /* 37 斑点花园鳗 */
    {REEF_SOLO, 0, 1, 1},  /* 38 火焰乌贼 */
    {REEF_SOLO, 0, 1, 1},  /* 39 大蓝环章鱼 */
    {REEF_PATCH, 18, 2, 3},  /* 40 毕加索炮弹鱼 */
    {REEF_SCHOOL, 72, 4, 8},  /* 41 蓝刺尾鱼 */
    {REEF_PATCH, 32, 2, 3},  /* 42 麒麟鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 43 长角箱鲀 */
    {REEF_HOME, 70, 2, 4},  /* 44 白条清洁虾 */
    {REEF_SOLO, 0, 1, 1},  /* 45 装饰蟹 */
    {REEF_SOLO, 0, 1, 1},  /* 46 西班牙舞娘 */
    {REEF_HOME, 68, 2, 3},  /* 47 丝鳍虾虎鱼 */
    {REEF_HOME, 24, 2, 3},  /* 48 兰氏鼓虾 */
    {REEF_HOME, 58, 2, 5},  /* 49 黄头后颌鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 50 安娜多彩海蛞蝓 */
    {REEF_SOLO, 0, 1, 1},  /* 51 尖翅燕鱼（幼体） */
    {REEF_SOLO, 0, 1, 1},  /* 52 疣躄鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 53 虎斑法螺 */
    {REEF_CALF, 24, 2, 2},  /* 54 虎鲸 */
    {REEF_SOLO, 0, 1, 1},  /* 55 大白鲨 */
    {REEF_SCHOOL, 48, 2, 4},  /* 56 印太旗鱼 */
    {REEF_SCHOOL, 86, 5, 10},  /* 57 黄鳍金枪鱼 */
    {REEF_SCHOOL, 66, 3, 6},  /* 58 鲯鳅 */
    {REEF_DRIFT, 52, 2, 5},  /* 59 葡萄牙僧帽水母 */
    {REEF_PATCH, 28, 2, 3},  /* 60 大西洋海鹦 */
    {REEF_SCHOOL, 74, 4, 8},  /* 61 大西洋飞鱼 */
    {REEF_PATCH, 17, 2, 3},  /* 62 大船蛸 */
    {REEF_SOLO, 0, 1, 1},  /* 63 紫毯蛸 */
    {REEF_DRIFT, 53, 2, 4},  /* 64 紫螺 */
    {REEF_DRIFT, 88, 4, 9},  /* 65 帆水母 */
    {REEF_DRIFT, 59, 3, 6},  /* 66 夜光游水母 */
    {REEF_DRIFT, 61, 3, 6},  /* 67 梭形樽海鞘 */
    {REEF_SOLO, 0, 1, 1},  /* 68 车轮螺 */
    {REEF_SCHOOL, 85, 6, 12},  /* 69 红铠甲虾 */
    {REEF_SCHOOL, 62, 3, 7},  /* 70 斑纹漂鱼 */
    {REEF_SCHOOL, 58, 2, 5},  /* 71 领航鱼 */
    {REEF_DRIFT, 23, 2, 4},  /* 72 刺鲀（幼体） */
    {REEF_PATCH, 20, 2, 3},  /* 73 马尾藻躄鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 74 皇带鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 75 帝王小飞象章鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 76 宽咽囊鳗 */
    {REEF_SOLO, 0, 1, 1},  /* 77 三脚鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 78 深海兜帽海蛞蝓 */
    {REEF_SOLO, 0, 1, 1},  /* 79 尖牙鱼 */
    {REEF_PATCH, 20, 2, 4},  /* 80 太平洋蝰鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 81 黑巨口鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 82 草莓鱿鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 83 断腕鱿鱼 */
    {REEF_PATCH, 13, 2, 3},  /* 84 透明中层章鱼 */
    {REEF_SOLO, 0, 1, 1},  /* 85 桶栖端足虾 */
    {REEF_DRIFT, 27, 2, 4},  /* 86 深海瓜水母 */
    {REEF_SOLO, 0, 1, 1},  /* 87 韦氏冠水母 */
    {REEF_SOLO, 0, 1, 1},  /* 88 双列管水母 */
    {REEF_PATCH, 74, 3, 6},  /* 89 海猪 */
    {REEF_PATCH, 14, 2, 3},  /* 90 游泳海参 */
    {REEF_PATCH, 30, 2, 4},  /* 91 马里亚纳狮子鱼 */
    {REEF_PATCH, 55, 2, 4},  /* 92 粉红海胆 */
    {REEF_PATCH, 31, 2, 4},  /* 93 鳞甲海参 */
    {REEF_PATCH, 39, 2, 4},  /* 94 筐蛇尾 */
    {REEF_DRIFT, 43, 2, 4},  /* 95 气球蠕虫 */
    {REEF_PATCH, 19, 2, 3},  /* 96 红头住囊虫 */
    {REEF_SOLO, 0, 1, 1},  /* 97 水肺潜水员 */
    {REEF_SOLO, 0, 1, 1},  /* 98 皮划艇 */
    {REEF_SOLO, 0, 1, 1},  /* 99 漂流瓶 */
    {REEF_SOLO, 0, 1, 1},  /* 100 载人科考潜水艇 */
    {REEF_SOLO, 0, 1, 1},  /* 101 一颗路过的椰子 */
    {REEF_SOLO, 0, 1, 1},  /* 102 海绵宝宝和派大星 */
};

bool reef_species_bubbles(unsigned species) {
    /* Stylized bubbles for bony fish and the scuba diver. Leave sharks,
       rays, mammals, jellyfish, bottom invertebrates and props quiet. */
    switch(species+1) {
        case 1: case 2: case 3: case 4: case 5: case 9: case 10:
        case 32: case 35: case 36: case 37: case 40: case 41: case 42:
        case 43: case 47: case 49: case 51: case 52:
        case 56: case 57: case 58: case 61: case 70: case 71: case 72:
        case 73: case 74: case 76: case 77: case 79: case 80: case 81:
        case 91: case 97:
            return true;
        default:
            return false;
    }
}

unsigned reef_bubble_diameter(unsigned creature_width) {
    unsigned size=3+creature_width/22;
    return size>9?9:size;
}

reef_group_t reef_group_mode(unsigned species) {
    return groups[species].mode;
}

unsigned reef_group_count(unsigned species,unsigned minute,uint32_t random) {
    if((species==15 || species==20) && ((minute>=420 && minute<1020) || minute>=1440))
        return 1;
    unsigned chance=random%100, spread=random/100;
    if(chance<groups[species].chance) {
        unsigned min=groups[species].min, max=groups[species].max;
        return min+spread%(max-min+1);
    }
    return species==3?3+spread%3:1;
}

reef_swim_t reef_swim(unsigned species,uint32_t seed,unsigned travel) {
    unsigned rate=85+(seed>>8)%31;
    return (reef_swim_t){
        .travel=(uint16_t)travel,
        .speed=(uint8_t)((motion[species].speed*rate+50)/100),
        .sway=motion[species].sway,
        .waves=motion[species].waves,
        .turn=seed%100<motion[species].turn,
        .leftward=(seed>>31)!=0,
        .home=groups[species].mode==REEF_HOME,
    };
}

/* Smooth integer interpolation with a 0..1024 parameter. */
static int eased(int x) {
    return x*x*(3072-2*x)/1048576;
}

static int wave(unsigned t) {
    unsigned quadrant=(t/256)%4;
    int fraction=(int)(t%256)*4;
    if(quadrant&1) fraction=1024-fraction;
    int value=eased(fraction);
    return quadrant>=2?-value:value;
}

reef_position_t reef_swim_position(reef_swim_t swim,unsigned progress,int height) {
    int t=progress>1024?1024:(int)progress;
    int x=t+wave(t)*18/1024;
    bool leftward=swim.leftward;
    if(swim.home) {
        /* Approach the shelter, stay near it, then leave through the other edge. */
        if(t<270) x=480*eased(t*1024/270)/1024;
        else if(t<780) {
            unsigned loop=(unsigned)(t-270)*1024/510;
            x=480+wave(loop)*67/1024;
            if(loop>=256 && loop<768) leftward=!leftward;
        } else x=480+544*eased((t-780)*1024/244)/1024;
    } else if(swim.turn) {
        /* A short reversal starts well after entry and rejoins the original path. */
        if(t<410) x=450*eased(t*1024/410)/1024;
        else if(t<610) {
            x=450-85*eased((t-410)*1024/200)/1024;
            leftward=!leftward;
        } else x=365+659*eased((t-610)*1024/414)/1024;
    }
    int offset=((int)swim.travel-REEF_W)/2;
    x=x*(int)swim.travel/1024-offset;
    if(swim.leftward) x=REEF_W-x;
    int y=height+swim.sway*wave(t*swim.waves)/1024;
    return (reef_position_t){x,y,leftward};
}

static unsigned progress_at_x(reef_swim_t swim,int x) {
    unsigned lo=0, hi=1024;
    swim.leftward=false;
    while(lo<hi) {
        unsigned mid=(lo+hi)/2;
        if(reef_swim_position(swim,mid,0).x<x) lo=mid+1;
        else hi=mid;
    }
    return lo;
}

reef_travel_t reef_travel(reef_swim_t swim,unsigned natural_ms) {
    unsigned entry=progress_at_x(swim,REEF_EDGE_INSET);
    unsigned exit=progress_at_x(swim,REEF_W-REEF_EDGE_INSET);
    unsigned approach=natural_ms*entry/1024;
    unsigned departure=natural_ms*(1024-exit)/1024;
    unsigned middle=natural_ms*(exit-entry)/1024;
    if(approach>REEF_MAX_EDGE_MS) approach=REEF_MAX_EDGE_MS;
    if(departure>REEF_MAX_EDGE_MS) departure=REEF_MAX_EDGE_MS;
    return (reef_travel_t){approach,approach+middle,approach+middle+departure,entry,exit};
}

unsigned reef_travel_progress(reef_travel_t travel,unsigned age_ms) {
    if(age_ms>=travel.total_ms) return 1024;
    if(age_ms<travel.entry_ms) return age_ms*travel.entry_progress/travel.entry_ms;
    if(age_ms<travel.exit_ms)
        return travel.entry_progress+(age_ms-travel.entry_ms)*(travel.exit_progress-travel.entry_progress)/
            (travel.exit_ms-travel.entry_ms);
    return travel.exit_progress+(age_ms-travel.exit_ms)*(1024-travel.exit_progress)/
        (travel.total_ms-travel.exit_ms);
}

/* Midpoint quantiles of N(0,1), scaled by 32. Sample each axis once per member. */
static const int8_t normal_quantile[64]={
    -77, -64, -56, -51, -47, -44, -41, -38,
    -36, -33, -31, -29, -27, -26, -24, -22,
    -21, -19, -18, -16, -15, -14, -12, -11,
    -10,  -8,  -7,  -6,  -4,  -3,  -2,  -1,
      1,   2,   3,   4,   6,   7,   8,  10,
     11,  12,  14,  15,  16,  18,  19,  21,
     22,  24,  26,  27,  29,  31,  33,  36,
     38,  41,  44,  47,  51,  56,  64,  77,
};

reef_member_t reef_group_member(unsigned species,reef_layer_t layer,unsigned member,uint32_t seed,unsigned age_ms) {
    if(!member) return (reef_member_t){0,0,256,100};
    uint32_t random=seed+UINT32_C(0x9e3779b9)*member;
    random^=random>>16;
    random*=UINT32_C(0x7feb352d);
    random^=random>>15;
    reef_group_t mode=groups[species].mode;
    unsigned beat=age_ms*(21+random%18)/100+(random>>20);
    int wobble_x=wave(beat), wobble_y=wave(beat+256);
    int jitter_x=(int)(random%13)-6+wobble_x*6/1024;
    unsigned size=205+random%55, rate=90+random%22;

    if(mode==REEF_CALF)
        return (reef_member_t){66+jitter_x,28+(int)((random>>8)%9)-4+wobble_y*4/1024,
                               141+random%28,88+random%18};

    if(layer!=REEF_WATER_COLUMN) {
        /* A surface or substrate provides room sideways, very little vertically. */
        int side=member%2?1:-1;
        int rank=(int)(member+1)/2;
        int band=layer==REEF_SURFACE_BAND?2:5;
        int dy=normal_quantile[(random>>18)&63]*(band-1)/77+wobble_y/1024;
        return (reef_member_t){side*rank*23+jitter_x,dy,size,rate};
    }

    /* Each axis uses separate hash bits. Only the gentle local motion changes with time. */
    int spread_x=28, spread_y=28;
    if(mode==REEF_SCHOOL) {
        bool wide=species==6 || species==12 || species==55 || species==56;
        spread_x=wide?38:26;
        spread_y=wide?20:15;
        size=198+random%58;
        rate=89+random%25;
    } else if(mode==REEF_HOME) {
        spread_x=17;
        spread_y=14;
    }
    int dx=normal_quantile[(random>>12)&63]*spread_x/32;
    int dy=normal_quantile[(random>>18)&63]*spread_y/32;
    /* Large independent visitors share a feeding area with space between bodies. */
    if(species==5 || species==7 || species==13) {
        int gap=species==13?35:65;
        dx=(member%2?1:-1)*(gap+(dx<0?-dx:dx)/2);
    }
    return (reef_member_t){dx+wobble_x*5/1024,dy+wobble_y*3/1024,size,rate};
}

int reef_near_zoom(int width,int height) {
    int zoom=512;
    if(width>0 && width*zoom>288*256) zoom=288*256/width;
    if(height>0 && height*zoom>240*256) zoom=240*256/height;
    return zoom<300?300:zoom;
}

reef_camera_t reef_camera_blend(reef_camera_t from,reef_camera_t to,unsigned progress) {
    int n=eased(progress>1024?1024:(int)progress);
    return (reef_camera_t){from.x+(to.x-from.x)*n/1024,
                           from.y+(to.y-from.y)*n/1024,
                           from.zoom+(to.zoom-from.zoom)*n/1024};
}

reef_camera_t reef_camera_fit(reef_camera_t camera) {
    /* The near view stays inside the far view's sides. A visitor already
       outside those edges must stay outside during a pan or zoom. */
    if(camera.zoom<REEF_FAR) camera.zoom=REEF_FAR;
    int half_width=(REEF_CENTER_X*REEF_FAR+camera.zoom-1)/camera.zoom;
    if(camera.x<half_width) camera.x=half_width;
    if(camera.x>REEF_W-half_width) camera.x=REEF_W-half_width;
    return camera;
}

reef_position_t reef_project(reef_camera_t camera,reef_position_t position,unsigned depth) {
    int zoom=REEF_FAR+(camera.zoom-REEF_FAR)*(int)depth/256;
    int x=REEF_CENTER_X+(camera.x-REEF_CENTER_X)*(int)depth/256;
    int y=REEF_CENTER_Y+(camera.y-REEF_CENTER_Y)*(int)depth/256;
    position.x=REEF_CENTER_X+(position.x-x)*zoom/256;
    position.y=REEF_CENTER_Y+(position.y-y)*zoom/256;
    return position;
}

uint8_t reef_deep_reveal(uint8_t previous,bool focused,int zoom,int near_zoom,unsigned elapsed_ms) {
    int target=0;
    if(focused && near_zoom>REEF_FAR) {
        int half_range=(near_zoom-REEF_FAR)/2;
        int start=REEF_FAR+(half_range<24?half_range:24);
        if(zoom>=near_zoom) target=255;
        else if(zoom>start) target=(zoom-start)*255/(near_zoom-start);
    }
    /* Carry the previous focus's color through the first part of a camera move. */
    enum { FADE_MS=240 };
    int step=elapsed_ms>=FADE_MS?255:(int)(elapsed_ms*255+FADE_MS-1)/FADE_MS;
    if(target>(int)previous+step) return previous+step;
    if(target<(int)previous-step) return previous-step;
    return target;
}
