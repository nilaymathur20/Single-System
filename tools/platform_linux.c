#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"

static int shell(const char *cmd, char *out, size_t sz) {
    FILE *fp = popen(cmd, "r");
    if (!fp) { snprintf(out, sz, "ERROR: popen failed"); return -1; }
    size_t n = fread(out, 1, sz - 1, fp);
    out[n] = 0;
    pclose(fp);
    return 0;
}

int platform_open_app(const char *name, char *out, size_t sz) {
    char cmd[512];
    if (strstr(name, "chrome"))
        snprintf(cmd, sizeof(cmd), "nohup google-chrome >/dev/null 2>&1 &");
    else if (strstr(name, "firefox"))
        snprintf(cmd, sizeof(cmd), "nohup firefox >/dev/null 2>&1 &");
    else if (strstr(name, "terminal"))
        snprintf(cmd, sizeof(cmd), "nohup xterm >/dev/null 2>&1 &");
    else if (strstr(name, "files") || strstr(name, "nautilus"))
        snprintf(cmd, sizeof(cmd), "nohup nautilus >/dev/null 2>&1 &");
    else
        snprintf(cmd, sizeof(cmd), "nohup xdg-open '%s' >/dev/null 2>&1 &", name);
    system(cmd);
    snprintf(out, sz, "OK");
    return 0;
}

int platform_run_command(const char *cmd, char *out, size_t sz) {
    return shell(cmd, out, sz);
}

int platform_type_text(const char *text, char *out, size_t sz) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "xdotool type --clearmodifiers '%s'", text);
    system(cmd);
    snprintf(out, sz, "OK");
    return 0;
}

int platform_press_key(const char *key, char *out, size_t sz) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "xdotool key '%s'", key);
    system(cmd);
    snprintf(out, sz, "OK");
    return 0;
}

int platform_move_mouse(int x, int y, char *out, size_t sz) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "xdotool mousemove %d %d", x, y);
    system(cmd);
    snprintf(out, sz, "OK");
    return 0;
}

int platform_click(int x, int y, char *out, size_t sz) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "xdotool mousemove %d %d click 1", x, y);
    system(cmd);
    snprintf(out, sz, "OK");
    return 0;
}

int platform_screenshot(char *out, size_t sz) {
    system("scrot /tmp/root_screen.png");
    snprintf(out, sz, "/tmp/root_screen.png");
    return 0;
}

int platform_get_clipboard(char *out, size_t sz) {
    return shell("xclip -o -selection clipboard 2>/dev/null", out, sz);
}

int platform_set_clipboard(const char *text, char *out, size_t sz) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "echo '%s' | xclip -selection clipboard", text);
    system(cmd);
    snprintf(out, sz, "OK");
    return 0;
}
