#include "chat_store.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <string.h>
#include <stdlib.h>
static nvs_handle_t s_nvs;
static bool s_open;

static esp_err_t open_storage(void) {
    /* Never erase existing NVS automatically on initialization/version errors. */
    esp_err_t e=nvs_flash_init();
    if(e!=ESP_OK || s_open) return e;
    e=nvs_open("passport_chat",NVS_READWRITE,&s_nvs);
    s_open=e==ESP_OK;
    return e;
}
static esp_err_t read_history(chat_history_t *h) {
    chat_history_init(h);
    size_t n = sizeof(*h);
    esp_err_t e = nvs_get_blob(s_nvs, "history_v2", h, &n);
    if (e == ESP_OK) return n == sizeof(*h) && chat_history_valid(h) ? ESP_OK : ESP_ERR_INVALID_STATE;
    if (e != ESP_ERR_NVS_NOT_FOUND) return e;
    chat_history_v1_t *old = malloc(sizeof(*old));
    if (!old) return ESP_ERR_NO_MEM;
    n = sizeof(*old); e = nvs_get_blob(s_nvs, "history_v1", old, &n);
    if (e == ESP_OK) {
        if (n != sizeof(*old) || !chat_history_migrate(h, old)) e = ESP_ERR_INVALID_STATE;
        else e = chat_store_history(h);
    } else if (e == ESP_ERR_NVS_NOT_FOUND) e = ESP_OK;
    free(old); return e;
}
static esp_err_t read_config(chat_config_t *c) {
    memset(c,0,sizeof(*c));
    size_t n=sizeof(*c);
    esp_err_t e=nvs_get_blob(s_nvs,"config_v1",c,&n);
    if(e==ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    return e==ESP_OK && n==sizeof(*c) && chat_config_valid(c)?ESP_OK:ESP_ERR_INVALID_STATE;
}

esp_err_t chat_store_open(chat_history_t *h, chat_config_t *c) {
    chat_history_init(h);
    memset(c,0,sizeof(*c));
    esp_err_t e=open_storage();
    if(e==ESP_OK) e=read_history(h);
    return e==ESP_OK?read_config(c):e;
}
esp_err_t chat_store_history(const chat_history_t *h) {
    if (!chat_history_valid(h)) return ESP_ERR_INVALID_ARG;
    esp_err_t e = nvs_set_blob(s_nvs, "history_v2", h, sizeof(*h));
    return e == ESP_OK ? nvs_commit(s_nvs) : e;
}
esp_err_t chat_store_config(const chat_config_t *c) {
    if (!chat_config_valid(c)) return ESP_ERR_INVALID_ARG;
    esp_err_t e=open_storage();
    if(e!=ESP_OK) return e;
    chat_config_t next=*c, previous={0};
    e=read_config(&previous);
    if(e!=ESP_OK && e!=ESP_ERR_INVALID_STATE) return e;
    if(e==ESP_OK && !strcmp(c->api_key,previous.api_key) && !strcmp(c->model,previous.model))
        return ESP_OK;
    /* Preserve old Wi-Fi bytes for the shared settings service's upgrade fallback. */
    if(previous.ssid[0]) {
        memcpy(next.ssid,previous.ssid,sizeof(next.ssid));
        memcpy(next.password,previous.password,sizeof(next.password));
    }
    /* Clear the old account/model chain durably BEFORE changing credentials.
       A power loss between these commits leaves either config with an empty chain. */
    chat_history_t *h = malloc(sizeof(*h));
    if (!h) return ESP_ERR_NO_MEM;
    e = read_history(h);
    if (e == ESP_OK) {
        h->previous_id[0] = 0;
        /* Keep throttle and reading records across model/key changes. */
        memset(&h->thought, 0, sizeof(h->thought));
        e = chat_store_history(h);
    }
    free(h);
    if (e != ESP_OK) return e;
    e = nvs_set_blob(s_nvs, "config_v1", &next, sizeof(next));
    return e == ESP_OK ? nvs_commit(s_nvs) : e;
}
