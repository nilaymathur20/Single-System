#ifndef SPEAK_H
#define SPEAK_H

typedef struct tts_ctx tts_ctx_t;

tts_ctx_t *tts_init(void);
void       tts_speak(tts_ctx_t *ctx, const char *text);
void       tts_free(tts_ctx_t *ctx);

#endif
