#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

bool status_set_condition(LocalLLMStatus *status, ConditionType type, bool enabled, const char *reason, const char *message) {
    if (status == NULL) {
        return false;
    }

    if (status->condition_count >= LOCAL_LLM_MAX_CONDITION_COUNT) {
        return false;
    }

    Condition *cond = &status->conditions[status->condition_count];
    cond->type = type;
    cond->status = enabled;
    if (reason != NULL) {
        snprintf(cond->reason, sizeof(cond->reason), "%s", reason);
    } else {
        cond->reason[0] = '\0';
    }
    if (message != NULL) {
        snprintf(cond->message, sizeof(cond->message), "%s", message);
    } else {
        cond->message[0] = '\0';
    }
    status->condition_count++;
    return true;
}

bool status_update_phase(LocalLLMStatus *status, StatusPhase phase, const char *reason, const char *message) {
    if (status == NULL) {
        return false;
    }

    status->phase = phase;
    if (reason != NULL) {
        snprintf(status->error_reason, sizeof(status->error_reason), "%s", reason);
    }
    if (message != NULL) {
         
        if (status->error_reason[0] == '\0') {
            snprintf(status->error_reason, sizeof(status->error_reason), "%s", message);
        }
    }
    return true;
}
