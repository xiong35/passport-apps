#pragma once

#include "lvgl.h"
#include "reef_core.h"

typedef struct {
    const char *name;
    const char *introduction;
    const lv_image_dsc_t *frames;
    const lv_image_dsc_t *mirrored;
    const lv_image_dsc_t *silhouette;
    uint16_t duration[6];
    uint8_t scale;
    bool bottom;
    struct { uint8_t x,y,w,h; } thumb;
    const lv_image_dsc_t *dimmed;
    const lv_image_dsc_t *dimmed_mirrored;
    const char *size_display;
} reef_species_asset_t;

extern const reef_species_asset_t reef_species[REEF_SPECIES];
extern const lv_image_dsc_t reef_backgrounds[REEF_HABITATS];
typedef struct {
    lv_image_dsc_t image;
    uint16_t x, y;
} reef_light_asset_t;

extern const reef_light_asset_t reef_lights[2];
