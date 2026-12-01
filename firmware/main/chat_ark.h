#pragma once
#include "chat_core.h"
#include "esp_err.h"
#include "esp_partition.h"
esp_err_t chat_ark_ask(const chat_config_t *cfg, const char *previous,
                      const esp_partition_t *audio, size_t pcm_bytes,
                      char answer[CHAT_TEXT_CAP], char id[CHAT_ID_CAP], char error[160]);
/* Pure response validation, shared with host tests. */
bool chat_parse_response(const char *json, char answer[CHAT_TEXT_CAP], char id[CHAT_ID_CAP]);

esp_err_t chat_ark_think(const chat_config_t *cfg, uint32_t seed, chat_occasion_t occasion,
                         char answer[CHAT_TEXT_CAP], char error[160]);
