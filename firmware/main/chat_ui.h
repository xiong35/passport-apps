#pragma once
#include "chat_core.h"
bool chat_ui_init(void);
/* A NULL hint shows the shared home action bar. */
void chat_ui_show(const char *title, const char *status, const char *body, const char *hint);
void chat_ui_menu(int selected);
void chat_ui_history(int index, int count, const char *body);
void chat_ui_result(const chat_answer_t *answer, bool history);
/* A NULL hint shows the shared home action bar. */
void chat_ui_message(const char *text, uint8_t expression, uint8_t pose, const char *hint);
void chat_ui_avatar(uint8_t expression, uint8_t pose);
void chat_ui_status(const char *status);
void chat_ui_scroll(int delta);
bool chat_ui_battery(int soc);
