#include "chat_core.h"
#include "cJSON.h"
#include <string.h>

static bool is(const cJSON *obj, const char *key, const char *value) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(obj, key);
    return cJSON_IsString(item) && strcmp(item->valuestring, value) == 0;
}
bool chat_parse_response(const char *json, char answer[CHAT_TEXT_CAP], char id[CHAT_ID_CAP]) {
    answer[0] = 0; id[0] = 0;
    const char *end = NULL;
    cJSON *root = cJSON_ParseWithOpts(json, &end, true);
    bool ok = false;
    if (!root || !is(root, "status", "completed")) goto done;
    const cJSON *rid = cJSON_GetObjectItemCaseSensitive(root, "id");
    if (!cJSON_IsString(rid) || !chat_identifier(rid->valuestring, CHAT_ID_CAP, false)) goto done;
    const cJSON *outputs = cJSON_GetObjectItemCaseSensitive(root, "output");
    if (!cJSON_IsArray(outputs)) goto done;
    cJSON *item, *part; size_t len = 0;
    cJSON_ArrayForEach(item, outputs) {
        if (!is(item, "type", "message")) continue;
        cJSON *content = cJSON_GetObjectItemCaseSensitive(item, "content");
        cJSON_ArrayForEach(part, content) {
            if (!is(part, "type", "output_text")) continue;
            cJSON *text = cJSON_GetObjectItemCaseSensitive(part, "text");
            if (!cJSON_IsString(text) || !chat_utf8_valid(text->valuestring)) goto done;
            size_t n = strlen(text->valuestring);
            if (!n) continue;
            if (len + n + (len ? 1 : 0) >= CHAT_TEXT_CAP) goto done;
            if (len) answer[len++] = '\n';
            memcpy(answer + len, text->valuestring, n + 1); len += n;
        }
    }
    if (!len) goto done;
    strcpy(id, rid->valuestring); ok = true;
done:
    cJSON_Delete(root);
    if (!ok) { answer[0] = 0; id[0] = 0; }
    return ok;
}

/* Model output is untrusted. Unsupported expressions safely become neutral. */
bool chat_decode_reply(char text[CHAT_TEXT_CAP], uint8_t *expression) {
    *expression = CHAT_NEUTRAL;
    if (!*text || !chat_utf8_valid(text)) return false;
    const char *first = text; while (*first == ' ' || *first == '\n' || *first == '\r' || *first == '\t') first++;
    if (!*first) return false;
    /* Plain-text compatibility with existing models; never display malformed JSON/code fences. */
    if (*first != '{') return *first != '[' && strncmp(first, "```", 3) != 0;
    cJSON *obj = cJSON_ParseWithOpts(first, NULL, true);
    cJSON *value = cJSON_GetObjectItemCaseSensitive(obj, "text");
    cJSON *face = cJSON_GetObjectItemCaseSensitive(obj, "expression");
    bool ok = cJSON_IsObject(obj) && cJSON_IsString(value) && *value->valuestring &&
        strlen(value->valuestring) < CHAT_TEXT_CAP && chat_utf8_valid(value->valuestring);
    if (ok) {
        *expression = chat_expression_parse(cJSON_IsString(face) ? face->valuestring : NULL);
        strcpy(text, value->valuestring);
    }
    cJSON_Delete(obj); return ok;
}
