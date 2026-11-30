#include "chat_store.h"
#include "nvs.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static chat_history_t disk, pending;
static chat_history_v1_t legacy;
static bool has_legacy;
static chat_config_t config_disk, config_pending;
static bool has_history, has_config, staged_h, staged_c, fail_write, fail_commit, fail_init;
esp_err_t nvs_flash_init(void) { return fail_init ? ESP_FAIL : ESP_OK; }
esp_err_t nvs_open(const char *name, int mode, nvs_handle_t *h) { (void)name; (void)mode; *h = 1; return ESP_OK; }
esp_err_t nvs_get_blob(nvs_handle_t h, const char *key, void *out, size_t *n) {
    (void)h;
    if (!strcmp(key,"history_v1")) { if (!has_legacy) return ESP_ERR_NVS_NOT_FOUND; assert(*n>=sizeof(legacy)); memcpy(out,&legacy,sizeof(legacy)); *n=sizeof(legacy); return ESP_OK; }
    bool hist = !strcmp(key, "history_v2");
    if (hist ? !has_history : !has_config) return ESP_ERR_NVS_NOT_FOUND;
    size_t len = hist ? sizeof(disk) : sizeof(config_disk);
    if (*n < len) return ESP_FAIL;
    memcpy(out, hist ? (void *)&disk : (void *)&config_disk, len); *n = len; return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h, const char *key, const void *data, size_t n) {
    (void)h;
    if (fail_write) return ESP_FAIL;
    if (!strcmp(key, "history_v2")) { assert(n == sizeof(pending)); memcpy(&pending, data, n); staged_h = true; }
    else { assert(n == sizeof(config_pending)); memcpy(&config_pending, data, n); staged_c = true; }
    return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t h) {
    (void)h; if (fail_commit) return ESP_FAIL;
    if (staged_h) { disk = pending; has_history = true; staged_h = false; }
    if (staged_c) { config_disk = config_pending; has_config = true; staged_c = false; }
    return ESP_OK;
}
static void power_cycle(void) { staged_h = staged_c = false; }
int main(void) {
    chat_history_t h, loaded; chat_config_t cfg;
    assert(chat_store_open(&h, &cfg) == ESP_OK && !h.count && !cfg.ssid[0]);
    for (int i = 0; i < 11; i++) {
        char text[80], id[80]; snprintf(text, sizeof(text), "保存回答 %d", i); snprintf(id, sizeof(id), "resp_%d", i);
        assert(chat_history_append(&h, text, id, i)); assert(chat_store_history(&h) == ESP_OK);
    }
    power_cycle(); assert(chat_store_open(&loaded, &cfg) == ESP_OK);
    assert(loaded.count == 10 && !strcmp(loaded.answers[0].text, "保存回答 1"));
    assert(!strcmp(loaded.previous_id, "resp_10"));
    assert(chat_history_append(&h, "不该持久化", "resp_lost", 12));
    fail_write = true; assert(chat_store_history(&h) != ESP_OK); fail_write = false;
    power_cycle(); assert(chat_store_open(&loaded, &cfg) == ESP_OK && !strcmp(loaded.previous_id, "resp_10"));
    fail_commit = true; assert(chat_store_history(&h) != ESP_OK); fail_commit = false;
    power_cycle(); assert(chat_store_open(&loaded, &cfg) == ESP_OK && !strcmp(loaded.previous_id, "resp_10"));
    strcpy(cfg.ssid, "TestWifi"); strcpy(cfg.password, "test-only");
    strcpy(cfg.api_key, "test-only-not-a-real-key"); strcpy(cfg.model, CHAT_DEFAULT_MODEL);
    assert(chat_store_config(&cfg) == ESP_OK);
    power_cycle(); assert(chat_store_open(&loaded, &cfg) == ESP_OK && !*loaded.previous_id);
    assert(loaded.count == 10 && !strcmp(loaded.answers[9].text, "保存回答 10"));
    h = loaded; h.thought_attempt_at=1800000000;
    assert(chat_thought_save(&h,"云也想放假。",1800000000,CHAT_SLEEPY,1));
    assert(chat_store_history(&h)==ESP_OK); power_cycle(); assert(chat_store_open(&loaded,&cfg)==ESP_OK);
    assert(loaded.thought_attempt_at==1800000000 && loaded.thought.expression==CHAT_SLEEPY && loaded.last_pose==h.last_pose);
    has_history=false; has_legacy=true; legacy.version=1; legacy.count=1;
    strcpy(legacy.previous_id,"resp_legacy"); strcpy(legacy.answers[0].text,"迁移之前。");
    fail_commit=true; assert(chat_store_open(&loaded,&cfg)!=ESP_OK); fail_commit=false; power_cycle();
    assert(has_legacy && !has_history); assert(chat_store_open(&loaded,&cfg)==ESP_OK);
    assert(loaded.version==2 && loaded.count==1 && !strcmp(loaded.previous_id,"resp_legacy"));
    /* Re-saving identical Ark settings keeps the cloud chain. */
    assert(chat_store_config(&cfg)==ESP_OK);
    power_cycle();
    assert(chat_store_open(&loaded,&cfg)==ESP_OK && !strcmp(loaded.previous_id,"resp_legacy"));
    /* An Ark-only update preserves the original Wi-Fi bytes for firmware migration. */
    chat_config_t new_ark={.api_key="test-second-key",.model=CHAT_DEFAULT_MODEL};
    assert(chat_store_config(&new_ark)==ESP_OK);
    power_cycle();
    assert(chat_store_open(&loaded,&cfg)==ESP_OK && !*loaded.previous_id);
    assert(!strcmp(cfg.api_key,new_ark.api_key) && !strcmp(cfg.ssid,"TestWifi") && !strcmp(cfg.password,"test-only"));
    fail_init = true; assert(chat_store_open(&loaded, &cfg) != ESP_OK); fail_init = false;
    assert(disk.count == 1); /* Failed initialization must never erase NVS. */
    disk.count = 900; assert(chat_store_open(&loaded, &cfg) != ESP_OK);
    puts("Chat storage: PASS (NVS reload/FIFO, failed write/commit, config chain reset, corruption/init errors)");
}
