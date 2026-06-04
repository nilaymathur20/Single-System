#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "executor.h"
#include "platform.h"

int tool_execute(const tool_call_t *call, char *out, size_t out_sz) {
    if (!call || !out) return -1;

    if (strcmp(call->name, "open_app") == 0)
        return platform_open_app(call->args, out, out_sz);

    if (strcmp(call->name, "run_command") == 0)
        return platform_run_command(call->args, out, out_sz);

    if (strcmp(call->name, "type_text") == 0)
        return platform_type_text(call->args, out, out_sz);

    if (strcmp(call->name, "press_key") == 0)
        return platform_press_key(call->args, out, out_sz);

    if (strcmp(call->name, "move_mouse") == 0) {
        int x = 0, y = 0;
        sscanf(call->args, "%d,%d", &x, &y);
        return platform_move_mouse(x, y, out, out_sz);
    }

    if (strcmp(call->name, "click") == 0) {
        int x = 0, y = 0;
        sscanf(call->args, "%d,%d", &x, &y);
        return platform_click(x, y, out, out_sz);
    }

    if (strcmp(call->name, "screenshot") == 0)
        return platform_screenshot(out, out_sz);

    if (strcmp(call->name, "get_clipboard") == 0)
        return platform_get_clipboard(out, out_sz);

    if (strcmp(call->name, "set_clipboard") == 0)
        return platform_set_clipboard(call->args, out, out_sz);

    snprintf(out, out_sz, "ERROR: unknown tool '%s'", call->name);
    return -1;
}
