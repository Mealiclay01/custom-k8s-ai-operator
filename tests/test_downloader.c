#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

int test_downloader(void) {
    LocalLLMResource resource;
    char error[256];
    char dir[LOCAL_LLM_MAX_PATH_LEN];

    memset(&resource, 0, sizeof(resource));
    snprintf(resource.name, sizeof(resource.name), "%s", "mistral-7b");
    snprintf(resource.spec.model, sizeof(resource.spec.model), "%s", "mistral");
    snprintf(resource.spec.version, sizeof(resource.spec.version), "%s", "7b-instruct");
    snprintf(resource.spec.source_url, sizeof(resource.spec.source_url), "%s", "https://example.invalid/model.bin");

    snprintf(dir, sizeof(dir), "%s/test-model-cache", "/tmp");
    if (!model_downloader_download_and_verify(&resource, dir, NULL, error, sizeof(error))) {
        fprintf(stderr, "download verify helper failed as expected with invalid source: %s\n", error);
    }
    return 0;
}
