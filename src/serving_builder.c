#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

bool serving_builder_build_runtime_manifest(const LocalLLMResource *resource, ServingBackendType backend, char *buffer, size_t buffer_len) {
    const char *backend_name = "vllm";
    if (resource == NULL || buffer == NULL || buffer_len == 0) {
        return false;
    }

    if (backend == SERVING_BACKEND_TGI) {
        backend_name = "tgi";
    } else if (backend == SERVING_BACKEND_LLAMA_CPP) {
        backend_name = "llama.cpp";
    }

    snprintf(buffer, buffer_len,
             "apiVersion: apps/v1\n"
             "kind: Deployment\n"
             "metadata:\n"
             "  name: %s\n"
             "spec:\n"
             "  replicas: %d\n"
             "  selector:\n"
             "    matchLabels:\n"
             "      app: %s\n"
             "  template:\n"
             "    metadata:\n"
             "      labels:\n"
             "        app: %s\n"
             "    spec:\n"
             "      containers:\n"
             "        - name: %s\n"
             "          image: %s/%s:latest\n"
             "          ports:\n"
             "            - containerPort: %d\n"
             "          resources:\n"
             "            limits:\n"
             "              nvidia.com/gpu: %d\n",
             resource->name,
             resource->spec.replicas,
             resource->name,
             resource->name,
             backend_name,
             "ghcr.io",
             backend_name,
             resource->spec.endpoint_port,
             resource->spec.gpu_count);

    return true;
}
