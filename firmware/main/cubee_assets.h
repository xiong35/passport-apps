#pragma once
#include "lvgl.h"

typedef struct {
    const lv_image_dsc_t *image;
    uint8_t x, y;
} cubee_image_t;

extern const cubee_image_t cubee_images[7][3];
