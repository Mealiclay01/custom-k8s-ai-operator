#include "local_llm_operator.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

static char g_kubeconfig_path[256] = "/root/.kube/config";
static char g_cluster_url[256] = "https://kubernetes.default.svc";
static char g_service_account_token_path[256] = "/var/run/secrets/kubernetes.io/serviceaccount/token";
static char g_model_cache_root[256] = "/var/lib/local-llm-models";
static char g_namespace[128] = "default";

static void config_select_model_cache_root(void) {
    if (mkdir(g_model_cache_root, 0777) == 0 || errno == EEXIST) {
        return;
    }
    snprintf(g_model_cache_root, sizeof(g_model_cache_root), "%s", "/tmp/local-llm-models");
    mkdir(g_model_cache_root, 0777);
}

void config_init_default(void) {
    memset(g_kubeconfig_path, 0, sizeof(g_kubeconfig_path));
    memset(g_cluster_url, 0, sizeof(g_cluster_url));
    memset(g_service_account_token_path, 0, sizeof(g_service_account_token_path));
    memset(g_model_cache_root, 0, sizeof(g_model_cache_root));

    snprintf(g_kubeconfig_path, sizeof(g_kubeconfig_path), "%s", "/root/.kube/config");
    snprintf(g_cluster_url, sizeof(g_cluster_url), "%s", "https://kubernetes.default.svc");
    snprintf(g_service_account_token_path, sizeof(g_service_account_token_path), "%s", "/var/run/secrets/kubernetes.io/serviceaccount/token");
    snprintf(g_model_cache_root, sizeof(g_model_cache_root), "%s", "/var/lib/local-llm-models");
    snprintf(g_namespace, sizeof(g_namespace), "%s", "default");
    config_select_model_cache_root();
}

bool config_apply_environment_overrides(void) {
    const char *value;

    value = getenv("KUBECONFIG");
    if (value != NULL && value[0] != '\0') {
        snprintf(g_kubeconfig_path, sizeof(g_kubeconfig_path), "%s", value);
    }

    value = getenv("K8S_CLUSTER_URL");
    if (value != NULL && value[0] != '\0') {
        snprintf(g_cluster_url, sizeof(g_cluster_url), "%s", value);
    }

    value = getenv("K8S_SERVICE_ACCOUNT_TOKEN");
    if (value != NULL && value[0] != '\0') {
        snprintf(g_service_account_token_path, sizeof(g_service_account_token_path), "%s", value);
    }

    value = getenv("LOCAL_LLM_MODEL_CACHE_ROOT");
    if (value != NULL && value[0] != '\0') {
        snprintf(g_model_cache_root, sizeof(g_model_cache_root), "%s", value);
    }

    value = getenv("LOCAL_LLM_NAMESPACE");
    if (value == NULL || value[0] == '\0') {
        value = getenv("K8S_NAMESPACE");
    }
    if (value != NULL && value[0] != '\0') {
        snprintf(g_namespace, sizeof(g_namespace), "%s", value);
    }

    return true;
}

char *config_get_kubeconfig_path(void) {
    return g_kubeconfig_path;
}

char *config_get_cluster_url(void) {
    return g_cluster_url;
}

char *config_get_service_account_token_path(void) {
    return g_service_account_token_path;
}

char *config_get_model_cache_root(void) {
    return g_model_cache_root;
}

char *config_get_namespace(void) {
    return g_namespace;
}
