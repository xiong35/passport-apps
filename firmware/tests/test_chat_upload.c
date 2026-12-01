#include "chat_ark.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "mbedtls/base64.h"
#include "cJSON.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct mock_client { size_t sent, expected, received; } client;
static char *wire;
static int http_status = 200, fail_after = -1, cleaned;
static const char *response = "{\"status\":\"completed\",\"id\":\"resp_new\",\"output\":[{\"type\":\"message\",\"content\":[{\"type\":\"output_text\",\"text\":\"中文回答\"}]}]}";
int64_t esp_timer_get_time(void) { return 1000; }
esp_err_t esp_crt_bundle_attach(void *p) { (void)p; return ESP_OK; }
esp_err_t esp_partition_read(const esp_partition_t *p, size_t offset, void *out, size_t len) {
    assert(offset + len <= p->size); memcpy(out, p->data + offset, len); return ESP_OK;
}
esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t *cfg) {
    assert(!strcmp(cfg->url, "https://ark.cn-beijing.volces.com/api/v3/responses"));
    assert(cfg->crt_bundle_attach == esp_crt_bundle_attach && cfg->disable_auto_redirect);
    memset(&client, 0, sizeof(client)); cleaned = 0; return &client;
}
esp_err_t esp_http_client_set_header(esp_http_client_handle_t h, const char *key, const char *value) {
    (void)h;
    if (!strcmp(key, "Authorization")) assert(!strcmp(value, "Bearer test-key"));
    return ESP_OK;
}
esp_err_t esp_http_client_open(esp_http_client_handle_t h, int len) {
    h->expected = len; free(wire); wire = calloc(1, len + 1); assert(wire); return ESP_OK;
}
int esp_http_client_write(esp_http_client_handle_t h, const char *p, int len) {
    if (fail_after >= 0 && h->sent >= (size_t)fail_after) return -1;
    int n = len > 7 ? 7 : len; assert(h->sent + n <= h->expected);
    memcpy(wire + h->sent, p, n); h->sent += n; return n;
}
int64_t esp_http_client_fetch_headers(esp_http_client_handle_t h) { assert(h->sent == h->expected); return strlen(response); }
int esp_http_client_get_status_code(esp_http_client_handle_t h) { (void)h; return http_status; }
int esp_http_client_read(esp_http_client_handle_t h, char *out, int len) {
    size_t n = strlen(response) - h->received; if (n > 13) n = 13; if (n > (size_t)len) n = len;
    memcpy(out, response + h->received, n); h->received += n; return n;
}
bool esp_http_client_is_complete_data_received(esp_http_client_handle_t h) { return h->received == strlen(response); }
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t h) { (void)h; cleaned++; return ESP_OK; }
int main(void) {
    assert(CHAT_MAX_PCM == 640000u);
    chat_config_t cfg = {.ssid="wifi", .api_key="test-key", .model=CHAT_DEFAULT_MODEL};
    unsigned char *pcm = malloc(CHAT_MAX_PCM); assert(pcm);
    for (size_t i = 0; i < CHAT_MAX_PCM; i++) pcm[i] = i % 251;
    const size_t sizes[] = {6400, 7680, 8000, CHAT_MAX_PCM};
    for (size_t i = 0; i < sizeof(sizes)/sizeof(*sizes); i++) {
        esp_partition_t p = {.data=pcm, .size=sizes[i]};
        char answer[CHAT_TEXT_CAP], id[CHAT_ID_CAP], error[160];
        assert(chat_ark_ask(&cfg, "resp_old", &p, p.size, answer, id, error) == ESP_OK && cleaned == 1);
        assert(!strcmp(answer,"中文回答") && !strcmp(id,"resp_new"));
        cJSON *root = cJSON_Parse(wire); assert(root);
        cJSON *input = cJSON_GetArrayItem(cJSON_GetObjectItem(root,"input"),0);
        cJSON *part = cJSON_GetArrayItem(cJSON_GetObjectItem(input,"content"),0);
        const char *audio = cJSON_GetObjectItem(part,"audio_url")->valuestring;
        assert(!strncmp(audio, "data:audio/wav;base64,", 22));
        audio += 22; size_t got = 0;
        unsigned char *wav = malloc(p.size + 44); assert(wav);
        assert(mbedtls_base64_decode(wav,p.size+44,&got,(const unsigned char *)audio,strlen(audio)) == 0);
        assert(got == p.size + 44 && !memcmp(wav + 44, pcm, p.size));
        assert(!memcmp(wav,"RIFF",4) && !memcmp(wav+8,"WAVE",4));
        assert(!strcmp(cJSON_GetObjectItem(root,"previous_response_id")->valuestring,"resp_old"));
        free(wav); cJSON_Delete(root);
    }
    esp_partition_t p = {.data=pcm,.size=6400}; char answer[CHAT_TEXT_CAP],id[CHAT_ID_CAP],error[160];
    fail_after = 800;
    assert(chat_ark_ask(&cfg,"resp_old",&p,p.size,answer,id,error) != ESP_OK && cleaned == 1 && !*id);
    fail_after = -1; http_status = 401;
    assert(chat_ark_ask(&cfg,"resp_old",&p,p.size,answer,id,error) != ESP_OK && cleaned == 1 && !*id);
    assert(!strstr(error,"test-key"));
    http_status=200;
    assert(chat_ark_think(&cfg,123,CHAT_OCCASION_BIRTHDAY,answer,error)==ESP_OK && cleaned==1);
    cJSON *thought = cJSON_Parse(wire); assert(thought);
    assert(cJSON_IsFalse(cJSON_GetObjectItem(thought,"store")));
    assert(!cJSON_GetObjectItem(thought,"previous_response_id"));
    assert(!strstr(wire,"input_audio") && strstr(wire,"input_text") && strstr(wire,"今天是收礼人的生日"));
    cJSON_Delete(thought);
    free(wire); free(pcm);
    puts("Chat upload: PASS (real Base64, 20s WAV byte match, short writes/reads, TLS policy, cleanup on failure)");
}
