#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

int test_config(void) {
    char root[256];
    config_init_default();
    snprintf(root, sizeof(root), "%s", config_get_model_cache_root());

    if (root[0] == '\0' || (strcmp(root, "/var/lib/local-llm-models") != 0 && strcmp(root, "/tmp/local-llm-models") != 0)) {
        fprintf(stderr, "model cache root mismatch: %s\n", root);
        return 1;
    }

    if (strcmp(config_get_cluster_url(), "https://kubernetes.default.svc") != 0) {
        fprintf(stderr, "cluster url mismatch\n");
        return 2;
    }

    return 0;
}
