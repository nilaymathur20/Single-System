#ifndef CAPTURE_H
#define CAPTURE_H

#include <stddef.h>

typedef struct {
    float  *samples;
    size_t  count;
} audio_chunk_t;

typedef struct audio_ctx audio_ctx_t;

audio_ctx_t   *audio_init(int sample_rate, int channels);
audio_chunk_t  audio_capture(audio_ctx_t *ctx, int duration_ms);
void           audio_chunk_free(audio_chunk_t *chunk);
void           audio_free(audio_ctx_t *ctx);

#endif
