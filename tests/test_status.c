#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

int test_status(void) {
    LocalLLMStatus status;
    memset(&status, 0, sizeof(status));

    if (!status_set_condition(&status, CONDITION_READY, true, "ready", "in service")) {
        fprintf(stderr, "status condition failed\n");
        return 1;
    }

    if (!status_update_phase(&status, STATUS_PHASE_READY, "ok", "status updated")) {
        fprintf(stderr, "phase update failed\n");
        return 2;
    }

    if (status.phase != STATUS_PHASE_READY) {
        fprintf(stderr, "Phase mismatch\n");
        return 3;
    }

    if (status.condition_count != 1) {
        fprintf(stderr, "Condition count mismatch\n");
        return 4;
    }

    return 0;
}
