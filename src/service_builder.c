#include "local_llm_operator.h"

#include <stdio.h>
#include <string.h>

bool service_builder_build_service_yaml(const LocalLLMResource *resource, char *buffer, size_t buffer_len) {
    if (resource == NULL || buffer == NULL || buffer_len == 0) {
        return false;
    }

    snprintf(buffer, buffer_len,
             "apiVersion: v1\n"
             "kind: Service\n"
             "metadata:\n"
             "  name: %s\n"
             "spec:\n"
             "  selector:\n"
             "    app: %s\n"
             "  ports:\n"
             "    - port: %d\n"
             "      targetPort: %d\n"
             "      protocol: TCP\n",
             resource->name,
             resource->name,
             resource->spec.endpoint_port,
             resource->spec.endpoint_port);

    return true;
}
