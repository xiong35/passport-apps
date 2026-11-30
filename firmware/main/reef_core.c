#include "reef_core.h"

#define SPECIES(n) (UINT32_C(1) << ((n)-1))
#define ALL_HABITATS ((1u << REEF_HABITATS) - 1u)
#define RETIRED_SPECIES (UINT32_C(1) << REEF_RETIRED_SPIDER_CRAB)
#define ALL_SPECIES (((UINT32_C(1) << REEF_SPECIES) - 1u) & ~RETIRED_SPECIES)

/* One candidate pool per scene. Green turtles can visit nearshore and open sea. */
static const uint32_t pools[REEF_HABITATS] = {
    [REEF_NEARSHORE]=SPECIES(1)|SPECIES(2)|SPECIES(3)|SPECIES(14)|SPECIES(16)|SPECIES(17)|
                     SPECIES(21)|SPECIES(22)|SPECIES(25)|SPECIES(29)|SPECIES(30),
    [REEF_OPEN_SEA]=SPECIES(4)|SPECIES(5)|SPECIES(6)|SPECIES(7)|SPECIES(8)|SPECIES(11)|
                    SPECIES(13)|SPECIES(14)|SPECIES(15)|SPECIES(23)|SPECIES(24),
    [REEF_DEEP_SEA]=SPECIES(9)|SPECIES(10)|SPECIES(12)|SPECIES(18)|SPECIES(19)|
                    SPECIES(20)|SPECIES(26)|SPECIES(27),
};

uint32_t reef_habitat_species(unsigned habitat) {
    return habitat<REEF_HABITATS?pools[habitat]:0;
}

void reef_saved_migrate(reef_saved_t *out,const reef_saved_v1_t *old) {
    *out=(reef_saved_t){.discovered=old->discovered,.habitat=REEF_NONE,.visitors={.last=REEF_NONE}};
    if(old->habitat>=2*REEF_HABITATS) return;
    out->habitat=old->habitat/2;
    out->entered_at=old->entered_at;
    out->left_at=old->left_at;
    for(unsigned habitat=0;habitat<REEF_HABITATS;habitat++) {
        unsigned old_pair=3u<<(2*habitat);
        if((old->bag&old_pair)==old_pair) out->bag|=1u<<habitat;
    }
}

void reef_window_init(reef_window_t *window,const reef_saved_t *saved) {
    *window=(reef_window_t){0};
    window->saved.habitat=REEF_NONE;
    window->saved.visitors.last=REEF_NONE;
    if(!saved) return;
    window->saved.discovered=saved->discovered&ALL_SPECIES;
    uint32_t pool=reef_habitat_species(saved->habitat);
    if(!pool) return;
    window->saved=*saved;
    window->saved.discovered&=ALL_SPECIES;
    window->saved.bag&=ALL_HABITATS&~(1u<<saved->habitat);
    window->saved.visitors.remaining&=pool;
    if(saved->visitors.last>=REEF_SPECIES || !(pool&(UINT32_C(1)<<saved->visitors.last)))
        window->saved.visitors.last=REEF_NONE;
}

static bool aged(int64_t now_ms, int64_t before_ms, bool same_boot,
                 uint32_t now_epoch, uint32_t before_epoch, uint32_t seconds) {
    if (same_boot) return now_ms >= before_ms && now_ms-before_ms >= (int64_t)seconds*1000;
    return before_epoch && now_epoch >= before_epoch && now_epoch-before_epoch >= seconds;
}

unsigned reef_seen_count(uint32_t mask) {
    unsigned n = 0;
    for (; mask; mask &= mask-1) n++;
    return n;
}

reef_arrival_t reef_window_open(reef_window_t *w, int64_t now_ms, uint32_t epoch, uint32_t random) {
    reef_arrival_t arrival = REEF_RESUME;
    bool first = w->saved.habitat == REEF_NONE;
    bool away = aged(now_ms,w->left_ms,w->left_this_boot,epoch,w->saved.left_at,REEF_AWAY_SEC);
    bool mature = aged(now_ms,w->entered_ms,w->entered_this_boot,
                       epoch,w->saved.entered_at,REEF_HABITAT_SEC);
    if (first) {
        w->saved.habitat = REEF_NEARSHORE;
        w->saved.bag = ALL_HABITATS & ~1u;
        arrival = REEF_FIRST;
    } else if (away && mature) {
        unsigned old = w->saved.habitat;
        unsigned available = w->saved.bag ? w->saved.bag : ALL_HABITATS & ~(1u << old);
        unsigned ordinal = random % reef_seen_count(available);
        for (unsigned i=0; i<REEF_HABITATS; i++) {
            if (!(available & (1u << i))) continue;
            if (ordinal-- == 0) { w->saved.habitat = i; break; }
        }
        /* If this starts a new bag, put the old habitat back for later in this bag. */
        w->saved.bag = (w->saved.bag ? w->saved.bag : ALL_HABITATS) & ~(1u << w->saved.habitat);
        arrival = REEF_ROTATE;
    } else if (away) {
        arrival = REEF_REFRESH;
    }
    if (first || arrival == REEF_ROTATE) {
        w->saved.visitors=(reef_rotation_t){.last=REEF_NONE};
        w->entered_ms = now_ms;
        w->saved.entered_at = epoch;
    } else if (!w->entered_this_boot) {
        w->entered_ms = now_ms;
        if (epoch && w->saved.entered_at && epoch >= w->saved.entered_at)
            w->entered_ms -= (int64_t)(epoch-w->saved.entered_at)*1000;
    }
    w->entered_this_boot = true;
    if (!w->saved.entered_at && epoch && (now_ms-w->entered_ms)/1000 < epoch)
        w->saved.entered_at = epoch-(uint32_t)((now_ms-w->entered_ms)/1000);
    w->saved.left_at = 0;
    w->left_this_boot = false;
    return arrival;
}

void reef_window_close(reef_window_t *w, int64_t now_ms, uint32_t epoch) {
    w->left_ms = now_ms;
    w->left_this_boot = true;
    w->saved.left_at = epoch;
    if (!w->saved.entered_at && epoch && w->entered_this_boot && (now_ms-w->entered_ms)/1000 < epoch)
        w->saved.entered_at = epoch-(uint32_t)((now_ms-w->entered_ms)/1000);
}

uint16_t reef_game_minute(unsigned local_minutes) {
    return (uint16_t)((2u * (local_minutes % 1440u)) % 1440u);
}

/* Relative encounter weights, in catalogue order. Common fish stay common
 * even when the variety adjustment is active. Slot 28 is retired. */
static const uint8_t encounter_weight[REEF_SPECIES]={
    14,7,12,16,6,3,7,4,5,4,4,3,7,8,5,8,5,8,5,5,8,6,8,6,12,7,2,0,7,10,
};

static unsigned visitor_weight(unsigned id,uint32_t bit,const reef_rotation_t *rotation,
                               uint32_t discovered,unsigned minute) {
    unsigned weight=encounter_weight[id]*(discovered&bit?4u:5u);
    weight*=rotation->remaining&bit?4u:3u;
    if(id==rotation->last) weight=(weight+3)/4;
    /* Sea kraits and bobtail squid are more active around twilight or at night. */
    if(minute<1440 && (id==15 || id==20)) {
        bool low_light=minute<420 || minute>=1020;
        if(low_light) weight*=2;
        else if(id==20) weight=(weight+3)/4;
    }
    return weight;
}

uint8_t reef_draw_species(reef_rotation_t *rotation,uint32_t pool,uint32_t eligible,
                          uint32_t discovered,unsigned minute,uint32_t random) {
    pool&=ALL_SPECIES;
    eligible&=pool;
    if(!eligible) return REEF_NONE;
    rotation->remaining&=pool;
    if(!rotation->remaining) rotation->remaining=pool;
    unsigned weight=0;
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        uint32_t bit=UINT32_C(1)<<id;
        if(eligible&bit) weight+=visitor_weight(id,bit,rotation,discovered,minute);
    }
    if(!weight) return REEF_NONE;
    unsigned choice=random%weight;
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        uint32_t bit=UINT32_C(1)<<id;
        if(!(eligible&bit)) continue;
        unsigned w=visitor_weight(id,bit,rotation,discovered,minute);
        if(choice<w) {
            rotation->remaining&=~bit;
            rotation->last=id;
            return id;
        }
        choice-=w;
    }
    return REEF_NONE;
}

unsigned reef_next_catalogue_page(unsigned index) {
    unsigned base=index-index%REEF_GRID_COUNT+REEF_GRID_COUNT;
    if(base>=REEF_CATALOGUE_COUNT) base=0;
    unsigned selected=base+index%REEF_GRID_COUNT;
    return selected<REEF_CATALOGUE_COUNT?selected:REEF_CATALOGUE_COUNT-1;
}

unsigned reef_catalogue_id(unsigned index) {
    return index<REEF_RETIRED_SPIDER_CRAB?index:index+1;
}

unsigned reef_catalogue_index(unsigned species) {
    return species<REEF_RETIRED_SPIDER_CRAB?species:species-1;
}

uint8_t reef_next_discovered(uint32_t mask, unsigned current, int direction) {
    if (current >= REEF_SPECIES) return REEF_NONE;
    mask&=ALL_SPECIES;
    for (unsigned n=0; n<REEF_SPECIES; n++) {
        current=(current + (direction<0 ? REEF_SPECIES-1 : 1)) % REEF_SPECIES;
        if (mask & (UINT32_C(1)<<current)) return current;
    }
    return REEF_NONE;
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
};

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

reef_member_t reef_group_member(unsigned species,unsigned member,uint32_t seed,unsigned age_ms) {
    if(!member) return (reef_member_t){0,0,256,100};
    uint32_t random=seed+UINT32_C(0x9e3779b9)*member;
    random^=random>>16;
    random*=UINT32_C(0x7feb352d);
    random^=random>>15;
    int x=(int)(random%13)-6, y=(int)((random>>8)%9)-4;
    /* Individual speed varies within a small area around the shared trajectory. */
    unsigned beat=age_ms*(21+random%18)/100+(random>>20);
    x+=wave(beat)*6/1024;
    y+=wave(beat+256)*4/1024;
    reef_group_t mode=groups[species].mode;
    if(mode==REEF_CALF) return (reef_member_t){66+x,28+y,141+random%28,88+random%18};
    if(species==3) {
        /* Four staggered lanes with jitter around each lane's centre. */
        int lane=(int)(member%4), rank=(int)(member/4);
        return (reef_member_t){(rank*2-3)*15+lane*3-4+x,
                               (lane*2-3)*13+y,198+random%58,89+random%25};
    }
    int direction=member&1?1:-1;
    int space=mode==REEF_HOME?17:mode==REEF_DRIFT?23:31;
    if(species==5 || species==7) space=75;
    else if(species==13) space=42;
    int level=13+(int)(member/2)*7;
    if(species==23 || species==29) level=2;
    else if(species==5 || species==7) level=34;
    return (reef_member_t){direction*(space+(int)(member/2)*10)+x,
                           direction*level+y,205+random%55,90+random%22};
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
