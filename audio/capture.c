#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "capture.h"

#define MINIAUDIO_IMPLEMENTATION
#include "../vendor/miniaudio.h"

struct audio_ctx {
    ma_device  device;
    int        sample_rate;
    int        channels;
    float     *ring;
    size_t     ring_size;
    volatile size_t write_pos;
};

static void data_callback(ma_device *dev, void *out,
                          const void *in, ma_uint32 frames) {
    (void)out;
    struct audio_ctx *ctx = (struct audio_ctx *)dev->pUserData;
    const float *src = (const float *)in;
    for (ma_uint32 i = 0; i < frames; i++) {
        ctx->ring[ctx->write_pos % ctx->ring_size] = src[i];
        ctx->write_pos++;
    }
}

audio_ctx_t *audio_init(int sample_rate, int channels) {
    struct audio_ctx *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;

    ctx->sample_rate = sample_rate;
    ctx->channels    = channels;
    ctx->ring_size   = sample_rate * 10;
    ctx->ring        = calloc(ctx->ring_size, sizeof(float));
    if (!ctx->ring) { free(ctx); return NULL; }

    ma_device_config cfg = ma_device_config_init(ma_device_type_capture);
    cfg.capture.format   = ma_format_f32;
    cfg.capture.channels = (ma_uint32)channels;
    cfg.sampleRate       = (ma_uint32)sample_rate;
    cfg.dataCallback     = data_callback;
    cfg.pUserData        = ctx;

    if (ma_device_init(NULL, &cfg, &ctx->device) != MA_SUCCESS) {
        fprintf(stderr, "[root] Failed to init audio device\n");
        free(ctx->ring);
        free(ctx);
        return NULL;
    }

    if (ma_device_start(&ctx->device) != MA_SUCCESS) {
        fprintf(stderr, "[root] Failed to start audio device\n");
        ma_device_uninit(&ctx->device);
        free(ctx->ring);
        free(ctx);
        return NULL;
    }

    printf("[root] Audio device started at %d Hz\n", sample_rate);
    return ctx;
}

audio_chunk_t audio_capture(audio_ctx_t *ctx, int duration_ms) {
    size_t needed = (size_t)((ctx->sample_rate * duration_ms) / 1000);
    size_t start  = ctx->write_pos;

    while ((ctx->write_pos - start) < needed)
        ma_sleep(10);

    audio_chunk_t chunk;
    chunk.count   = needed;
    chunk.samples = malloc(needed * sizeof(float));
    if (!chunk.samples) {
        chunk.count = 0;
        return chunk;
    }

    size_t base = ctx->write_pos - needed;
    for (size_t i = 0; i < needed; i++)
        chunk.samples[i] = ctx->ring[(base + i) % ctx->ring_size];

    return chunk;
}

void audio_chunk_free(audio_chunk_t *chunk) {
    if (chunk && chunk->samples) {
        free(chunk->samples);
        chunk->samples = NULL;
        chunk->count   = 0;
    }
}

void audio_free(audio_ctx_t *ctx) {
    if (!ctx) return;
    ma_device_uninit(&ctx->device);
    free(ctx->ring);
    free(ctx);
}
