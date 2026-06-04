#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "speak.h"

struct tts_ctx { int dummy; };

tts_ctx_t *tts_init(void) {
    tts_ctx_t *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;
    printf("[root] TTS initialized\n");
    return ctx;
}

void tts_speak(tts_ctx_t *ctx, const char *text) {
    (void)ctx;
    if (!text || text[0] == '\0') return;
    char cmd[2048];
    snprintf(cmd, sizeof(cmd), "espeak-ng '%s' 2>/dev/null", text);
    system(cmd);
}

void tts_free(tts_ctx_t *ctx) {
    if (!ctx) return;
    free(ctx);
}
