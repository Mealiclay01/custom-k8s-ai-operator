#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

bool scheduler_node_is_gpu_ready(const NodeInfo *node, int required_gpus) {
    if (node == NULL) {
        return false;
    }

    if (!node->gpu_capable) {
        return false;
    }

    return node->gpu_allocatable >= required_gpus;
}

SchedulingDecision scheduler_plan_for_resource(const LocalLLMResource *resource, const NodeInfo *nodes, size_t node_count) {
    SchedulingDecision decision;
    memset(&decision, 0, sizeof(decision));
    decision.gpu_count = resource != NULL ? resource->spec.gpu_count : 0;
    decision.pending_reason = 0;
    snprintf(decision.plan, sizeof(decision.plan), "%s", "pending");

    if (resource == NULL || nodes == NULL || node_count == 0) {
        decision.pending_reason = 1;
        snprintf(decision.plan, sizeof(decision.plan), "%s", "no-nodes-available");
        return decision;
    }

    for (size_t i = 0; i < node_count; i++) {
        if (scheduler_node_is_gpu_ready(&nodes[i], decision.gpu_count)) {
            decision.node_count = 1;
            decision.pods_ready = 1;
            snprintf(decision.plan, sizeof(decision.plan), "schedule-on-%s", nodes[i].name);
            return decision;
        }
    }

    decision.pending_reason = 2;
    snprintf(decision.plan, sizeof(decision.plan), "%s", "gpu-capacity-unavailable");
    return decision;
}
