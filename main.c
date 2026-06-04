#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "config.h"
#include "audio/capture.h"
#include "stt/transcribe.h"
#include "llm/agent.h"
#include "tools/executor.h"
#include "tts/speak.h"

static void str_tolower(char *s) {
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

static bool has_wake_word(const char *text) {
    char lower[2048];
    strncpy(lower, text, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    str_tolower(lower);
    return strstr(lower, WAKE_WORD) != NULL;
}

static const char *strip_wake_word(const char *text) {
    char lower[2048];
    strncpy(lower, text, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    str_tolower(lower);
    const char *pos = strstr(lower, WAKE_WORD);
    if (!pos) return text;
    size_t offset = (size_t)(pos - lower) + strlen(WAKE_WORD);
    const char *rest = text + offset;
    while (*rest == ' ') rest++;
    return rest;
}

int main(void) {
    printf("[root] Booting...\n");

    audio_ctx_t *audio = audio_init(SAMPLE_RATE, CHANNELS);
    if (!audio) {
        fprintf(stderr, "[root] Failed to init audio\n");
        return 1;
    }

    stt_ctx_t *stt = stt_init(WHISPER_MODEL_PATH);
    if (!stt) {
        fprintf(stderr, "[root] Failed to init STT\n");
        audio_free(audio);
        return 1;
    }

    agent_ctx_t *agent = agent_init();
    if (!agent) {
        fprintf(stderr, "[root] Failed to init agent\n");
        stt_free(stt);
        audio_free(audio);
        return 1;
    }

    tts_ctx_t *tts = tts_init();
    if (!tts) {
        fprintf(stderr, "[root] Failed to init TTS\n");
        agent_free(agent);
        stt_free(stt);
        audio_free(audio);
        return 1;
    }

    printf("[root] Ready. Listening for wake word: \"%s\"\n", WAKE_WORD);

    char transcript[2048];
    char response[MAX_RESPONSE];
    tool_call_t call;

    while (true) {
        // 1. Capture audio
        audio_chunk_t chunk = audio_capture(audio, CAPTURE_MS);

        // 2. Transcribe
        if (stt_transcribe(stt, &chunk, transcript, sizeof(transcript)) != 0) {
            audio_chunk_free(&chunk);
            continue;
        }
        audio_chunk_free(&chunk);

        if (strlen(transcript) < 2)
            continue;

        // 3. Check for wake word
        if (!has_wake_word(transcript))
            continue;

        const char *command = strip_wake_word(transcript);
        if (strlen(command) < 2)
            continue;

        printf("[you] %s\n", transcript);
        printf("[cmd] %s\n", command);

        // 4. Send to LLM
        agent_send(agent, command);

        // 5. Agentic tool loop
        while (agent_has_tool_call(agent, &call)) {
            char result[4096];
            result[0] = '\0';
            printf("[tool] %s(%s)\n", call.name, call.args);
            tool_execute(&call, result, sizeof(result));
            printf("[result] %s\n", result);
            agent_submit_result(agent, &call, result);
        }

        // 6. Speak final response
        agent_get_response(agent, response, sizeof(response));
        if (strlen(response) > 0) {
            printf("[root] %s\n", response);
            tts_speak(tts, response);
        }
    }

    tts_free(tts);
    agent_free(agent);
    stt_free(stt);
    audio_free(audio);
    return 0;
}
