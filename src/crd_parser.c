#include "local_llm_operator.h"
#include "cJSON.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void safe_string_copy(char *dest, size_t dest_size, const cJSON *item) {
    if (item != NULL && cJSON_IsString(item) && item->valuestring != NULL) {
        snprintf(dest, dest_size, "%s", item->valuestring);
    }
}

bool crd_parse_spec(const char *json_text, LocalLLMSpec *spec, char *error_buf, size_t error_len) {
    if (json_text == NULL || spec == NULL) {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "null input");
        return false;
    }

    memset(spec, 0, sizeof(*spec));
    cJSON *root = cJSON_Parse(json_text);
    if (root == NULL) {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "invalid JSON");
        return false;
    }

    cJSON *spec_obj = cJSON_GetObjectItemCaseSensitive(root, "spec");
    if (spec_obj == NULL) {
        spec_obj = root; 
    }

    safe_string_copy(spec->model, sizeof(spec->model), cJSON_GetObjectItemCaseSensitive(spec_obj, "model"));
    safe_string_copy(spec->version, sizeof(spec->version), cJSON_GetObjectItemCaseSensitive(spec_obj, "modelVersion"));
    safe_string_copy(spec->serving_type, sizeof(spec->serving_type), cJSON_GetObjectItemCaseSensitive(spec_obj, "servingType"));
    safe_string_copy(spec->quantization, sizeof(spec->quantization), cJSON_GetObjectItemCaseSensitive(spec_obj, "quantization"));
    safe_string_copy(spec->storage_class, sizeof(spec->storage_class), cJSON_GetObjectItemCaseSensitive(spec_obj, "storageClass"));
    safe_string_copy(spec->access_mode, sizeof(spec->access_mode), cJSON_GetObjectItemCaseSensitive(spec_obj, "accessMode"));

    cJSON *gpuCount = cJSON_GetObjectItemCaseSensitive(spec_obj, "gpuCount");
    if (cJSON_IsNumber(gpuCount)) spec->gpu_count = gpuCount->valueint;

    cJSON *replicas = cJSON_GetObjectItemCaseSensitive(spec_obj, "replicas");
    if (cJSON_IsNumber(replicas)) spec->replicas = replicas->valueint;

    cJSON *maxContextLength = cJSON_GetObjectItemCaseSensitive(spec_obj, "maxContextLength");
    if (cJSON_IsNumber(maxContextLength)) spec->max_context_length = maxContextLength->valueint;

    cJSON *autoDownload = cJSON_GetObjectItemCaseSensitive(spec_obj, "autoDownload");
    if (cJSON_IsBool(autoDownload)) spec->auto_download = cJSON_IsTrue(autoDownload);

    cJSON *endpoint = cJSON_GetObjectItemCaseSensitive(spec_obj, "endpoint");
    if (cJSON_IsObject(endpoint)) {
        cJSON *port = cJSON_GetObjectItemCaseSensitive(endpoint, "port");
        if (cJSON_IsNumber(port)) spec->endpoint_port = port->valueint;
        safe_string_copy(spec->endpoint_type, sizeof(spec->endpoint_type), cJSON_GetObjectItemCaseSensitive(endpoint, "type"));
    }

    cJSON_Delete(root);

    return crd_validate_spec(spec, error_buf, error_len);
}

bool crd_validate_spec(const LocalLLMSpec *spec, char *error_buf, size_t error_len) {
    if (spec == NULL) {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "spec is null");
        return false;
    }

    if (spec->model[0] == '\0') {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "model is required");
        return false;
    }

    if (spec->gpu_count <= 0 || spec->gpu_count > 8) {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "gpuCount must be between 1 and 8");
        return false;
    }

    if (spec->replicas <= 0 || spec->replicas > 10) {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "replicas must be between 1 and 10");
        return false;
    }

    if (spec->endpoint_port <= 0 || spec->endpoint_port > 65535) {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "endpoint port is invalid");
        return false;
    }

    if (spec->serving_type[0] == '\0') {
        if (error_buf != NULL && error_len > 0) snprintf(error_buf, error_len, "servingType is required");
        return false;
    }

    return true;
}
