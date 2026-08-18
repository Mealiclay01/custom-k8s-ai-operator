#include "local_llm_operator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int test_model_cache(void) {
    char temp_root[256];
    LocalLLMSpec spec;
    ModelCacheState cache_state;

    snprintf(temp_root, sizeof(temp_root), "%s/local-llm-test-cache", "/tmp");
    setenv("LOCAL_LLM_MODEL_CACHE_ROOT", temp_root, 1);
    config_init_default();
    config_apply_environment_overrides();

    memset(&spec, 0, sizeof(spec));
    snprintf(spec.model, sizeof(spec.model), "%s", "mistral");
    snprintf(spec.version, sizeof(spec.version), "%s", "7b-instruct");
    snprintf(spec.quantization, sizeof(spec.quantization), "%s", "fp16");
    spec.gpu_count = 2;
    spec.auto_download = true;

    memset(&cache_state, 0, sizeof(cache_state));
    if (!model_cache_resolve(&spec, &cache_state, NULL, 0)) {
        fprintf(stderr, "model cache resolution failed\n");
        return 1;
    }

    if (cache_state.model_key[0] == '\0') {
        fprintf(stderr, "cache key should not be empty\n");
        return 2;
    }

    if (strstr(cache_state.cache_path, "/tmp") == NULL) {
        fprintf(stderr, "cache path root is incorrect: %s\n", cache_state.cache_path);
        return 3;
    }

    return 0;
}
