#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

int test_crd_parser(void) {
    const char *json = "{\n"
                      "  \"model\": \"mistral\",\n"
                      "  \"modelVersion\": \"7b-instruct\",\n"
                      "  \"gpuCount\": 2,\n"
                      "  \"replicas\": 1,\n"
                      "  \"maxContextLength\": 32768,\n"
                      "  \"autoDownload\": true,\n"
                      "  \"servingType\": \"vllm\",\n"
                      "  \"quantization\": \"fp16\",\n"
                      "  \"storageClass\": \"fast-ssd\",\n"
                      "  \"accessMode\": \"readWriteMany\",\n"
                      "  \"endpoint\": {\n"
                      "    \"type\": \"ClusterIP\",\n"
                      "    \"port\": 8000\n"
                      "  }\n"
                      "}";

    LocalLLMSpec spec;
    char err[128] = {0};
    if (!crd_parse_spec(json, &spec, err, sizeof(err))) {
        fprintf(stderr, "Failed to parse valid CRD: %s\n", err);
        return 1;
    }

    if (strcmp(spec.model, "mistral") != 0) {
        fprintf(stderr, "model mismatch\n");
        return 2;
    }

    if (spec.gpu_count != 2 || spec.replicas != 1 || spec.endpoint_port != 8000) {
        fprintf(stderr, "CRD numeric fields not parsed correctly\n");
        return 3;
    }

    return 0;
}
