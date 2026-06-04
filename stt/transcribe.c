#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "transcribe.h"
#include "../vendor/whisper.cpp/whisper.h"

struct stt_ctx {
    struct whisper_context *wctx;
};

stt_ctx_t *stt_init(const char *model_path) {
    struct stt_ctx *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;

    struct whisper_context_params cparams = whisper_context_default_params();
    ctx->wctx = whisper_init_from_file_with_params(model_path, cparams);
    if (!ctx->wctx) {
        fprintf(stderr, "[root] Failed to load whisper model: %s\n", model_path);
        free(ctx);
        return NULL;
    }

    printf("[root] Whisper model loaded: %s\n", model_path);
    return ctx;
}

int stt_transcribe(stt_ctx_t *ctx, const audio_chunk_t *chunk,
                   char *out, size_t out_sz) {
    if (!ctx || !chunk || !chunk->samples || chunk->count == 0)
        return -1;

    struct whisper_full_params params =
        whisper_full_default_params(WHISPER_SAMPLING_GREEDY);

    params.print_progress   = false;
    params.print_realtime   = false;
    params.print_timestamps = false;
    params.language         = "en";
    params.single_segment   = false;
    params.no_context       = true;

    if (whisper_full(ctx->wctx, params,
                     chunk->samples, (int)chunk->count) != 0) {
        fprintf(stderr, "[root] Whisper transcription failed\n");
        return -1;
    }

    out[0] = '\0';
    int segs = whisper_full_n_segments(ctx->wctx);
    for (int i = 0; i < segs; i++) {
        const char *seg = whisper_full_get_segment_text(ctx->wctx, i);
        if (seg) strncat(out, seg, out_sz - strlen(out) - 1);
    }

    char *p = out;
    while (*p == ' ') p++;
    if (p != out) memmove(out, p, strlen(p) + 1);

    return 0;
}

void stt_free(stt_ctx_t *ctx) {
    if (!ctx) return;
    whisper_free(ctx->wctx);
    free(ctx);
}
