#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define CHAT_HISTORY_LIMIT 10
#define CHAT_TEXT_CAP 2048
#define CHAT_ID_CAP 201
#define CHAT_MODEL_CAP 161
#define CHAT_KEY_CAP 513
#define CHAT_RECORD_SECONDS 20
#define CHAT_STRING_INNER(value) #value
#define CHAT_STRING(value) CHAT_STRING_INNER(value)
#define CHAT_RECORD_LIMIT_TEXT "最多 " CHAT_STRING(CHAT_RECORD_SECONDS) " 秒"
#define CHAT_MAX_PCM (16000u * 2u * CHAT_RECORD_SECONDS)
#define CHAT_REQUEST_TAIL "\"}]}]}"
#define CHAT_DEFAULT_MODEL "doubao-seed-2-1-lite-260915"
#define CHAT_COOLDOWN_SECONDS 1800
#define CHAT_THOUGHT_CAP 161
#define CHAT_VALID_TIME 1700000000LL
#define CHAT_SLEEPY_US 60000000LL
#define CHAT_BLANK_US 120000000LL
#define CHAT_HAPPY_US 4000000LL
#define CHAT_INSTRUCTIONS "你是 Cubee，一位亲切的随身伙伴。用自然、温和的中文，简短地回答，通常不超过120字。直入主题，避免套话和过分热情；不确定时坦诚说明，不编造实时信息。只输出JSON对象，text是纯文本，expression按内容选择neutral或happy或surprised或sad或confused或inspecting或sleepy。不要输出其他字段或代码块。"
#define CHAT_AUDIO_INSTRUCTIONS CHAT_INSTRUCTIONS "听懂问题后直接作答，不要只转写。"
typedef enum { CHAT_NEUTRAL, CHAT_HAPPY, CHAT_SURPRISED, CHAT_SAD, CHAT_CONFUSED, CHAT_INSPECTING, CHAT_SLEEPY, CHAT_EXPRESSION_COUNT } chat_expression_t;
typedef struct { int64_t timestamp; char text[CHAT_TEXT_CAP]; uint8_t expression, pose; } chat_answer_t;
/* ABI-compatible with the shipped v1 NVS snapshot, for one-way migration. */
typedef struct { int64_t timestamp; char text[CHAT_TEXT_CAP]; } chat_answer_v1_t;
typedef struct { uint32_t version, count; char previous_id[CHAT_ID_CAP]; chat_answer_v1_t answers[CHAT_HISTORY_LIMIT]; } chat_history_v1_t;
typedef struct {
    uint32_t version, count;
    char previous_id[CHAT_ID_CAP];
    chat_answer_t answers[CHAT_HISTORY_LIMIT]; /* Oldest first; reading history ONLY. */
    chat_answer_t thought; /* At most one; never included in the answer FIFO or cloud chain. */
    int64_t thought_attempt_at;
    uint8_t last_pose; /* 0..2, or 3 before any result. Persisted with the result. */
} chat_history_t;
typedef struct { int64_t touched_at, happy_until; uint8_t base; } chat_mood_t;
typedef struct {
    char ssid[33], password[65], api_key[CHAT_KEY_CAP], model[CHAT_MODEL_CAP];
} chat_config_t;
void chat_history_init(chat_history_t *h);
bool chat_history_valid(const chat_history_t *h);
bool chat_history_append(chat_history_t *h, const char *answer, const char *id, int64_t time);
bool chat_identifier(const char *s, size_t cap, bool dot);
bool chat_config_valid(const chat_config_t *c);
bool chat_utf8_valid(const char *s);
/* No history parameter by design: saved answers cannot enter a request. */
int chat_request_head(char *out, size_t cap, const char *model, const char *previous_id);
void chat_wav_header(uint8_t out[44], uint32_t pcm_bytes);
size_t chat_base64_length(size_t bytes);

uint8_t chat_next_pose(uint8_t previous, uint32_t random);
bool chat_history_migrate(chat_history_t *out, const chat_history_v1_t *old);
bool chat_history_reply(chat_history_t *h, const char *text, const char *id, int64_t now, uint8_t expression, uint32_t random);
bool chat_thought_save(chat_history_t *h, const char *text, int64_t now, uint8_t expression, uint32_t random);
bool chat_thought_due(const chat_history_t *h, int64_t now);
const chat_answer_t *chat_recent_home(const chat_history_t *h, int64_t now);
const char *chat_expression_name(uint8_t expression);
uint8_t chat_expression_parse(const char *name);
void chat_mood_touch(chat_mood_t *m, int64_t now, bool pet);
uint8_t chat_mood_at(const chat_mood_t *m, int64_t now);
typedef enum {
    CHAT_OCCASION_NONE, CHAT_OCCASION_NEW_YEAR, CHAT_OCCASION_BIRTHDAY,
    CHAT_OCCASION_LABOUR_DAY, CHAT_OCCASION_NATIONAL_DAY, CHAT_OCCASION_CHRISTMAS
} chat_occasion_t;
chat_occasion_t chat_thought_occasion(unsigned month, unsigned day);
int chat_thought_request(char *out, size_t cap, const char *model, uint32_t seed, chat_occasion_t occasion);
bool chat_decode_reply(char text[CHAT_TEXT_CAP], uint8_t *expression);
