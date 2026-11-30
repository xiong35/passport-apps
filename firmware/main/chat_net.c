#include "chat_net.h"
#include "chat_store.h"
#include "cJSON.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CONNECTED BIT0
#define FAILED BIT1
static EventGroupHandle_t s_events;
static bool s_wifi;
static httpd_handle_t s_server;
static atomic_bool s_saved;
static char s_token[33];
static void event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg; (void)data;
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) xEventGroupSetBits(s_events, CONNECTED);
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) xEventGroupSetBits(s_events, FAILED);
}
esp_err_t chat_net_init(void) {
    s_events = xEventGroupCreate();
    if (!s_events) return ESP_ERR_NO_MEM;
    esp_err_t e = esp_netif_init(); if (e != ESP_OK) return e;
    e = esp_event_loop_create_default(); if (e != ESP_OK) return e;
    if (!esp_netif_create_default_wifi_sta() || !esp_netif_create_default_wifi_ap()) return ESP_ERR_NO_MEM;
    e = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, event, NULL);
    return e == ESP_OK ? esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event, NULL) : e;
}
static esp_err_t wifi_init(void) {
    if (s_wifi) return ESP_OK;
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t e = esp_wifi_init(&cfg);
    if (e == ESP_OK) { s_wifi = true; e = esp_wifi_set_storage(WIFI_STORAGE_RAM); }
    return e;
}
void chat_net_stop(void) {
    if (!s_wifi) return;
    esp_wifi_stop(); esp_wifi_deinit(); s_wifi = false;
}
esp_err_t chat_net_connect(const chat_config_t *config) {
    if (!chat_config_valid(config)) return ESP_ERR_INVALID_ARG;
    esp_err_t e = wifi_init(); if (e != ESP_OK) return e;
    wifi_config_t cfg = {0};
    memcpy(cfg.sta.ssid, config->ssid, strlen(config->ssid));
    memcpy(cfg.sta.password, config->password, strlen(config->password));
    cfg.sta.pmf_cfg.capable = true;
    xEventGroupClearBits(s_events, CONNECTED | FAILED);
    if ((e = esp_wifi_set_mode(WIFI_MODE_STA)) != ESP_OK ||
        (e = esp_wifi_set_config(WIFI_IF_STA, &cfg)) != ESP_OK ||
        (e = esp_wifi_start()) != ESP_OK || (e = esp_wifi_connect()) != ESP_OK) return e;
    EventBits_t bits = xEventGroupWaitBits(s_events, CONNECTED | FAILED, pdTRUE, pdFALSE, pdMS_TO_TICKS(20000));
    if (!(bits & CONNECTED)) return ESP_ERR_TIMEOUT;
    time_t now = time(NULL);
    if (now < 1700000000) {
        esp_sntp_config_t sntp = ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(2, ESP_SNTP_SERVER_LIST("ntp.aliyun.com", "pool.ntp.org"));
        e = esp_netif_sntp_init(&sntp);
        if (e != ESP_OK) return e;
        e = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(20000));
        esp_netif_sntp_deinit();
        if (e != ESP_OK) return e;
    }
    return ESP_OK;
}
static esp_err_t page(httpd_req_t *r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    httpd_resp_set_hdr(r, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(r, "Content-Security-Policy", "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'self'");
    const char *start = "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Passport 连接设置</title><style>body{color:#eaf2fa;background:#10151e;font:16px system-ui;max-width:480px;margin:40px auto;padding:24px}input,button{box-sizing:border-box;width:100%;padding:14px;margin:8px 0 20px;background:#1c2635;color:inherit;border:1px solid #40536b;border-radius:12px}button{background:#415bd7}small{color:#aebbcf}label{display:block}</style><h1>连接你的方舟</h1><p>填写 2.4 GHz Wi-Fi 和方舟 API Key。</p><form id=f><label>Wi-Fi 名称<input id=ssid maxlength=32 required></label><label>Wi-Fi 密码<input id=password type=password maxlength=63 autocomplete=off></label><label>方舟 API Key<input id=api_key type=password maxlength=512 required autocomplete=off></label><label>模型 ID<input id=model maxlength=160 value='";
    esp_err_t e = httpd_resp_send_chunk(r, start, HTTPD_RESP_USE_STRLEN);
    if (e != ESP_OK) return e;
    httpd_resp_send_chunk(r, CHAT_DEFAULT_MODEL, HTTPD_RESP_USE_STRLEN);
    httpd_resp_send_chunk(r, "' required></label><button>保存并重启</button></form><p id=msg></p><small>设置保存在这台设备的 Flash 中。热点连接使用 WPA2，设置页为本地 HTTP。保存后热点关闭。切换模型或 Key 会开始新对话，保留阅读记录。</small><script>const token='", HTTPD_RESP_USE_STRLEN);
    httpd_resp_send_chunk(r, s_token, HTTPD_RESP_USE_STRLEN);
    httpd_resp_send_chunk(r, "';document.querySelector('form').onsubmit=async e=>{e.preventDefault();const b=e.target.querySelector('button');b.disabled=true;const data={token};for(const k of ['ssid','password','api_key','model'])data[k]=document.getElementById(k).value;try{const r=await fetch('/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});document.getElementById('msg').textContent=await r.text();if(!r.ok)b.disabled=false}catch{document.getElementById('msg').textContent='连接中断，请查看设备是否已重启。';b.disabled=false}};</script>", HTTPD_RESP_USE_STRLEN);
    return httpd_resp_send_chunk(r, NULL, 0);
}
static bool copy_field(cJSON *obj, const char *name, char *out, size_t cap) {
    cJSON *v = cJSON_GetObjectItemCaseSensitive(obj, name);
    if (!cJSON_IsString(v) || strlen(v->valuestring) >= cap) return false;
    strcpy(out, v->valuestring); return true;
}
static esp_err_t save(httpd_req_t *r) {
    httpd_resp_set_type(r, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    if (atomic_load(&s_saved)) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Already saved");
    if (r->content_len <= 0 || r->content_len > 1400) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Invalid size");
    char *body = calloc(1, r->content_len + 1);
    chat_config_t *cfg = calloc(1, sizeof(*cfg));
    if (!body || !cfg) { free(body); free(cfg); return httpd_resp_send_err(r, HTTPD_500_INTERNAL_SERVER_ERROR, "No memory"); }
    int pos = 0;
    while (pos < r->content_len) {
        int n = httpd_req_recv(r, body + pos, r->content_len - pos);
        if (n <= 0) { free(body); free(cfg); return ESP_FAIL; }
        pos += n;
    }
    cJSON *obj = cJSON_Parse(body);
    memset(body, 0, r->content_len); free(body);
    cJSON *token = cJSON_GetObjectItemCaseSensitive(obj, "token");
    bool valid = cJSON_IsString(token) && strcmp(token->valuestring, s_token) == 0 &&
        copy_field(obj, "ssid", cfg->ssid, sizeof(cfg->ssid)) &&
        copy_field(obj, "password", cfg->password, sizeof(cfg->password)) &&
        copy_field(obj, "api_key", cfg->api_key, sizeof(cfg->api_key)) &&
        copy_field(obj, "model", cfg->model, sizeof(cfg->model)) && chat_config_valid(cfg);
    esp_err_t e = valid ? chat_store_config(cfg) : ESP_ERR_INVALID_ARG;
    cJSON_Delete(obj); memset(cfg, 0, sizeof(*cfg)); free(cfg);
    if (e != ESP_OK) {
        httpd_resp_set_status(r, "400 Bad Request");
        return httpd_resp_sendstr(r, "未保存。检查输入：Wi-Fi 名称最多32字节，密码留空或8至63字节；或设备存储不可写。");
    }
    e = httpd_resp_sendstr(r, "已保存，设备即将重启。请切回日常 Wi-Fi。");
    atomic_store(&s_saved, true);
    return e;
}
esp_err_t chat_setup_start(char *info, size_t cap) {
    chat_net_stop(); atomic_store(&s_saved, false);
    esp_err_t e = wifi_init(); if (e != ESP_OK) return e;
    wifi_config_t cfg = {0};
    char password[13], ssid[32];
    snprintf(ssid, sizeof(ssid), "Passport-%04X", (unsigned)(esp_random() & 0xffff));
    snprintf(password, sizeof(password), "%08X%04X", (unsigned)esp_random(), (unsigned)(esp_random() & 0xffff));
    snprintf(s_token, sizeof(s_token), "%08X%08X%08X%08X", (unsigned)esp_random(), (unsigned)esp_random(), (unsigned)esp_random(), (unsigned)esp_random());
    strcpy((char *)cfg.ap.ssid, ssid); strcpy((char *)cfg.ap.password, password);
    cfg.ap.ssid_len = strlen(ssid); cfg.ap.channel = 1; cfg.ap.max_connection = 1;
    cfg.ap.authmode = WIFI_AUTH_WPA2_PSK;
    if ((e = esp_wifi_set_mode(WIFI_MODE_AP)) != ESP_OK ||
        (e = esp_wifi_set_config(WIFI_IF_AP, &cfg)) != ESP_OK || (e = esp_wifi_start()) != ESP_OK) { chat_net_stop(); return e; }
    httpd_config_t hc = HTTPD_DEFAULT_CONFIG(); hc.max_uri_handlers = 2; hc.stack_size = 6144;
    if ((e = httpd_start(&s_server, &hc)) != ESP_OK) { chat_net_stop(); return e; }
    httpd_uri_t get = {.uri="/", .method=HTTP_GET, .handler=page};
    httpd_uri_t post = {.uri="/save", .method=HTTP_POST, .handler=save};
    if ((e = httpd_register_uri_handler(s_server, &get)) != ESP_OK ||
        (e = httpd_register_uri_handler(s_server, &post)) != ESP_OK) { chat_setup_stop(); return e; }
    snprintf(info, cap, "手机连接热点\n%s\n\n热点密码\n%s\n\n浏览器打开\nhttp://192.168.4.1\n\n填入 Wi-Fi 与方舟 Key。", ssid, password);
    return ESP_OK;
}
void chat_setup_stop(void) { if (s_server) { httpd_stop(s_server); s_server = NULL; } chat_net_stop(); }
bool chat_setup_saved(void) { return atomic_load(&s_saved); }
