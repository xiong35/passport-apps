#pragma once
#include "chat_core.h"
#include "esp_err.h"
esp_err_t chat_net_init(void);
esp_err_t chat_net_connect(const chat_config_t *config);
void chat_net_stop(void);
esp_err_t chat_setup_start(char *info, size_t cap);
void chat_setup_stop(void);
bool chat_setup_saved(void);
