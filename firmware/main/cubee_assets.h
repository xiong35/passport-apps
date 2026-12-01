#pragma once
#include "lvgl.h"

typedef struct {
    const lv_image_dsc_t *image;
    uint8_t x, y;
} cubee_image_t;

extern const cubee_image_t cubee_bodies[3];
extern const cubee_image_t cubee_eyes[7][3];

/* The eye object is a child of the cropped body, so both share visibility and alignment. */
static inline void cubee_set_face(lv_obj_t *body, lv_obj_t *eyes, unsigned face, unsigned pose) {
    const cubee_image_t *base = &cubee_bodies[pose];
    const cubee_image_t *tile = &cubee_eyes[face][pose];
    lv_image_set_src(body, base->image);
    if (tile->image) {
        lv_image_set_src(eyes, tile->image);
        lv_obj_set_pos(eyes, tile->x - base->x, tile->y - base->y);
        lv_obj_remove_flag(eyes, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(eyes, LV_OBJ_FLAG_HIDDEN);
    }
}
