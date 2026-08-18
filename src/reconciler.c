#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

ReconcileResult reconciler_reconcile(LocalLLMResource *resource, const NodeInfo *nodes, size_t node_count) {
    if (resource == NULL) {
        return RECONCILE_FAILED;
    }

    if (!crd_validate_spec(&resource->spec, NULL, 0)) {
        status_update_phase(&resource->status, STATUS_PHASE_FAILED, "invalid-spec", "CRD validation failed");
        return RECONCILE_FAILED;
    }

    ModelCacheState cache_state;
    memset(&cache_state, 0, sizeof(cache_state));
    if (!model_cache_resolve(&resource->spec, &cache_state, NULL, 0)) {
        status_update_phase(&resource->status, STATUS_PHASE_DEGRADED, "cache-resolution-failed", "unable to resolve model cache");
        return RECONCILE_DEGRADED;
    }

    SchedulingDecision schedule = scheduler_plan_for_resource(resource, nodes, node_count);
    if (schedule.pending_reason != 0) {
        status_update_phase(&resource->status, STATUS_PHASE_PENDING, "gpu-unavailable", "insufficient GPU capacity");
        status_set_condition(&resource->status, CONDITION_PODS_SCHEDULED, false, "gpu-unavailable", "pending scheduling");
        return RECONCILE_PENDING;
    }

    resource->status.storage_ready = true;
    resource->status.model_downloaded = cache_state.exists || resource->spec.auto_download;
    resource->status.pods_scheduled = true;
    resource->status.available_replicas = resource->spec.replicas;
    resource->status.observed_generation = 1;

    status_update_phase(&resource->status, STATUS_PHASE_READY, "ok", "resource reconciled");
    status_set_condition(&resource->status, CONDITION_STORAGE_READY, true, "ok", "storage ready");
    status_set_condition(&resource->status, CONDITION_MODEL_DOWNLOADED, resource->status.model_downloaded, "model-state", "model cache resolved");
    status_set_condition(&resource->status, CONDITION_PODS_SCHEDULED, true, "scheduled", "GPU pod placement selected");
    status_set_condition(&resource->status, CONDITION_READY, true, "ready", "service is available");

    return RECONCILE_OK;
}
