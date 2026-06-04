#ifndef TRANSCRIBE_H
#define TRANSCRIBE_H

#include "../audio/capture.h"

typedef struct stt_ctx stt_ctx_t;

stt_ctx_t *stt_init(const char *model_path);
int        stt_transcribe(stt_ctx_t *ctx, const audio_chunk_t *chunk,
                          char *out, size_t out_sz);
void       stt_free(stt_ctx_t *ctx);

#endif
