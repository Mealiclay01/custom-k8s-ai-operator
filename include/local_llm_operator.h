#ifndef LOCAL_LLM_OPERATOR_H
#define LOCAL_LLM_OPERATOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LOCAL_LLM_MAX_NAME_LEN 128
#define LOCAL_LLM_MAX_MODEL_LEN 128
#define LOCAL_LLM_MAX_VERSION_LEN 64
#define LOCAL_LLM_MAX_PATH_LEN 512
#define LOCAL_LLM_MAX_REASON_LEN 256
#define LOCAL_LLM_MAX_CONDITION_COUNT 12

typedef enum {
    STATUS_PHASE_PENDING = 0,
    STATUS_PHASE_PROGRESSING,
    STATUS_PHASE_READY,
    STATUS_PHASE_DEGRADED,
    STATUS_PHASE_FAILED
} StatusPhase;

typedef enum {
    CONDITION_AVAILABLE = 0,
    CONDITION_PROGRESSING,
    CONDITION_DEGRADED,
    CONDITION_STORAGE_READY,
    CONDITION_MODEL_DOWNLOADED,
    CONDITION_PODS_SCHEDULED,
    CONDITION_READY,
    CONDITION_FAILED
} ConditionType;

typedef struct {
    ConditionType type;
    bool status;
    char reason[LOCAL_LLM_MAX_REASON_LEN];
    char message[256];
} Condition;

typedef struct {
    StatusPhase phase;
    Condition conditions[LOCAL_LLM_MAX_CONDITION_COUNT];
    size_t condition_count;
    uint64_t observed_generation;
    int available_replicas;
    int desired_replicas;
    bool storage_ready;
    bool model_downloaded;
    bool pods_scheduled;
    char endpoint[256];
    char error_reason[LOCAL_LLM_MAX_REASON_LEN];
} LocalLLMStatus;

typedef struct {
    char name[LOCAL_LLM_MAX_NAME_LEN];
    char model[LOCAL_LLM_MAX_MODEL_LEN];
    char version[LOCAL_LLM_MAX_VERSION_LEN];
    int gpu_count;
    int replicas;
    int max_context_length;
    char storage_class[64];
    char access_mode[32];
    char serving_type[32];
    char quantization[32];
    bool auto_download;
    int endpoint_port;
    char endpoint_type[32];
    char source_url[512];
    char secret_name[128];
} LocalLLMSpec;

typedef struct {
    char name[LOCAL_LLM_MAX_NAME_LEN];
    LocalLLMSpec spec;
    LocalLLMStatus status;
} LocalLLMResource;

typedef struct {
    char name[128];
    int gpu_capacity;
    int gpu_allocatable;
    int cpu_cores;
    bool gpu_capable;
    bool has_ready_gpu;
    char instance_type[64];
} NodeInfo;

typedef struct {
    char model_key[256];
    char cache_path[LOCAL_LLM_MAX_PATH_LEN];
    bool exists;
    bool is_valid;
    bool download_required;
} ModelCacheState;

typedef enum {
    RECONCILE_OK = 0,
    RECONCILE_PENDING,
    RECONCILE_DEGRADED,
    RECONCILE_FAILED
} ReconcileResult;

typedef enum {
    SERVING_BACKEND_VLLM = 0,
    SERVING_BACKEND_TGI,
    SERVING_BACKEND_LLAMA_CPP
} ServingBackendType;

typedef struct {
    int gpu_count;
    int node_count;
    int pods_ready;
    int pending_reason;
    char plan[128];
} SchedulingDecision;

void config_init_default(void);
bool config_apply_environment_overrides(void);
char *config_get_kubeconfig_path(void);
char *config_get_cluster_url(void);
char *config_get_service_account_token_path(void);
char *config_get_model_cache_root(void);
char *config_get_namespace(void);

void logging_init(const char *log_file);
void logging_log(const char *component, const char *level, const char *message);

bool k8s_client_init(const char *kubeconfig_path, const char *token_path, const char *api_server_url);
void k8s_client_cleanup(void);
bool k8s_client_list_nodes(void);
bool k8s_client_list_localllm_crds(char *response, size_t response_len);
bool k8s_client_create_or_update_service(const LocalLLMResource *resource);
bool k8s_client_create_or_update_pod(const LocalLLMResource *resource);
bool k8s_client_create_or_update_pvc(const LocalLLMResource *resource, const char *pvc_name, const char *storage_class);
bool k8s_client_create_or_update_deployment(const LocalLLMResource *resource, const char *manifest_yaml);
bool k8s_client_patch_status(const LocalLLMResource *resource);
bool k8s_client_patch_crd_status(const LocalLLMResource *resource, const char *phase, const char *endpoint, int available_replicas);
bool k8s_client_watch_resources(const char *resource_kind, int interval_seconds);

bool crd_parse_spec(const char *json_text, LocalLLMSpec *spec, char *error_buf, size_t error_len);
bool crd_validate_spec(const LocalLLMSpec *spec, char *error_buf, size_t error_len);

bool model_cache_resolve(const LocalLLMSpec *spec, ModelCacheState *cache_state, char *error_buf, size_t error_len);
bool model_cache_mark_downloaded(const LocalLLMSpec *spec, const char *cache_path);
bool model_cache_check_integrity(const char *cache_path, const char *checksum, char *error_buf, size_t error_len);
bool model_cache_prepare_dir(const LocalLLMSpec *spec, char *path_buf, size_t path_buf_len, char *error_buf, size_t error_len);

bool model_downloader_download_and_verify(const LocalLLMResource *resource, const char *target_dir, const char *expected_sha256, char *error_buf, size_t error_len);

SchedulingDecision scheduler_plan_for_resource(const LocalLLMResource *resource, const NodeInfo *nodes, size_t node_count);
bool scheduler_node_is_gpu_ready(const NodeInfo *node, int required_gpus);

ReconcileResult reconciler_reconcile(LocalLLMResource *resource, const NodeInfo *nodes, size_t node_count);
bool controller_build_sample_resource(LocalLLMResource *resource);
bool controller_run_demo_cycle(void);
bool controller_run_background_loop(int interval_seconds);

bool service_builder_build_service_yaml(const LocalLLMResource *resource, char *buffer, size_t buffer_len);
bool serving_builder_build_runtime_manifest(const LocalLLMResource *resource, ServingBackendType backend, char *buffer, size_t buffer_len);
bool status_set_condition(LocalLLMStatus *status, ConditionType type, bool enabled, const char *reason, const char *message);
bool status_update_phase(LocalLLMStatus *status, StatusPhase phase, const char *reason, const char *message);

bool pvc_manager_ensure_model_pvc(const LocalLLMResource *resource, const char *pvc_name, const char *storage_class, char *mount_path, size_t mount_path_len, char *error_buf, size_t error_len);

bool controller_list_localllm_crds(char *buffer, size_t buffer_len, char *error_buf, size_t error_len);
bool controller_compare_desired_vs_observed(const LocalLLMResource *desired, const LocalLLMResource *observed, char *diff_buf, size_t diff_len);
bool controller_apply_status_patch(LocalLLMResource *resource, const char *phase, const char *endpoint, int available_replicas, char *error_buf, size_t error_len);
bool controller_generate_serving_deployment(const LocalLLMResource *resource, char *manifest_buf, size_t manifest_len, char *error_buf, size_t error_len);
bool controller_handle_model_lifecycle(const LocalLLMResource *resource, char *error_buf, size_t error_len);

#endif
