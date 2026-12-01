#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum { REEF_NEARSHORE, REEF_OPEN_SEA, REEF_DEEP_SEA, REEF_HABITATS } reef_habitat_t;
enum { REEF_SPECIES = 102, REEF_SLOTS = 3, REEF_SHADOW_SLOTS = 2, REEF_NONE = 255 };
enum { REEF_GRID_COLUMNS = 4, REEF_GRID_ROWS = 4, REEF_GRID_COUNT = REEF_GRID_COLUMNS * REEF_GRID_ROWS };
/* Keep the retired species' stored ID out of the display order. */
enum { REEF_RETIRED_SPIDER_CRAB = 27, REEF_CARTOON_DUO = 101, REEF_CATALOGUE_COUNT = REEF_SPECIES-1 };
enum { REEF_AWAY_SEC = 180, REEF_GAME_DAY_SEC = 12 * 60 * 60, REEF_DISCOVERY_MS = 2000 };
typedef enum { REEF_VIEW, REEF_CATALOGUE, REEF_DETAIL, REEF_MENU } reef_page_t;
typedef enum { REEF_RESUME, REEF_REFRESH, REEF_FIRST, REEF_ROTATE } reef_arrival_t;

typedef struct {
    uint32_t discovered;
    uint32_t entered_at;
    uint32_t left_at;
    uint8_t habitat;
    uint8_t bag;
    uint8_t region;
    uint8_t reserved;
} reef_saved_v1_t;

typedef struct {
    uint32_t discovered;
    uint32_t entered_at;
    uint32_t left_at;
    struct { uint32_t remaining; uint8_t last; } visitors;
    uint8_t habitat;
    uint8_t bag;
} reef_saved_v2_t;

enum { REEF_MASK_WORDS = (REEF_SPECIES+31)/32 };
typedef struct { uint32_t words[REEF_MASK_WORDS]; } reef_mask_t;

static inline bool reef_has(reef_mask_t mask, unsigned id) {
    return id<REEF_SPECIES && (mask.words[id/32]&(UINT32_C(1)<<(id%32)))!=0;
}

static inline void reef_mark(reef_mask_t *mask, unsigned id, bool set) {
    if(id>=REEF_SPECIES) return;
    uint32_t bit=UINT32_C(1)<<(id%32);
    if(set) mask->words[id/32]|=bit;
    else mask->words[id/32]&=~bit;
}

typedef struct {
    reef_mask_t remaining;
    uint8_t last;
} reef_rotation_t;

typedef struct {
    reef_mask_t discovered;
    uint32_t entered_at;
    uint32_t left_at;
    reef_rotation_t visitors;
    uint8_t habitat;
    uint8_t bag;
    uint32_t first_game_day;
} reef_saved_t;

typedef struct {
    reef_saved_t saved;
    int64_t left_ms;
    uint32_t manual_day;
    reef_habitat_t manual_habitat;
    bool left_this_boot, manual_habitat_set;
} reef_window_t;

void reef_saved_migrate(reef_saved_t *out, const reef_saved_v1_t *old);
void reef_saved_migrate_v2(reef_saved_t *out, const reef_saved_v2_t *old);
void reef_window_init(reef_window_t *window, const reef_saved_t *saved);
reef_arrival_t reef_window_open(reef_window_t *window, int64_t now_ms, uint32_t epoch);
reef_habitat_t reef_window_target_habitat(reef_window_t *window, uint32_t epoch);
reef_habitat_t reef_window_next_habitat(reef_window_t *window, uint32_t epoch);
bool reef_window_select_habitat(reef_window_t *window, uint32_t epoch);
void reef_window_close(reef_window_t *window, int64_t now_ms, uint32_t epoch);
uint16_t reef_game_minute(unsigned local_minutes);
reef_mask_t reef_habitat_species(unsigned habitat);
typedef struct { uint8_t foreground, shadows; } reef_encounter_plan_t;
reef_encounter_plan_t reef_plan_encounters(reef_habitat_t habitat, uint32_t random);
enum { REEF_MAX_EMPTY_MS = 15000, REEF_MAX_QUIET_MS = 8000, REEF_MAX_EDGE_MS = 3000,
       REEF_EDGE_INSET = 8 };
unsigned reef_quiet_ms(reef_habitat_t habitat, uint32_t random);
uint8_t reef_draw_species(reef_rotation_t *rotation, reef_mask_t pool, reef_mask_t eligible,
                          reef_mask_t discovered, reef_mask_t large, unsigned minute, uint32_t random);
uint8_t reef_draw_silhouette(reef_rotation_t *rotation, reef_mask_t pool, reef_mask_t eligible,
                             reef_mask_t large, unsigned minute, uint32_t random);
unsigned reef_catalogue_start(unsigned start, unsigned selected);
unsigned reef_catalogue_next_start(unsigned start);
unsigned reef_catalogue_adjacent(unsigned species, int direction);
unsigned reef_catalogue_id(unsigned index);
unsigned reef_catalogue_index(unsigned species);
unsigned reef_seen_count(reef_mask_t mask);

enum { REEF_W = 240, REEF_WATER_TOP = 34, REEF_WATER_BOTTOM = 272,
       REEF_CENTER_X = REEF_W / 2, REEF_CENTER_Y = 151,
       REEF_FAR = 256, REEF_MAX_GROUP = 16 };

typedef struct {
    uint16_t travel;
    uint8_t speed, sway, waves;
    bool turn, leftward, home;
} reef_swim_t;

typedef struct {
    uint32_t entry_ms, exit_ms, total_ms;
    uint16_t entry_progress, exit_progress;
} reef_travel_t;

typedef struct {
    int x, y;
    bool leftward;
} reef_position_t;

typedef struct {
    int dx, dy;
    unsigned size, frame_rate;
} reef_member_t;

typedef struct { int x, y, zoom; } reef_camera_t;

typedef enum { REEF_SOLO, REEF_HOME, REEF_SCHOOL, REEF_PATCH, REEF_DRIFT, REEF_CALF } reef_group_t;
bool reef_species_bubbles(unsigned species);
unsigned reef_bubble_diameter(unsigned creature_width);
reef_group_t reef_group_mode(unsigned species);
unsigned reef_group_count(unsigned species, unsigned minute, uint32_t random);
reef_swim_t reef_swim(unsigned species, uint32_t seed, unsigned travel);
reef_position_t reef_swim_position(reef_swim_t swim, unsigned progress, int height);
reef_travel_t reef_travel(reef_swim_t swim, unsigned natural_ms);
unsigned reef_travel_progress(reef_travel_t travel, unsigned age_ms);
typedef enum { REEF_WATER_COLUMN, REEF_SURFACE_BAND, REEF_BOTTOM_BAND } reef_layer_t;
reef_member_t reef_group_member(unsigned species, reef_layer_t layer, unsigned member, uint32_t seed, unsigned age_ms);
int reef_near_zoom(int width, int height);
reef_camera_t reef_camera_blend(reef_camera_t from, reef_camera_t to, unsigned progress);
reef_camera_t reef_camera_fit(reef_camera_t camera);
reef_position_t reef_project(reef_camera_t camera, reef_position_t position, unsigned depth);
uint8_t reef_deep_reveal(uint8_t previous, bool focused, int zoom, int near_zoom, unsigned elapsed_ms);
