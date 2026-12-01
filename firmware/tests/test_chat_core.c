#include "chat_core.h"
#include "cJSON.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
bool chat_parse_response(const char *, char *, char *);

int main(void) {
    chat_history_t h; chat_history_init(&h);
    char answer[CHAT_TEXT_CAP], id[CHAT_ID_CAP];
    for (int i = 1; i <= 13; i++) {
        snprintf(answer, sizeof(answer), "第%d条中文回答", i);
        snprintf(id, sizeof(id), "resp_%d", i);
        assert(chat_history_append(&h, answer, id, i));
    }
    assert(h.count == 10 && !strcmp(h.answers[0].text, "第4条中文回答"));
    assert(!strcmp(h.answers[9].text, "第13条中文回答") && !strcmp(h.previous_id, "resp_13"));
    FILE *f = tmpfile(); assert(f);
    assert(fwrite(&h, sizeof(h), 1, f) == 1); rewind(f);
    chat_history_t restored; assert(fread(&restored, sizeof(restored), 1, f) == 1); fclose(f);
    assert(chat_history_valid(&restored) && !memcmp(&h, &restored, sizeof(h)));
    h.count = 11; assert(!chat_history_valid(&h)); h = restored;
    memset(h.answers[0].text, 'x', CHAT_TEXT_CAP); assert(!chat_history_valid(&h)); h = restored;
    assert(!chat_history_append(&h, "\xf0\x80\x80\x80", "resp_x", 0));
    assert(!memcmp(&h, &restored, sizeof(h)));
    char head[1280], request[1600];
    for (int previous = 0; previous < 2; previous++) {
        int n = chat_request_head(head, sizeof(head), CHAT_DEFAULT_MODEL, previous ? h.previous_id : "");
        assert(n > 0);
        snprintf(request, sizeof(request), "%sQUJD%s", head, CHAT_REQUEST_TAIL);
        cJSON *root = cJSON_Parse(request); assert(root);
        assert(cJSON_IsTrue(cJSON_GetObjectItem(root, "store")));
        assert(cJSON_IsFalse(cJSON_GetObjectItem(root, "stream")));
        const cJSON *prev = cJSON_GetObjectItem(root, "previous_response_id");
        assert(previous ? prev && !strcmp(prev->valuestring, "resp_13") : !prev);
        assert(strstr(cJSON_GetObjectItem(root, "instructions")->valuestring, "用自然、温和的中文，简短地回答"));
        assert(cJSON_GetArraySize(cJSON_GetObjectItem(root, "input")) == 1);
        assert(!strstr(request, "第13条") && !strstr(request, "第4条"));
        cJSON_Delete(root);
    }
    assert(chat_request_head(head, 4, CHAT_DEFAULT_MODEL, "") == -1);
    assert(chat_request_head(head, sizeof(head), "model\"injection", "") == -1);
    assert(chat_request_head(head, sizeof(head), CHAT_DEFAULT_MODEL, "bad\nid") == -1);
    assert(chat_utf8_valid("你好🐟\n")); assert(!chat_utf8_valid("\xed\xa0\x80"));
    assert(!chat_utf8_valid("\xe4\xb8"));
    uint8_t wav[44]; chat_wav_header(wav, 32000);
    assert(!memcmp(wav, "RIFF", 4) && !memcmp(wav + 8, "WAVEfmt ", 8));
    assert(wav[22] == 1 && wav[24] == 0x80 && wav[25] == 0x3e && wav[34] == 16);
    assert(wav[40] == 0 && wav[41] == 0x7d);
    assert(chat_base64_length(44 + 32000) == 42728);
    const char *response = "{\"status\":\"completed\",\"id\":\"resp_ok\",\"output\":[{\"type\":\"reasoning\"},{\"type\":\"message\",\"content\":[{\"type\":\"output_text\",\"text\":\"第一段。\"},{\"type\":\"output_text\",\"text\":\"第二段。\"}]}]}";
    assert(chat_parse_response(response, answer, id));
    assert(!strcmp(answer, "第一段。\n第二段。") && !strcmp(id, "resp_ok"));
    const char *invalid[] = {"{}", "{", "{\"status\":\"incomplete\",\"id\":\"resp_x\"}",
        "{\"status\":\"completed\",\"id\":\"resp_ok\",\"output\":[]}",
        "{\"status\":\"completed\",\"id\":\"bad id\",\"output\":[]}"};
    for (size_t i = 0; i < sizeof(invalid)/sizeof(*invalid); i++) {
        assert(!chat_parse_response(invalid[i], answer, id)); assert(!*answer && !*id);
    }
    cJSON *root = cJSON_Parse(response);
    cJSON *part = cJSON_GetArrayItem(cJSON_GetObjectItem(cJSON_GetArrayItem(cJSON_GetObjectItem(root,"output"),1),"content"),0);
    char huge[CHAT_TEXT_CAP + 1]; memset(huge, 'a', sizeof(huge)-1); huge[sizeof(huge)-1] = 0;
    cJSON_ReplaceItemInObject(part, "text", cJSON_CreateString(huge));
    char *oversized = cJSON_PrintUnformatted(root); assert(oversized);
    assert(!chat_parse_response(oversized, answer, id)); free(oversized); cJSON_Delete(root);
    for (uint8_t previous = 0; previous < 3; previous++) {
        bool seen[3] = {0};
        for (uint32_t r = 0; r < 100; r++) { uint8_t pose = chat_next_pose(previous, r); assert(pose < 3 && pose != previous); seen[pose] = true; }
        assert(seen[(previous+1)%3] && seen[(previous+2)%3]);
    }
    chat_history_init(&h); const int64_t now = 1800000000;
    assert(!chat_thought_due(&h, 0) && chat_thought_due(&h, now));
    h.thought_attempt_at = now;
    assert(!chat_thought_due(&h, now-100) && !chat_thought_due(&h, now+1799) && chat_thought_due(&h, now+1800));
    assert(chat_thought_save(&h, "云今天也想放假。", now, CHAT_SLEEPY, 5));
    uint8_t thought_pose = h.thought.pose;
    assert(h.count == 0 && !*h.previous_id && chat_recent_home(&h, now+12) == &h.thought);
    assert(chat_history_reply(&h, "先做两分钟。", "resp_1", now+20, CHAT_HAPPY, 10));
    assert(h.answers[0].pose != thought_pose && h.answers[0].expression == CHAT_HAPPY);
    assert(chat_recent_home(&h, now+21) == &h.answers[0]);
    assert(!chat_thought_due(&h, now+1819) && chat_thought_due(&h, now+1820));
    assert(chat_recent_home(&h, now+1820) == NULL);
    assert(chat_thought_save(&h, "有些事，明天再想。", now+2000, CHAT_NEUTRAL, 3));
    assert(h.count == 1 && !strcmp(h.previous_id, "resp_1") && h.thought.pose != h.answers[0].pose);
    uint8_t mood;
    strcpy(answer, "{\"text\":\"嗯，可以。\",\"expression\":\"happy\"}");
    assert(chat_decode_reply(answer, &mood) && mood == CHAT_HAPPY && !strcmp(answer,"嗯，可以。"));
    strcpy(answer, "{\"text\":\"嗯。\",\"expression\":\"evil\"}");
    assert(chat_decode_reply(answer,&mood) && mood == CHAT_NEUTRAL);
    strcpy(answer, "{\"text\":\"\",\"expression\":\"sad\"}"); assert(!chat_decode_reply(answer,&mood));
    strcpy(answer, "{broken"); assert(!chat_decode_reply(answer,&mood));
    strcpy(answer, "```json\n{}"); assert(!chat_decode_reply(answer,&mood));
    strcpy(answer, "纯文本旧模型回复。"); assert(chat_decode_reply(answer,&mood) && mood == CHAT_NEUTRAL);
    char thought_request[2048]; assert(chat_thought_request(thought_request,sizeof(thought_request),CHAT_DEFAULT_MODEL,1234,CHAT_OCCASION_NONE)>0);
    assert(strstr(thought_request,"随机种子1234") && strstr(thought_request,"不要在回答中出现种子"));
    root = cJSON_Parse(thought_request); assert(root);
    assert(cJSON_IsFalse(cJSON_GetObjectItem(root,"store")) && !cJSON_GetObjectItem(root,"previous_response_id"));
    assert(!strstr(thought_request,"resp_1") && !strstr(thought_request,"先做两分钟")); cJSON_Delete(root);
    const struct { unsigned month, day; const char *prompt; } special_days[] = {
        {1,1,"今天是元旦"}, {1,5,"今天是收礼人的生日"}, {5,1,"今天是劳动节"},
        {10,1,"今天是国庆节"}, {12,25,"今天是圣诞节"},
    };
    assert(chat_thought_occasion(1,4)==CHAT_OCCASION_NONE && chat_thought_occasion(1,6)==CHAT_OCCASION_NONE);
    assert(chat_thought_occasion(12,24)==CHAT_OCCASION_NONE && chat_thought_occasion(12,26)==CHAT_OCCASION_NONE);
    assert(chat_thought_occasion(4,5)==CHAT_OCCASION_NONE && chat_thought_occasion(5,2)==CHAT_OCCASION_NONE);
    for(unsigned i=0;i<sizeof(special_days)/sizeof(special_days[0]);i++) {
        chat_occasion_t occasion=chat_thought_occasion(special_days[i].month,special_days[i].day);
        assert(occasion!=CHAT_OCCASION_NONE);
        assert(chat_thought_request(thought_request,sizeof(thought_request),CHAT_DEFAULT_MODEL,1234,occasion)>0);
        assert(strstr(thought_request,special_days[i].prompt) && strstr(thought_request,"随机种子1234"));
        root=cJSON_Parse(thought_request);
        assert(root && !cJSON_GetObjectItem(root,"previous_response_id"));
        cJSON_Delete(root);
    }
    chat_mood_t m = {.base=CHAT_INSPECTING}; chat_mood_touch(&m, 0, false);
    assert(chat_mood_at(&m, CHAT_SLEEPY_US-1) == CHAT_INSPECTING && chat_mood_at(&m,CHAT_SLEEPY_US) == CHAT_SLEEPY);
    chat_mood_touch(&m,CHAT_SLEEPY_US,true);
    assert(chat_mood_at(&m,CHAT_SLEEPY_US+CHAT_HAPPY_US-1) == CHAT_HAPPY);
    assert(chat_mood_at(&m,CHAT_SLEEPY_US+CHAT_HAPPY_US) == CHAT_INSPECTING);
    assert(chat_mood_at(&m,2*CHAT_SLEEPY_US) == CHAT_SLEEPY);
    chat_history_v1_t old = {.version=1,.count=1}; strcpy(old.previous_id,"resp_legacy");
    strcpy(old.answers[0].text,"旧记录不丢失。"); old.answers[0].timestamp=now;
    assert(chat_history_migrate(&restored,&old) && restored.version==2 && restored.count==1);
    assert(!strcmp(restored.previous_id,"resp_legacy") && !strcmp(restored.answers[0].text,"旧记录不丢失。"));
    old.count=11; assert(!chat_history_migrate(&restored,&old));
    puts("Chat core: PASS (FIFO/reload, context separation, UTF-8, WAV, complete response validation)");
    return 0;
}
