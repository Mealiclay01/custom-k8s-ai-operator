#include "local_llm_operator.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static void compute_model_key(const LocalLLMSpec *spec, char *buffer, size_t buffer_len) {
    snprintf(buffer, buffer_len, "%s-%s-%s-%d", spec->model, spec->version, spec->quantization, spec->gpu_count);
}

bool model_cache_resolve(const LocalLLMSpec *spec, ModelCacheState *cache_state, char *error_buf, size_t error_len) {
    char root[LOCAL_LLM_MAX_PATH_LEN];
    char key[256];

    if (spec == NULL || cache_state == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "invalid model cache request");
        }
        return false;
    }

    snprintf(root, sizeof(root), "%s", config_get_model_cache_root());
    compute_model_key(spec, key, sizeof(key));

    snprintf(cache_state->model_key, sizeof(cache_state->model_key), "%s", key);
    snprintf(cache_state->cache_path, sizeof(cache_state->cache_path), "%s/%s", root, key);
    cache_state->download_required = false;
    cache_state->exists = false;
    cache_state->is_valid = false;

    if (access(cache_state->cache_path, F_OK) == 0) {
        cache_state->exists = true;
        cache_state->is_valid = true;
    } else {
        cache_state->download_required = spec->auto_download;
    }

    return true;
}

bool model_cache_mark_downloaded(const LocalLLMSpec *spec, const char *cache_path) {
    (void)spec;
    if (cache_path == NULL || cache_path[0] == '\0') {
        return false;
    }

    return mkdir(cache_path, 0777) == 0 || errno == EEXIST;
}

bool model_cache_check_integrity(const char *cache_path, const char *checksum, char *error_buf, size_t error_len) {
    (void)checksum;
    if (cache_path == NULL || cache_path[0] == '\0') {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "missing cache path");
        }
        return false;
    }

    if (access(cache_path, F_OK) == 0) {
        return true;
    }

    if (error_buf != NULL && error_len > 0) {
        snprintf(error_buf, error_len, "cache missing at %s", cache_path);
    }
    return false;
}
