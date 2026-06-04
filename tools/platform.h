#ifndef PLATFORM_H
#define PLATFORM_H

#include <stddef.h>

int platform_open_app    (const char *name, char *out, size_t sz);
int platform_run_command (const char *cmd,  char *out, size_t sz);
int platform_type_text   (const char *text, char *out, size_t sz);
int platform_press_key   (const char *key,  char *out, size_t sz);
int platform_move_mouse  (int x, int y,     char *out, size_t sz);
int platform_click       (int x, int y,     char *out, size_t sz);
int platform_screenshot  (char *out, size_t sz);
int platform_get_clipboard(char *out, size_t sz);
int platform_set_clipboard(const char *text, char *out, size_t sz);

#endif
