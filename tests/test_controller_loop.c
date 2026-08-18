#include "local_llm_operator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int test_controller_loop(void) {
    LocalLLMResource resource;
    char deployment_manifest[2048];
    char error[256];
    char mount_path[LOCAL_LLM_MAX_PATH_LEN];
    char temp_root[256];

    snprintf(temp_root, sizeof(temp_root), "%s/local-llm-controller-cache", "/tmp");
    setenv("LOCAL_LLM_MODEL_CACHE_ROOT", temp_root, 1);
    config_init_default();
    config_apply_environment_overrides();

    memset(&resource, 0, sizeof(resource));
    controller_build_sample_resource(&resource);

    if (!reconciler_reconcile(&resource, &(NodeInfo){0}, 0)) {
        fprintf(stderr, "reconcile did not complete for sample controller loop\n");
        return 1;
    }

    if (!serving_builder_build_runtime_manifest(&resource, SERVING_BACKEND_VLLM, deployment_manifest, sizeof(deployment_manifest))) {
        fprintf(stderr, "deployment manifest generation failed\n");
        return 1;
    }

    if (!pvc_manager_ensure_model_pvc(&resource, resource.name, resource.spec.storage_class, mount_path, sizeof(mount_path), error, sizeof(error))) {
        fprintf(stderr, "PVC setup failed: %s\n", error);
        return 1;
    }

    if (!model_cache_resolve(&resource.spec, &(ModelCacheState){0}, error, sizeof(error))) {
        fprintf(stderr, "model cache resolution failed: %s\n", error);
        return 1;
    }

    if (strstr(deployment_manifest, "kind: Deployment") == NULL || strstr(mount_path, resource.name) == NULL) {
        fprintf(stderr, "controller loop output missing deployment or mount path\n");
        return 1;
    }

    return 0;
}
