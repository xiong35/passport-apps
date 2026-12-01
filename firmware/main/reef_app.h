#pragma once

#include "bsp_button.h"
#include <stdbool.h>
#include <stdint.h>

bool reef_app_open(int64_t now_ms);
void reef_app_leave(int64_t now_ms);
void reef_app_sleep(int64_t now_ms);
void reef_app_wake(int64_t now_ms);
void reef_app_battery(int soc);
void reef_app_tick(int64_t now_ms);
bool reef_app_key(bsp_btn_t button, bsp_btn_ev_t event, int64_t now_ms);
