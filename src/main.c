#include "local_llm_operator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_usage(const char *prog) {
    printf("Usage: %s [--demo] [--once]\n", prog);
}

int main(int argc, char **argv) {
    bool demo_mode = false;
    bool once_mode = false;
    bool watch_mode = false;
    int interval_seconds = 5;

    config_init_default();
    config_apply_environment_overrides();
    logging_init(NULL);
    logging_log("main", "INFO", "Local LLM operator started");

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--demo") == 0) {
            demo_mode = true;
        } else if (strcmp(argv[i], "--once") == 0) {
            once_mode = true;
        } else if (strcmp(argv[i], "--watch") == 0 || strcmp(argv[i], "--loop") == 0) {
            watch_mode = true;
        } else if (strcmp(argv[i], "--interval") == 0 && i + 1 < argc) {
            interval_seconds = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }

    if (demo_mode || !once_mode) {
        LocalLLMResource resource;
        NodeInfo nodes[2];
        char service_yaml[512];

        memset(&resource, 0, sizeof(resource));
        controller_build_sample_resource(&resource);

        memset(nodes, 0, sizeof(nodes));
        snprintf(nodes[0].name, sizeof(nodes[0].name), "%s", "gpu-node-1");
        nodes[0].gpu_capacity = 4;
        nodes[0].gpu_allocatable = 2;
        nodes[0].gpu_capable = true;
        nodes[0].has_ready_gpu = true;

        snprintf(nodes[1].name, sizeof(nodes[1].name), "%s", "cpu-node-1");
        nodes[1].gpu_capacity = 0;
        nodes[1].gpu_allocatable = 0;
        nodes[1].gpu_capable = false;
        nodes[1].has_ready_gpu = false;

        ReconcileResult result = reconciler_reconcile(&resource, nodes, 2);
        if (service_builder_build_service_yaml(&resource, service_yaml, sizeof(service_yaml))) {
            printf("Service manifest:\n%s\n", service_yaml);
        }
        printf("Decision: %s\n", scheduler_plan_for_resource(&resource, nodes, 2).plan);
        printf("Reconcile status: %d\n", result);
    }

    if (watch_mode) {
        if (k8s_client_init(config_get_kubeconfig_path(), config_get_service_account_token_path(), config_get_cluster_url())) {
            controller_run_background_loop(interval_seconds);
            k8s_client_cleanup();
        }
        return 0;
    }

    if (k8s_client_init(config_get_kubeconfig_path(), config_get_service_account_token_path(), config_get_cluster_url())) {
        k8s_client_list_nodes();
        {
            LocalLLMResource resource;
            memset(&resource, 0, sizeof(resource));
            controller_build_sample_resource(&resource);
            k8s_client_patch_crd_status(&resource, "Progressing", "http://svc:8000", 1);
        }
        k8s_client_cleanup();
    }

    return 0;
}
