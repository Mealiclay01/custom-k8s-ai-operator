#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

int test_scheduler(void) {
    LocalLLMResource resource;
    memset(&resource, 0, sizeof(resource));
    snprintf(resource.name, sizeof(resource.name), "%s", "mistral-7b");
    resource.spec.gpu_count = 2;

    NodeInfo nodes[3];
    memset(nodes, 0, sizeof(nodes));

    snprintf(nodes[0].name, sizeof(nodes[0].name), "%s", "cpu-node");
    nodes[0].gpu_capable = false;

    snprintf(nodes[1].name, sizeof(nodes[1].name), "%s", "gpu-node-1");
    nodes[1].gpu_capable = true;
    nodes[1].gpu_allocatable = 4;

    snprintf(nodes[2].name, sizeof(nodes[2].name), "%s", "gpu-node-2");
    nodes[2].gpu_capable = true;
    nodes[2].gpu_allocatable = 1;

    SchedulingDecision decision = scheduler_plan_for_resource(&resource, nodes, 3);
    if (decision.pending_reason != 0) {
        fprintf(stderr, "expected a GPU-capable node to be selected\n");
        return 1;
    }

    if (strncmp(decision.plan, "schedule-on-gpu-node", 20) != 0) {
        fprintf(stderr, "unexpected decision plan: %s\n", decision.plan);
        return 2;
    }

    return 0;
}
