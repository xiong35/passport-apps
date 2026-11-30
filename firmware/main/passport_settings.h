#pragma once

#include "bsp_button.h"
#include <stdbool.h>
#include <stdint.h>

bool passport_settings_open(void);
bool passport_settings_key(bsp_btn_t button, bsp_btn_ev_t event);
void passport_settings_tick(int64_t now_ms);
bool passport_settings_can_blank(void);
