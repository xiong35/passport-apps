#pragma once

#include "bsp_button.h"
#include <stdbool.h>
#include <stdint.h>

bool chat_app_open(void);
void chat_app_leave(void);
void chat_app_capture(bsp_btn_t button, bsp_btn_ev_t event);
bool chat_app_key(bsp_btn_t button, bsp_btn_ev_t event, int64_t now_us);
bool chat_app_can_blank(void);
void chat_app_tick(int64_t now_us, bool blank, int battery);
