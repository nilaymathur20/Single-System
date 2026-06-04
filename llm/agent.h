#ifndef AGENT_H
#define AGENT_H

#include <stddef.h>
#include <stdbool.h>

#define MAX_TOOL_NAME  64
#define MAX_TOOL_ARGS  2048
#define MAX_RESPONSE   8192
#define MAX_HISTORY    65536

typedef struct {
    char name[MAX_TOOL_NAME];
    char args[MAX_TOOL_ARGS];
} tool_call_t;

typedef struct {
    void  *curl;
    char   history[MAX_HISTORY];
    char   pending_response[MAX_RESPONSE];
    bool   has_pending_tool;
    tool_call_t pending_tool;
} agent_ctx_t;

agent_ctx_t *agent_init(void);
void         agent_send(agent_ctx_t *ctx, const char *user_msg);
bool         agent_has_tool_call(agent_ctx_t *ctx, tool_call_t *out);
void         agent_submit_result(agent_ctx_t *ctx, const tool_call_t *call,
                                 const char *result);
void         agent_get_response(agent_ctx_t *ctx, char *out, size_t out_sz);
void         agent_free(agent_ctx_t *ctx);

#endif
