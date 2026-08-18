#include "local_llm_operator.h"
#include "cJSON.h"

#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool g_initialized = false;
static char g_kubeconfig_path[256] = {0};
static char g_token_path[256] = {0};
static char g_api_server_url[256] = {0};

static const char *namespace_for_requests(void) {
    const char *ns = config_get_namespace();
    return (ns != NULL && ns[0] != '\0') ? ns : "default";
}

static size_t http_write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total = size * nmemb;
    char *buffer = (char *)userp;
    size_t used = strlen(buffer);

    if (used + total + 1 < 4096) {
        memcpy(buffer + used, contents, total);
        buffer[used + total] = '\0';
    }

    return total;
}

static bool read_token_file(const char *path, char *buffer, size_t buffer_len) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return false;
    }

    if (fgets(buffer, (int)buffer_len, fp) == NULL) {
        fclose(fp);
        return false;
    }

    fclose(fp);
    return true;
}

static bool http_request(const char *method, const char *path, const char *body, char *response, size_t response_len) {
    CURL *curl;
    CURLcode res;
    struct curl_slist *headers = NULL;
    char auth_header[512];
    char token[512] = {0};
    char url[512];

    if (!g_initialized || response == NULL || response_len == 0) {
        return false;
    }

    memset(response, 0, response_len);
    if (!read_token_file(g_token_path, token, sizeof(token))) {
        snprintf(token, sizeof(token), "%s", "demo-token");
    }

    snprintf(url, sizeof(url), "%s%s", g_api_server_url, path);
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", token);

    curl = curl_easy_init();
    if (!curl) {
        return false;
    }

    headers = curl_slist_append(headers, auth_header);
    if (strcmp(method, "PATCH") == 0) {
        headers = curl_slist_append(headers, "Content-Type: application/merge-patch+json");
    } else if (body != NULL && body[0] != '\0') {
        headers = curl_slist_append(headers, "Content-Type: application/json");
    }
    headers = curl_slist_append(headers, "Accept: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    if (body != NULL && body[0] != '\0') {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body);
    }

    res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    return res == CURLE_OK;
}

bool k8s_client_init(const char *kubeconfig_path, const char *token_path, const char *api_server_url) {
    if (kubeconfig_path != NULL && kubeconfig_path[0] != '\0') {
        snprintf(g_kubeconfig_path, sizeof(g_kubeconfig_path), "%s", kubeconfig_path);
    }
    if (token_path != NULL && token_path[0] != '\0') {
        snprintf(g_token_path, sizeof(g_token_path), "%s", token_path);
    }
    if (api_server_url != NULL && api_server_url[0] != '\0') {
        snprintf(g_api_server_url, sizeof(g_api_server_url), "%s", api_server_url);
    }

    g_initialized = g_api_server_url[0] != '\0';
    return g_initialized;
}

void k8s_client_cleanup(void) {
    g_initialized = false;
    g_kubeconfig_path[0] = '\0';
    g_token_path[0] = '\0';
    g_api_server_url[0] = '\0';
}

bool k8s_client_list_nodes(void) {
    char response[4096] = {0};
    if (!http_request("GET", "/api/v1/nodes", NULL, response, sizeof(response))) {
        return false;
    }
    
    cJSON *root = cJSON_Parse(response);
    if (root == NULL) return false;
    cJSON *kind = cJSON_GetObjectItemCaseSensitive(root, "kind");
    bool is_node_list = kind && cJSON_IsString(kind) && strcmp(kind->valuestring, "NodeList") == 0;
    cJSON_Delete(root);
    return is_node_list;
}

bool k8s_client_list_localllm_crds(char *response, size_t response_len) {
    char path[512];
    const char *ns = namespace_for_requests();
    if (response == NULL || response_len == 0) {
        return false;
    }

    snprintf(path, sizeof(path), "/apis/ai.example.io/v1/namespaces/%s/localllms", ns);
    memset(response, 0, response_len);
    if (!http_request("GET", path, NULL, response, response_len)) {
        return false;
    }
    return response[0] != '\0';
}

bool k8s_client_create_or_update_service(const LocalLLMResource *resource) {
    char response[4096] = {0};
    char path[512];
    const char *ns = namespace_for_requests();
    if (!resource) return false;

    snprintf(path, sizeof(path), "/api/v1/namespaces/%s/services", ns);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "apiVersion", "v1");
    cJSON_AddStringToObject(root, "kind", "Service");

    cJSON *metadata = cJSON_CreateObject();
    cJSON_AddStringToObject(metadata, "name", resource->name);
    cJSON_AddItemToObject(root, "metadata", metadata);

    cJSON *spec = cJSON_CreateObject();
    cJSON *selector = cJSON_CreateObject();
    cJSON_AddStringToObject(selector, "app", resource->name);
    cJSON_AddItemToObject(spec, "selector", selector);

    cJSON *ports = cJSON_CreateArray();
    cJSON *portObj = cJSON_CreateObject();
    cJSON_AddNumberToObject(portObj, "port", resource->spec.endpoint_port);
    cJSON_AddNumberToObject(portObj, "targetPort", resource->spec.endpoint_port);
    cJSON_AddItemToArray(ports, portObj);
    cJSON_AddItemToObject(spec, "ports", ports);
    cJSON_AddItemToObject(root, "spec", spec);

    char *body = cJSON_PrintUnformatted(root);
    bool ret = http_request("POST", path, body, response, sizeof(response));

    free(body);
    cJSON_Delete(root);
    return ret;
}

bool k8s_client_create_or_update_pod(const LocalLLMResource *resource) {
    char response[4096] = {0};
    char path[512];
    const char *ns = namespace_for_requests();
    if (!resource) return false;

    snprintf(path, sizeof(path), "/api/v1/namespaces/%s/pods", ns);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "apiVersion", "v1");
    cJSON_AddStringToObject(root, "kind", "Pod");

    cJSON *metadata = cJSON_CreateObject();
    cJSON_AddStringToObject(metadata, "name", resource->name);
    cJSON_AddItemToObject(root, "metadata", metadata);

    cJSON *spec = cJSON_CreateObject();
    cJSON *containers = cJSON_CreateArray();
    cJSON *container = cJSON_CreateObject();
    cJSON_AddStringToObject(container, "name", "llm");
    cJSON_AddStringToObject(container, "image", "vllm/vllm-openai:latest");

    cJSON *ports = cJSON_CreateArray();
    cJSON *portObj = cJSON_CreateObject();
    cJSON_AddNumberToObject(portObj, "containerPort", resource->spec.endpoint_port);
    cJSON_AddItemToArray(ports, portObj);
    cJSON_AddItemToObject(container, "ports", ports);

    cJSON *resources = cJSON_CreateObject();
    cJSON *limits = cJSON_CreateObject();
    cJSON_AddNumberToObject(limits, "nvidia.com/gpu", resource->spec.gpu_count);
    cJSON_AddItemToObject(resources, "limits", limits);
    cJSON_AddItemToObject(container, "resources", resources);

    cJSON_AddItemToArray(containers, container);
    cJSON_AddItemToObject(spec, "containers", containers);
    cJSON_AddItemToObject(root, "spec", spec);

    char *body = cJSON_PrintUnformatted(root);
    bool ret = http_request("POST", path, body, response, sizeof(response));

    free(body);
    cJSON_Delete(root);
    return ret;
}

bool k8s_client_create_or_update_pvc(const LocalLLMResource *resource, const char *pvc_name, const char *storage_class) {
    char response[4096] = {0};
    char path[512];
    const char *ns = namespace_for_requests();
    const char *effective_name = pvc_name != NULL && pvc_name[0] != '\0' ? pvc_name : (resource != NULL ? resource->name : "model-pvc");
    const char *effective_storage = storage_class != NULL && storage_class[0] != '\0' ? storage_class : "standard";
    const char *access_mode = resource != NULL && resource->spec.access_mode[0] != '\0' ? resource->spec.access_mode : "ReadWriteOnce";

    if (!resource) return false;

    snprintf(path, sizeof(path), "/api/v1/namespaces/%s/persistentvolumeclaims", ns);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "apiVersion", "v1");
    cJSON_AddStringToObject(root, "kind", "PersistentVolumeClaim");

    cJSON *metadata = cJSON_CreateObject();
    cJSON_AddStringToObject(metadata, "name", effective_name);
    cJSON_AddItemToObject(root, "metadata", metadata);

    cJSON *spec = cJSON_CreateObject();
    cJSON *accessModes = cJSON_CreateArray();
    cJSON_AddItemToArray(accessModes, cJSON_CreateString(access_mode));
    cJSON_AddItemToObject(spec, "accessModes", accessModes);
    cJSON_AddStringToObject(spec, "storageClassName", effective_storage);

    cJSON *resources = cJSON_CreateObject();
    cJSON *requests = cJSON_CreateObject();
    cJSON_AddStringToObject(requests, "storage", "20Gi");
    cJSON_AddItemToObject(resources, "requests", requests);
    cJSON_AddItemToObject(spec, "resources", resources);
    cJSON_AddItemToObject(root, "spec", spec);

    char *body = cJSON_PrintUnformatted(root);
    bool ret = http_request("POST", path, body, response, sizeof(response));

    free(body);
    cJSON_Delete(root);
    return ret;
}

bool k8s_client_create_or_update_deployment(const LocalLLMResource *resource, const char *manifest_yaml) {
    char response[4096] = {0};
    char path[512];
    const char *ns = namespace_for_requests();

    if (resource == NULL || manifest_yaml == NULL || manifest_yaml[0] == '\0') {
        return false;
    }

    snprintf(path, sizeof(path), "/apis/apps/v1/namespaces/%s/deployments", ns);
    return http_request("POST", path, manifest_yaml, response, sizeof(response));
}

bool k8s_client_patch_status(const LocalLLMResource *resource) {
    char response[4096] = {0};
    char path[512];
    const char *ns = namespace_for_requests();
    const char *name = resource != NULL && resource->name[0] != '\0' ? resource->name : "mistral-7b";

    snprintf(path, sizeof(path), "/apis/ai.example.io/v1/namespaces/%s/localllms/%s/status", ns, name);

    cJSON *root = cJSON_CreateObject();
    cJSON *status = cJSON_CreateObject();
    cJSON_AddStringToObject(status, "phase", "Ready");
    cJSON_AddNumberToObject(status, "observedGeneration", 1);
    cJSON_AddNumberToObject(status, "availableReplicas", 1);
    cJSON_AddStringToObject(status, "endpoint", "http://svc:8000");
    cJSON_AddItemToObject(root, "status", status);

    char *body = cJSON_PrintUnformatted(root);
    bool ret = http_request("PATCH", path, body, response, sizeof(response));

    free(body);
    cJSON_Delete(root);
    return ret;
}

bool k8s_client_patch_crd_status(const LocalLLMResource *resource, const char *phase, const char *endpoint, int available_replicas) {
    char response[4096] = {0};
    char path[512];
    const char *ns = namespace_for_requests();
    const char *name = resource != NULL && resource->name[0] != '\0' ? resource->name : "mistral-7b";
    const char *phase_value = phase != NULL && phase[0] != '\0' ? phase : "Pending";
    const char *endpoint_value = endpoint != NULL && endpoint[0] != '\0' ? endpoint : "";

    if (resource == NULL) return false;

    snprintf(path, sizeof(path), "/apis/ai.example.io/v1/namespaces/%s/localllms/%s/status", ns, name);

    cJSON *root = cJSON_CreateObject();
    cJSON *status = cJSON_CreateObject();
    cJSON_AddStringToObject(status, "phase", phase_value);
    cJSON_AddNumberToObject(status, "observedGeneration", (double)resource->status.observed_generation);
    cJSON_AddNumberToObject(status, "availableReplicas", available_replicas);
    if (endpoint_value[0] != '\0') {
        cJSON_AddStringToObject(status, "endpoint", endpoint_value);
    }
    cJSON_AddItemToObject(root, "status", status);

    char *body = cJSON_PrintUnformatted(root);
    bool ret = http_request("PATCH", path, body, response, sizeof(response));

    free(body);
    cJSON_Delete(root);
    return ret;
}

bool k8s_client_watch_resources(const char *resource_kind, int interval_seconds) {
    char path[512];
    char response[4096] = {0};
    const char *kind = resource_kind != NULL && resource_kind[0] != '\0' ? resource_kind : "localllms";
    const char *ns = namespace_for_requests();

    if (!g_initialized) {
        return false;
    }

    if (strcmp(kind, "localllms") == 0 || strcmp(kind, "LocalLLM") == 0) {
        snprintf(path, sizeof(path), "/apis/ai.example.io/v1/namespaces/%s/localllms?watch=true", ns);
    } else if (strcmp(kind, "pods") == 0 || strcmp(kind, "Pod") == 0) {
        snprintf(path, sizeof(path), "/api/v1/namespaces/%s/pods?watch=true", ns);
    } else if (strcmp(kind, "services") == 0 || strcmp(kind, "Service") == 0) {
        snprintf(path, sizeof(path), "/api/v1/namespaces/%s/services?watch=true", ns);
    } else {
        snprintf(path, sizeof(path), "/api/v1/%s?watch=true", kind);
    }

    if (interval_seconds <= 0) {
        return http_request("GET", path, NULL, response, sizeof(response));
    }

    for (;;) {
        if (!http_request("GET", path, NULL, response, sizeof(response))) {
            return false;
        }
        printf("[watch] %s tick: %s\n", kind, response[0] != '\0' ? response : "<empty>");
        sleep((unsigned int)interval_seconds);
    }
}
