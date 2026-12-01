#pragma once

#include "lvgl.h"
#include "reef_core.h"

typedef struct {
    lv_image_dsc_t image;
    uint8_t x, y, canvas_w, canvas_h;
} reef_frame_t;

/* Keep the scale pivot at the old canvas origin even for fractional zoom. */
static inline void reef_frame_source(lv_obj_t *obj, const reef_frame_t *frame) {
    if (lv_image_get_src(obj) == &frame->image) return;
    lv_image_set_src(obj, &frame->image);
    lv_image_set_pivot(obj, -(int)frame->x, -(int)frame->y);
}

typedef struct {
    const char *name;
    const char *introduction;
    const reef_frame_t *frames;
    const reef_frame_t *mirrored;
    const reef_frame_t *silhouette;
    uint16_t duration[6];
    uint8_t scale;
    bool bottom;
    struct { uint8_t x,y,w,h; } thumb;
    const reef_frame_t *dimmed;
    const reef_frame_t *dimmed_mirrored;
    const char *size_display;
} reef_species_asset_t;

extern const reef_species_asset_t reef_species[REEF_SPECIES];
extern const lv_image_dsc_t reef_backgrounds[REEF_HABITATS];
typedef struct {
    lv_image_dsc_t image;
    uint16_t x, y;
} reef_light_asset_t;

extern const reef_light_asset_t reef_lights[2];
