#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "../llm/agent.h"

int tool_execute(const tool_call_t *call, char *out, size_t out_sz);

#endif
