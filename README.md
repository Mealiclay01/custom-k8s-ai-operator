# Custom Kubernetes AI Operator in C

A lightweight, C-based Kubernetes Operator for managing local LLM workloads (like vLLM or llama.cpp) directly on your cluster.

## Features
- Written entirely in C for minimal overhead.
- Watches for `LocalLLM` custom resources.
- Provisions PVCs for shared model weights to avoid redundant downloads.
- Schedules pods onto nodes with available GPUs.
- Dynamically generates Services and Deployments for inference runtimes.

## Project Structure
- `include/`: Header files.
- `src/`: Implementation logic using `cJSON` and `libcurl` for API interactions.
- `manifests/`: Deployment and CRD YAML files.

## Building and Running

You can build the project using CMake or Make.

**Using Make:**
```sh
make clean
make
```

**Using CMake:**
```sh
mkdir -p build
cmake -S . -B build
cmake --build build
```

**Run Demo Mode:**
```sh
./local_llm_operator --demo --once
```

## Example CRD

Deploy a model by applying a custom resource:

```yaml
apiVersion: ai.example.io/v1
kind: LocalLLM
metadata:
  name: mistral-7b
spec:
  model: mistral
  modelVersion: "7b-instruct"
  gpuCount: 2
  servingType: "vllm"
  storageClass: "fast-ssd"
  replicas: 1
```

## How It Works
The operator runs a continuous reconciliation loop:
1. It queries the Kubernetes API for `LocalLLM` resources.
2. It provisions the required persistent storage (PVC) for model caching.
3. It evaluates node capacities and schedules the inference pod to a node with adequate GPUs.
4. It spins up the serving container (e.g., vLLM) and exposes it via a ClusterIP Service.
5. It patches the `LocalLLM` status with the resulting service endpoint and phase.

## Dependencies
- `libcurl`: For HTTP requests to the Kubernetes API.
- `cJSON`: For lightweight JSON parsing and generation (included in source).
- `pthread`: For background watch loops.
