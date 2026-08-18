#include "local_llm_operator.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

bool pvc_manager_ensure_model_pvc(const LocalLLMResource *resource, const char *pvc_name, const char *storage_class, char *mount_path, size_t mount_path_len, char *error_buf, size_t error_len) {
    char base_dir[LOCAL_LLM_MAX_PATH_LEN];
    if (resource == NULL || pvc_name == NULL || mount_path == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "invalid pvc request");
        }
        return false;
    }

    snprintf(base_dir, sizeof(base_dir), "%s", config_get_model_cache_root());
    snprintf(mount_path, mount_path_len, "%s/%s", base_dir, pvc_name);

    if (mkdir(base_dir, 0777) != 0 && errno != EEXIST) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "unable to create cache directory %s", base_dir);
        }
        return false;
    }

    if (mkdir(mount_path, 0777) != 0 && errno != EEXIST) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "unable to create mount path %s", mount_path);
        }
        return false;
    }

    (void)resource;
    (void)storage_class;
    return true;
}
