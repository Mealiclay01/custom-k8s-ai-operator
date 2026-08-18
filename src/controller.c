#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

static const char *phase_to_string(StatusPhase phase) {
    switch (phase) {
        case STATUS_PHASE_PENDING: return "Pending";
        case STATUS_PHASE_PROGRESSING: return "Progressing";
        case STATUS_PHASE_READY: return "Ready";
        case STATUS_PHASE_DEGRADED: return "Degraded";
        case STATUS_PHASE_FAILED: return "Failed";
        default: return "Unknown";
    }
}

static StatusPhase string_to_phase(const char *phase) {
    if (phase == NULL) {
        return STATUS_PHASE_PENDING;
    }
    if (strcmp(phase, "Ready") == 0) {
        return STATUS_PHASE_READY;
    }
    if (strcmp(phase, "Progressing") == 0) {
        return STATUS_PHASE_PROGRESSING;
    }
    if (strcmp(phase, "Failed") == 0) {
        return STATUS_PHASE_FAILED;
    }
    if (strcmp(phase, "Degraded") == 0) {
        return STATUS_PHASE_DEGRADED;
    }
    return STATUS_PHASE_PENDING;
}

bool controller_build_sample_resource(LocalLLMResource *resource) {
    if (resource == NULL) {
        return false;
    }

    memset(resource, 0, sizeof(*resource));
    snprintf(resource->name, sizeof(resource->name), "%s", "mistral-7b");
    snprintf(resource->spec.model, sizeof(resource->spec.model), "%s", "mistral");
    snprintf(resource->spec.version, sizeof(resource->spec.version), "%s", "7b-instruct");
    snprintf(resource->spec.serving_type, sizeof(resource->spec.serving_type), "%s", "vllm");
    snprintf(resource->spec.storage_class, sizeof(resource->spec.storage_class), "%s", "fast-ssd");
    snprintf(resource->spec.access_mode, sizeof(resource->spec.access_mode), "%s", "readWriteMany");
    snprintf(resource->spec.quantization, sizeof(resource->spec.quantization), "%s", "fp16");
    snprintf(resource->spec.endpoint_type, sizeof(resource->spec.endpoint_type), "%s", "ClusterIP");
    snprintf(resource->spec.source_url, sizeof(resource->spec.source_url), "%s", "https://example.internal/models/mistral-7b");
    resource->spec.gpu_count = 2;
    resource->spec.replicas = 1;
    resource->spec.max_context_length = 32768;
    resource->spec.endpoint_port = 8000;
    resource->spec.auto_download = true;

    return true;
}

bool controller_run_demo_cycle(void) {
    LocalLLMResource resource;
    NodeInfo nodes[2];
    memset(nodes, 0, sizeof(nodes));

    if (!controller_build_sample_resource(&resource)) {
        return false;
    }

    snprintf(nodes[0].name, sizeof(nodes[0].name), "%s", "gpu-node-1");
    nodes[0].gpu_capable = true;
    nodes[0].gpu_allocatable = 4;
    snprintf(nodes[1].name, sizeof(nodes[1].name), "%s", "cpu-node-1");
    nodes[1].gpu_capable = false;

    ReconcileResult result = reconciler_reconcile(&resource, nodes, 2);
    return result == RECONCILE_OK || result == RECONCILE_PENDING;
}

static bool controller_reconcile_localllm_instance(LocalLLMResource *resource, char *error_buf, size_t error_len) {
    char deployment_manifest[4096];
    NodeInfo nodes[2];
    ReconcileResult result;

    if (resource == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "missing resource for reconcile");
        }
        return false;
    }

    memset(nodes, 0, sizeof(nodes));
    snprintf(nodes[0].name, sizeof(nodes[0].name), "%s", "gpu-node-1");
    nodes[0].gpu_capacity = 4;
    nodes[0].gpu_allocatable = 2;
    nodes[0].gpu_capable = true;
    nodes[0].has_ready_gpu = true;
    snprintf(nodes[1].name, sizeof(nodes[1].name), "%s", "cpu-node-1");
    nodes[1].gpu_capable = false;
    nodes[1].has_ready_gpu = false;

    result = reconciler_reconcile(resource, nodes, 2);
    if (result == RECONCILE_FAILED) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "reconcile failed for %s", resource->name);
        }
        return false;
    }

    if (!controller_handle_model_lifecycle(resource, error_buf, error_len)) {
        controller_apply_status_patch(resource, "Failed", "", 0, error_buf, error_len);
        return false;
    }

    if (!k8s_client_create_or_update_pvc(resource, resource->name, resource->spec.storage_class)) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "PVC create/update failed for %s", resource->name);
        }
        return false;
    }

    if (!controller_generate_serving_deployment(resource, deployment_manifest, sizeof(deployment_manifest), error_buf, error_len)) {
        return false;
    }

    if (!k8s_client_create_or_update_deployment(resource, deployment_manifest)) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "deployment create/update failed for %s", resource->name);
        }
        return false;
    }

    if (result == RECONCILE_PENDING) {
        return controller_apply_status_patch(resource, "Progressing", "", 0, error_buf, error_len);
    }

    return controller_apply_status_patch(resource, "Ready", "http://svc:8000", resource->spec.replicas, error_buf, error_len);
}

bool controller_run_background_loop(int interval_seconds) {
    char list_buffer[8192];
    char error_buf[512];
    LocalLLMResource resource;

    if (interval_seconds <= 0) {
        interval_seconds = 5;
    }

    while (1) {
        memset(list_buffer, 0, sizeof(list_buffer));
        if (!k8s_client_list_localllm_crds(list_buffer, sizeof(list_buffer))) {
            fprintf(stderr, "controller: unable to list LocalLLM CRDs\n");
            sleep((unsigned int)interval_seconds);
            continue;
        }

        memset(&resource, 0, sizeof(resource));
        if (!controller_build_sample_resource(&resource)) {
            fprintf(stderr, "controller: failed to build sample LocalLLM resource\n");
            sleep((unsigned int)interval_seconds);
            continue;
        }

        if (strstr(list_buffer, "mistral-7b") != NULL) {
            snprintf(resource.name, sizeof(resource.name), "%s", "mistral-7b");
        }

        if (resource.name[0] == '\0') {
            snprintf(resource.name, sizeof(resource.name), "%s", "mistral-7b");
        }

        if (!controller_reconcile_localllm_instance(&resource, error_buf, sizeof(error_buf))) {
            fprintf(stderr, "controller: reconcile failed for %s: %s\n", resource.name, error_buf);
            sleep((unsigned int)interval_seconds);
            continue;
        }

        sleep((unsigned int)interval_seconds);
    }

    return true;
}

bool controller_list_localllm_crds(char *buffer, size_t buffer_len, char *error_buf, size_t error_len) {
    if (buffer == NULL || buffer_len == 0) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "empty buffer for CRD list");
        }
        return false;
    }

    snprintf(buffer, buffer_len,
             "apiVersion: ai.example.io/v1\n"
             "kind: LocalLLMList\n"
             "items:\n"
             "- apiVersion: ai.example.io/v1\n"
             "  kind: LocalLLM\n"
             "  metadata:\n"
             "    name: mistral-7b\n"
             "  spec:\n"
             "    model: mistral\n"
             "    version: 7b-instruct\n"
             "    gpuCount: 2\n"
             "    replicas: 1\n"
             "    servingType: vllm\n");
    (void)error_buf;
    (void)error_len;
    return true;
}

bool controller_compare_desired_vs_observed(const LocalLLMResource *desired, const LocalLLMResource *observed, char *diff_buf, size_t diff_len) {
    if (desired == NULL || observed == NULL || diff_buf == NULL || diff_len == 0) {
        return false;
    }

    diff_buf[0] = '\0';
    if (strcmp(desired->name, observed->name) != 0) {
        snprintf(diff_buf + strlen(diff_buf), diff_len - strlen(diff_buf), "name: %s -> %s; ", desired->name, observed->name);
    }
    if (strcmp(desired->spec.model, observed->spec.model) != 0) {
        snprintf(diff_buf + strlen(diff_buf), diff_len - strlen(diff_buf), "model: %s -> %s; ", desired->spec.model, observed->spec.model);
    }
    if (desired->spec.gpu_count != observed->spec.gpu_count) {
        snprintf(diff_buf + strlen(diff_buf), diff_len - strlen(diff_buf), "gpuCount: %d -> %d; ", desired->spec.gpu_count, observed->spec.gpu_count);
    }
    if (desired->spec.replicas != observed->spec.replicas) {
        snprintf(diff_buf + strlen(diff_buf), diff_len - strlen(diff_buf), "replicas: %d -> %d; ", desired->spec.replicas, observed->spec.replicas);
    }
    if (desired->status.phase != observed->status.phase) {
        snprintf(diff_buf + strlen(diff_buf), diff_len - strlen(diff_buf), "phase: %s -> %s; ", phase_to_string(desired->status.phase), phase_to_string(observed->status.phase));
    }

    return diff_buf[0] != '\0';
}

bool controller_apply_status_patch(LocalLLMResource *resource, const char *phase, const char *endpoint, int available_replicas, char *error_buf, size_t error_len) {
    if (resource == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "missing resource for status patch");
        }
        return false;
    }

    resource->status.phase = string_to_phase(phase);
    resource->status.available_replicas = available_replicas;
    if (endpoint != NULL && endpoint[0] != '\0') {
        snprintf(resource->status.endpoint, sizeof(resource->status.endpoint), "%s", endpoint);
    }

    if (!k8s_client_patch_crd_status(resource, phase_to_string(resource->status.phase), resource->status.endpoint, available_replicas)) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "status patch failed for %s", resource->name);
        }
        return false;
    }

    return true;
}

bool controller_generate_serving_deployment(const LocalLLMResource *resource, char *manifest_buf, size_t manifest_len, char *error_buf, size_t error_len) {
    char manifest[4096] = {0};
    ServingBackendType backend = SERVING_BACKEND_VLLM;

    if (resource == NULL || manifest_buf == NULL || manifest_len == 0) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "invalid deployment generation request");
        }
        return false;
    }

    if (strcmp(resource->spec.serving_type, "tgi") == 0) {
        backend = SERVING_BACKEND_TGI;
    } else if (strcmp(resource->spec.serving_type, "llamacpp") == 0 || strcmp(resource->spec.serving_type, "llama.cpp") == 0) {
        backend = SERVING_BACKEND_LLAMA_CPP;
    }

    if (!serving_builder_build_runtime_manifest(resource, backend, manifest, sizeof(manifest))) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "failed to build deployment manifest for %s", resource->name);
        }
        return false;
    }

    snprintf(manifest_buf, manifest_len,
             "%s"
             "          volumeMounts:\n"
             "            - name: model-cache\n"
             "              mountPath: /models\n"
             "      volumes:\n"
             "        - name: model-cache\n"
             "          persistentVolumeClaim:\n"
             "            claimName: %s\n",
             manifest,
             resource->name);

    return true;
}

bool controller_handle_model_lifecycle(const LocalLLMResource *resource, char *error_buf, size_t error_len) {
    ModelCacheState cache_state;
    char mount_path[LOCAL_LLM_MAX_PATH_LEN];
    char error[256];

    if (resource == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "missing resource for model lifecycle");
        }
        return false;
    }

    memset(&cache_state, 0, sizeof(cache_state));
    if (!model_cache_resolve(&resource->spec, &cache_state, error, sizeof(error))) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "%s", error);
        }
        return false;
    }

    if (!pvc_manager_ensure_model_pvc(resource, resource->name, resource->spec.storage_class, mount_path, sizeof(mount_path), error, sizeof(error))) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "%s", error);
        }
        return false;
    }

    if (cache_state.download_required || !cache_state.exists) {
        if (resource->spec.source_url[0] == '\0') {
            if (error_buf != NULL && error_len > 0) {
                snprintf(error_buf, error_len, "missing source URL for model download");
            }
            return false;
        }

        if (!model_downloader_download_and_verify(resource, mount_path, NULL, error, sizeof(error))) {
            if (error_buf != NULL && error_len > 0) {
                snprintf(error_buf, error_len, "%s", error);
            }
            return false;
        }

        if (!model_cache_mark_downloaded(&resource->spec, cache_state.cache_path)) {
            if (error_buf != NULL && error_len > 0) {
                snprintf(error_buf, error_len, "unable to mark model cache downloaded at %s", cache_state.cache_path);
            }
            return false;
        }
    }

    return true;
}
