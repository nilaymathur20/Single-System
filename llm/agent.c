#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <curl/curl.h>
#include "../vendor/cJSON/cJSON.h"
#include "agent.h"
#include "../config.h"

static const char *SYSTEM_PROMPT =
    "You are Root, a voice-controlled desktop AI agent with full control "
    "over the user's computer. When given a command, respond ONLY with a "
    "JSON object, no prose, no markdown, no explanation. Format:\n"
    "{\"tool\":\"<name>\",\"args\":\"<args>\"}\n"
    "Or if no tool is needed:\n"
    "{\"tool\":\"speak\",\"args\":\"<your spoken reply>\"}\n\n"
    "Available tools:\n"
    "  open_app      args: app name e.g. google-chrome, firefox, nautilus\n"
    "  run_command   args: shell command string\n"
    "  type_text     args: text to type at current cursor\n"
    "  press_key     args: key combo e.g. ctrl+c, ctrl+v, alt+F4\n"
    "  move_mouse    args: x,y coordinates\n"
    "  click         args: x,y coordinates\n"
    "  screenshot    args: empty string\n"
    "  get_clipboard args: empty string\n"
    "  set_clipboard args: text to write\n"
    "  speak         args: text to say out loud\n"
    "Always respond with exactly one JSON object. Nothing else.";

typedef struct {
    char  *data;
    size_t size;
} buf_t;

static size_t write_cb(char *ptr, size_t sz, size_t n, void *ud) {
    buf_t *b = (buf_t *)ud;
    b->data = realloc(b->data, b->size + sz * n + 1);
    if (!b->data) return 0;
    memcpy(b->data + b->size, ptr, sz * n);
    b->size += sz * n;
    b->data[b->size] = '\0';
    return sz * n;
}

agent_ctx_t *agent_init(void) {
    agent_ctx_t *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;

    curl_global_init(CURL_GLOBAL_ALL);
    ctx->curl = curl_easy_init();
    if (!ctx->curl) {
        fprintf(stderr, "[root] Failed to init curl\n");
        free(ctx);
        return NULL;
    }

    // Seed history with system message
    cJSON *arr = cJSON_CreateArray();
    cJSON *sys = cJSON_CreateObject();
    cJSON_AddStringToObject(sys, "role", "system");
    cJSON_AddStringToObject(sys, "content", SYSTEM_PROMPT);
    cJSON_AddItemToArray(arr, sys);
    char *s = cJSON_PrintUnformatted(arr);
    strncpy(ctx->history, s, MAX_HISTORY - 1);
    free(s);
    cJSON_Delete(arr);

    printf("[root] Agent initialized\n");
    return ctx;
}

static void history_append(agent_ctx_t *ctx,
                           const char *role, const char *content) {
    cJSON *arr = cJSON_Parse(ctx->history);
    if (!arr) return;
    cJSON *msg = cJSON_CreateObject();
    cJSON_AddStringToObject(msg, "role", role);
    cJSON_AddStringToObject(msg, "content", content);
    cJSON_AddItemToArray(arr, msg);
    char *s = cJSON_PrintUnformatted(arr);
    strncpy(ctx->history, s, MAX_HISTORY - 1);
    free(s);
    cJSON_Delete(arr);
}

static char *ollama_post(agent_ctx_t *ctx) {
    buf_t buf = { malloc(1), 0 };
    buf.data[0] = '\0';

    cJSON *body = cJSON_CreateObject();
    cJSON_AddStringToObject(body, "model", OLLAMA_MODEL);
    cJSON *msgs = cJSON_Parse(ctx->history);
    cJSON_AddItemToObject(body, "messages", msgs);
    cJSON_AddFalseToObject(body, "stream");
    char *body_str = cJSON_PrintUnformatted(body);
    cJSON_Delete(body);

    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(ctx->curl, CURLOPT_URL, OLLAMA_URL);
    curl_easy_setopt(ctx->curl, CURLOPT_POSTFIELDS, body_str);
    curl_easy_setopt(ctx->curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(ctx->curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(ctx->curl, CURLOPT_WRITEDATA, &buf);

    CURLcode res = curl_easy_perform(ctx->curl);
    curl_slist_free_all(headers);
    free(body_str);

    if (res != CURLE_OK) {
        fprintf(stderr, "[root] Curl error: %s\n", curl_easy_strerror(res));
        free(buf.data);
        return NULL;
    }
    return buf.data;
}

static void parse_tool_from_response(agent_ctx_t *ctx) {
    ctx->has_pending_tool = false;
    cJSON *parsed = cJSON_Parse(ctx->pending_response);
    if (!parsed) return;

    cJSON *tool = cJSON_GetObjectItem(parsed, "tool");
    cJSON *args = cJSON_GetObjectItem(parsed, "args");

    if (tool && cJSON_IsString(tool) &&
        strcmp(tool->valuestring, "speak") != 0) {
        strncpy(ctx->pending_tool.name, tool->valuestring, MAX_TOOL_NAME - 1);
        strncpy(ctx->pending_tool.args,
                (args && cJSON_IsString(args)) ? args->valuestring : "",
                MAX_TOOL_ARGS - 1);
        ctx->has_pending_tool = true;
    }
    cJSON_Delete(parsed);
}

void agent_send(agent_ctx_t *ctx, const char *user_msg) {
    ctx->has_pending_tool = false;
    history_append(ctx, "user", user_msg);

    char *raw = ollama_post(ctx);
    if (!raw) return;

    cJSON *root    = cJSON_Parse(raw); free(raw);
    if (!root) return;
    cJSON *msg     = cJSON_GetObjectItem(root, "message");
    cJSON *content = msg ? cJSON_GetObjectItem(msg, "content") : NULL;
    if (!content || !cJSON_IsString(content)) { cJSON_Delete(root); return; }

    strncpy(ctx->pending_response, content->valuestring, MAX_RESPONSE - 1);
    history_append(ctx, "assistant", content->valuestring);
    cJSON_Delete(root);

    parse_tool_from_response(ctx);
}

bool agent_has_tool_call(agent_ctx_t *ctx, tool_call_t *out) {
    if (!ctx->has_pending_tool) return false;
    *out = ctx->pending_tool;
    ctx->has_pending_tool = false;
    return true;
}

void agent_submit_result(agent_ctx_t *ctx,
                         const tool_call_t *call, const char *result) {
    char msg[MAX_TOOL_ARGS + 256];
    snprintf(msg, sizeof(msg), "Tool '%s' returned: %s", call->name, result);
    history_append(ctx, "user", msg);

    char *raw = ollama_post(ctx);
    if (!raw) return;

    cJSON *root    = cJSON_Parse(raw); free(raw);
    if (!root) return;
    cJSON *m       = cJSON_GetObjectItem(root, "message");
    cJSON *content = m ? cJSON_GetObjectItem(m, "content") : NULL;
    if (!content || !cJSON_IsString(content)) { cJSON_Delete(root); return; }

    strncpy(ctx->pending_response, content->valuestring, MAX_RESPONSE - 1);
    history_append(ctx, "assistant", content->valuestring);
    cJSON_Delete(root);

    parse_tool_from_response(ctx);
}

void agent_get_response(agent_ctx_t *ctx, char *out, size_t out_sz) {
    cJSON *parsed = cJSON_Parse(ctx->pending_response);
    if (parsed) {
        cJSON *args = cJSON_GetObjectItem(parsed, "args");
        if (args && cJSON_IsString(args))
            strncpy(out, args->valuestring, out_sz - 1);
        else
            strncpy(out, ctx->pending_response, out_sz - 1);
        cJSON_Delete(parsed);
    } else {
        strncpy(out, ctx->pending_response, out_sz - 1);
    }
}

void agent_free(agent_ctx_t *ctx) {
    if (!ctx) return;
    curl_easy_cleanup(ctx->curl);
    curl_global_cleanup();
    free(ctx);
}
