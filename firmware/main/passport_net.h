#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PASSPORT_TIME_MIN INT64_C(1700000000)
#define PASSPORT_TIME_MAX INT64_C(4102444800)

typedef struct {
    char ssid[33], password[65];
} passport_wifi_t;

esp_err_t passport_wifi_load(passport_wifi_t *wifi);
esp_err_t passport_wifi_save(const passport_wifi_t *wifi);
esp_err_t passport_net_init(void);
esp_err_t passport_net_connect(void);
void passport_net_stop(void);
/* Probe the Ark HTTPS endpoint after connecting; no credentials or inference. */
esp_err_t passport_net_probe(int *http_status);
bool passport_clock_valid(void);
esp_err_t passport_clock_sync(void);
esp_err_t passport_clock_set(int64_t epoch);

esp_err_t passport_portal_start(char *info, size_t capacity);
void passport_portal_stop(void);
unsigned passport_portal_revision(void);
