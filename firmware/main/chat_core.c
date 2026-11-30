#include "chat_core.h"
#include <stdio.h>
#include <string.h>

bool chat_identifier(const char *s, size_t cap, bool dot) {
    size_t n = 0;
    if (!s || !*s) return false;
    for (; n < cap && s[n]; n++) {
        unsigned char c = (unsigned char)s[n];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' || (dot && c == '.'))) return false;
    }
    return n < cap;
}
bool chat_utf8_valid(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        uint32_t cp; unsigned n;
        if (*p < 0x80) { if (*p < 32 && *p != '\n' && *p != '\t' && *p != '\r') return false; p++; continue; }
        if (*p >= 0xc2 && *p <= 0xdf) { cp = *p & 31; n = 1; }
        else if (*p >= 0xe0 && *p <= 0xef) { cp = *p & 15; n = 2; }
        else if (*p >= 0xf0 && *p <= 0xf4) { cp = *p & 7; n = 3; }
        else return false;
        unsigned count = n; p++;
        while (n--) { if ((*p & 0xc0) != 0x80) return false; cp = (cp << 6) | (*p++ & 63); }
        if ((count == 2 && cp < 0x800) || (count == 3 && cp < 0x10000) ||
            (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff) return false;
    }
    return true;
}
static bool bounded(const char *s, size_t cap) { return memchr(s, 0, cap) != NULL; }
bool chat_config_valid(const chat_config_t *c) {
    if (!bounded(c->ssid, sizeof(c->ssid)) || !*c->ssid || !chat_utf8_valid(c->ssid) ||
        !bounded(c->password, sizeof(c->password)) || !bounded(c->api_key, sizeof(c->api_key)) ||
        !*c->api_key || !chat_identifier(c->model, sizeof(c->model), true)) return false;
    size_t n = strlen(c->password);
    if (n && (n < 8 || n > 63)) return false;
    for (const unsigned char *p = (const unsigned char *)c->api_key; *p; p++)
        if (*p < 0x21 || *p > 0x7e) return false;
    return true;
}
void chat_history_init(chat_history_t *h) { memset(h, 0, sizeof(*h)); h->version = 2; h->last_pose = 3; }
bool chat_history_valid(const chat_history_t *h) {
    if (h->version != 2 || h->count > CHAT_HISTORY_LIMIT || h->last_pose > 3 || h->thought_attempt_at < 0 || !bounded(h->previous_id, CHAT_ID_CAP) ||
        (*h->previous_id && !chat_identifier(h->previous_id, CHAT_ID_CAP, false))) return false;
    for (uint32_t i = 0; i < h->count; i++)
        if (!bounded(h->answers[i].text, CHAT_TEXT_CAP) || !*h->answers[i].text ||
            !chat_utf8_valid(h->answers[i].text) || h->answers[i].expression >= CHAT_EXPRESSION_COUNT || h->answers[i].pose > 2) return false;
    if (!bounded(h->thought.text, CHAT_THOUGHT_CAP) ||
        (h->thought.text[0] && (!chat_utf8_valid(h->thought.text) || h->thought.expression >= CHAT_EXPRESSION_COUNT || h->thought.pose > 2))) return false;
    return true;
}
bool chat_history_append(chat_history_t *h, const char *answer, const char *id, int64_t time) {
    if (!chat_history_valid(h) || !answer || !*answer || strlen(answer) >= CHAT_TEXT_CAP ||
        !chat_utf8_valid(answer) || !chat_identifier(id, CHAT_ID_CAP, false)) return false;
    if (h->count == CHAT_HISTORY_LIMIT) {
        memmove(h->answers, h->answers + 1, (CHAT_HISTORY_LIMIT - 1) * sizeof(chat_answer_t));
        h->count--;
    }
    chat_answer_t *a = &h->answers[h->count++];
    memset(a, 0, sizeof(*a)); a->timestamp = time;
    strcpy(a->text, answer); strcpy(h->previous_id, id);
    a->pose = chat_next_pose(h->last_pose, 0); h->last_pose = a->pose;
    return true;
}
int chat_request_head(char *out, size_t cap, const char *model, const char *previous_id) {
    if (!chat_identifier(model, CHAT_MODEL_CAP, true) || !previous_id ||
        (*previous_id && !chat_identifier(previous_id, CHAT_ID_CAP, false))) return -1;
    const int n = snprintf(out, cap,
        "{\"model\":\"%s\",\"instructions\":\"%s\",\"store\":true,\"stream\":false,"
        "\"thinking\":{\"type\":\"disabled\"},\"max_output_tokens\":600,%s%s%s"
        "\"input\":[{\"role\":\"user\",\"content\":[{\"type\":\"input_audio\","
        "\"audio_url\":\"data:audio/wav;base64,", model, CHAT_INSTRUCTIONS,
        *previous_id ? "\"previous_response_id\":\"" : "", previous_id, *previous_id ? "\"," : "");
    return n < 0 || (size_t)n >= cap ? -1 : n;
}
static void le32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
void chat_wav_header(uint8_t out[44], uint32_t n) {
    memset(out, 0, 44); memcpy(out, "RIFF", 4); le32(out + 4, n + 36);
    memcpy(out + 8, "WAVEfmt ", 8); le32(out + 16, 16); out[20] = 1; out[22] = 1;
    le32(out + 24, 16000); le32(out + 28, 32000); out[32] = 2; out[34] = 16;
    memcpy(out + 36, "data", 4); le32(out + 40, n);
}
size_t chat_base64_length(size_t n) { return ((n + 2) / 3) * 4; }

static const char *const expressions[] = {"neutral", "happy", "surprised", "sad", "confused", "inspecting", "sleepy"};
const char *chat_expression_name(uint8_t e) { return expressions[e < CHAT_EXPRESSION_COUNT ? e : CHAT_NEUTRAL]; }
uint8_t chat_expression_parse(const char *name) {
    if (name) for (uint8_t i = 0; i < CHAT_EXPRESSION_COUNT; i++) if (!strcmp(name, expressions[i])) return i;
    return CHAT_NEUTRAL;
}
uint8_t chat_next_pose(uint8_t previous, uint32_t random) {
    if (previous > 2) return random % 3;
    return (previous + 1 + (random & 1)) % 3;
}
bool chat_history_reply(chat_history_t *h, const char *text, const char *id, int64_t now, uint8_t e, uint32_t random) {
    if (e >= CHAT_EXPRESSION_COUNT) return false;
    uint8_t pose = chat_next_pose(h->last_pose, random);
    if (!chat_history_append(h, text, id, now)) return false;
    h->answers[h->count-1].expression = e; h->answers[h->count-1].pose = pose; h->last_pose = pose;
    return true;
}
bool chat_history_migrate(chat_history_t *out, const chat_history_v1_t *old) {
    if (old->version != 1 || old->count > CHAT_HISTORY_LIMIT || !bounded(old->previous_id, CHAT_ID_CAP) ||
        (*old->previous_id && !chat_identifier(old->previous_id, CHAT_ID_CAP, false))) return false;
    for (uint32_t i = 0; i < old->count; i++) if (!bounded(old->answers[i].text, CHAT_TEXT_CAP) ||
        !*old->answers[i].text || !chat_utf8_valid(old->answers[i].text)) return false;
    chat_history_init(out); out->count = old->count; strcpy(out->previous_id, old->previous_id);
    for (uint32_t i = 0; i < old->count; i++) {
        out->answers[i].timestamp = old->answers[i].timestamp; strcpy(out->answers[i].text, old->answers[i].text);
        out->answers[i].pose = i % 3; out->last_pose = i % 3;
    }
    return true;
}
static bool recent(int64_t timestamp, int64_t now) {
    return now >= CHAT_VALID_TIME && timestamp >= CHAT_VALID_TIME && now >= timestamp && now - timestamp < CHAT_COOLDOWN_SECONDS;
}
const chat_answer_t *chat_recent_home(const chat_history_t *h, int64_t now) {
    if (h->count && recent(h->answers[h->count-1].timestamp, now)) return &h->answers[h->count-1];
    return *h->thought.text && recent(h->thought.timestamp, now) ? &h->thought : NULL;
}
bool chat_thought_due(const chat_history_t *h, int64_t now) {
    if (now < CHAT_VALID_TIME || (h->count && recent(h->answers[h->count-1].timestamp, now))) return false;
    /* Clock rollback is conservative: it cannot make a paid request eligible early. */
    return !h->thought_attempt_at || (now >= h->thought_attempt_at && now-h->thought_attempt_at >= CHAT_COOLDOWN_SECONDS);
}
bool chat_thought_save(chat_history_t *h, const char *text, int64_t now, uint8_t e, uint32_t random) {
    if (!chat_history_valid(h) || !text || !*text || strlen(text) >= CHAT_THOUGHT_CAP || !chat_utf8_valid(text) || e >= CHAT_EXPRESSION_COUNT) return false;
    memset(&h->thought, 0, sizeof(h->thought)); strcpy(h->thought.text, text); h->thought.timestamp = now;
    h->thought.expression = e; h->thought.pose = chat_next_pose(h->last_pose, random); h->last_pose = h->thought.pose;
    return true;
}
void chat_mood_touch(chat_mood_t *m, int64_t now, bool pet) { m->touched_at = now; m->happy_until = pet ? now + CHAT_HAPPY_US : 0; }
uint8_t chat_mood_at(const chat_mood_t *m, int64_t now) {
    if (now < m->happy_until) return CHAT_HAPPY;
    return now >= m->touched_at && now-m->touched_at >= CHAT_SLEEPY_US ? CHAT_SLEEPY : m->base;
}
int chat_thought_request(char *out, size_t cap, const char *model, uint32_t seed) {
    if (!chat_identifier(model, CHAT_MODEL_CAP, true)) return -1;
    int n = snprintf(out, cap,
        "{\"model\":\"%s\",\"instructions\":\"%s\",\"store\":false,\"stream\":false,"
        "\"thinking\":{\"type\":\"disabled\"},\"max_output_tokens\":180,"
        "\"input\":[{\"role\":\"user\",\"content\":[{\"type\":\"input_text\","
        "\"text\":\"随机说一句12到24字的小想法，安静、有一点幽默，不提问，不涉及实时消息，不超过40字。随机种子%u。这个种子不重要，只用于带来一些变化；不要解读种子，不要在回答中出现种子、随机数或任何与种子相关的内容。仍用text和expression的JSON对象。\"}]}]}", model, CHAT_INSTRUCTIONS, (unsigned)seed);
    return n < 0 || (size_t)n >= cap ? -1 : n;
}
