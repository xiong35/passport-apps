#pragma once
#include "chat_core.h"
#include "esp_err.h"
esp_err_t chat_store_open(chat_history_t *h, chat_config_t *c);
esp_err_t chat_store_history(const chat_history_t *h);
esp_err_t chat_store_config(const chat_config_t *c);
