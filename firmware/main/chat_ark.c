#include "chat_ark.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include "mbedtls/base64.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REPLY_LIMIT 16384
static bool send_all(esp_http_client_handle_t h, const char *p, size_t len, int64_t deadline) {
    while (len) {
        if (esp_timer_get_time() > deadline) return false;
        int n = esp_http_client_write(h, p, len);
        if (n <= 0) return false;
        p += n; len -= n;
    }
    return true;
}
static esp_err_t request(const chat_config_t *cfg, const char *previous,
                      const esp_partition_t *audio, size_t pcm_bytes, uint32_t seed, chat_occasion_t occasion,
                      char answer[CHAT_TEXT_CAP], char id[CHAT_ID_CAP], char error[160]) {
    esp_err_t result = ESP_FAIL;
    answer[0] = id[0] = 0;
    snprintf(error, 160, "刚才连接断了，可以再问一次。");
    if (!chat_config_valid(cfg) || (audio && (!pcm_bytes || pcm_bytes > CHAT_MAX_PCM))) return ESP_ERR_INVALID_ARG;
    char head[2048], auth[CHAT_KEY_CAP + 8];
    int head_len = audio ? chat_request_head(head, sizeof(head), cfg->model, previous) :
        chat_thought_request(head, sizeof(head), cfg->model, seed, occasion);
    if (head_len < 0) return ESP_ERR_INVALID_ARG;
    snprintf(auth, sizeof(auth), "Bearer %s", cfg->api_key);
    esp_http_client_config_t hc = {
        .url = "https://ark.cn-beijing.volces.com/api/v3/responses",
        .method = HTTP_METHOD_POST, .timeout_ms = 60000,
        .crt_bundle_attach = esp_crt_bundle_attach, .disable_auto_redirect = true,
        .buffer_size = 2048, .buffer_size_tx = 1024,
    };
    esp_http_client_handle_t h = esp_http_client_init(&hc);
    if (!h) return ESP_ERR_NO_MEM;
    char *reply = NULL;
    if (esp_http_client_set_header(h, "Authorization", auth) != ESP_OK ||
        esp_http_client_set_header(h, "Content-Type", "application/json") != ESP_OK) goto done;
    memset(auth, 0, sizeof(auth));
    size_t bytes = pcm_bytes + 44;
    int content_len = audio ? head_len + chat_base64_length(bytes) + strlen(CHAT_REQUEST_TAIL) : head_len;
    int64_t deadline = esp_timer_get_time() + 120000000;
    if (esp_http_client_open(h, content_len) != ESP_OK || !send_all(h, head, head_len, deadline)) goto done;
    if (audio) {
    uint8_t wav[44], raw[768]; unsigned char encoded[1025];
    chat_wav_header(wav, pcm_bytes);
    for (size_t pos = 0; pos < bytes;) {
        size_t n = bytes - pos < sizeof(raw) ? bytes - pos : sizeof(raw);
        size_t header_n = pos < 44 ? 44 - pos : 0;
        if (header_n > n) header_n = n;
        if (header_n) memcpy(raw, wav + pos, header_n);
        if (n > header_n && esp_partition_read(audio, pos + header_n - 44, raw + header_n, n - header_n) != ESP_OK) goto done;
        size_t len = 0;
        if (mbedtls_base64_encode(encoded, sizeof(encoded), &len, raw, n) ||
            !send_all(h, (char *)encoded, len, deadline)) goto done;
        pos += n;
    }
    if (!send_all(h, CHAT_REQUEST_TAIL, strlen(CHAT_REQUEST_TAIL), deadline)) goto done;
    }
    int64_t advertised = esp_http_client_fetch_headers(h);
    if (advertised < 0) goto done;
    int status = esp_http_client_get_status_code(h);
    if (status != 200) {
        snprintf(error, 160, status == 401 || status == 403 ? "方舟暂时连不上，请在设备设置里检查 Key 和模型权限。" :
                 status == 429 ? "方舟额度不足或请求太多，过会儿再试试。" :
                 status == 400 || status == 404 ? "这段对话可能过期了，可以开个新对话，或检查模型设置。" :
                 "方舟这会儿没回应，过会儿再试试。");
        goto done;
    }
    if (advertised > REPLY_LIMIT) { snprintf(error, 160, "这次回答有点长，可以换个问法。"); goto done; }
    reply = malloc(REPLY_LIMIT + 1);
    if (!reply) { result = ESP_ERR_NO_MEM; goto done; }
    size_t got = 0;
    while (got < REPLY_LIMIT && esp_timer_get_time() <= deadline) {
        int n = esp_http_client_read(h, reply + got, REPLY_LIMIT - got);
        if (n < 0) goto done;
        if (!n) break;
        got += n;
    }
    reply[got] = 0;
    if (!esp_http_client_is_complete_data_received(h)) goto done;
    /* Release TLS before allocating the JSON tree. */
    esp_http_client_cleanup(h); h = NULL;
    if (!chat_parse_response(reply, answer, id)) {
        snprintf(error, 160, "这次没接好回答，原来的对话还在。可以再问一次。"); goto done;
    }
    result = ESP_OK;
done:
    if (h) esp_http_client_cleanup(h);
    free(reply); memset(auth, 0, sizeof(auth));
    return result;
}

esp_err_t chat_ark_ask(const chat_config_t *cfg, const char *previous, const esp_partition_t *audio, size_t pcm_bytes,
                      char answer[CHAT_TEXT_CAP], char id[CHAT_ID_CAP], char error[160]) {
    if (!audio) return ESP_ERR_INVALID_ARG;
    return request(cfg, previous, audio, pcm_bytes, 0, CHAT_OCCASION_NONE, answer, id, error);
}
esp_err_t chat_ark_think(const chat_config_t *cfg, uint32_t seed, chat_occasion_t occasion,
                         char answer[CHAT_TEXT_CAP], char error[160]) {
    char ignored_id[CHAT_ID_CAP];
    return request(cfg, "", NULL, 0, seed, occasion, answer, ignored_id, error);
}
