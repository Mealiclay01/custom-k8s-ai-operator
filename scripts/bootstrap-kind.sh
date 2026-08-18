#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CLUSTER_NAME="${CLUSTER_NAME:-local-llm}"
NAMESPACE="${NAMESPACE:-local-llm}"
IMAGE_NAME="${IMAGE_NAME:-local-llm-operator:latest}"
KIND_BIN="${KIND_BIN:-kind}"
KUBECTL_BIN="${KUBECTL_BIN:-kubectl}"

cd "$ROOT_DIR"

if ! command -v docker >/dev/null 2>&1; then
  echo "docker is required but not installed" >&2
  exit 1
fi

if ! command -v "$KIND_BIN" >/dev/null 2>&1; then
  echo "kind is required but not installed or not on PATH" >&2
  exit 1
fi

if ! command -v "$KUBECTL_BIN" >/dev/null 2>&1; then
  echo "kubectl is required but not installed or not on PATH" >&2
  exit 1
fi

echo "==> building operator image"
docker build -t "$IMAGE_NAME" .

echo "==> creating cluster if needed"
if ! "$KIND_BIN" get clusters | grep -qx "$CLUSTER_NAME"; then
  "$KIND_BIN" create cluster --name "$CLUSTER_NAME" --wait 180s
else
  echo "cluster '$CLUSTER_NAME' already exists"
fi

"$KIND_BIN" load docker-image "$IMAGE_NAME" --name "$CLUSTER_NAME"

"$KUBECTL_BIN" apply -f manifests/crd.yaml
"$KUBECTL_BIN" apply -f manifests/operator-live-namespaced.yaml
"$KUBECTL_BIN" wait --for=condition=Available deployment/local-llm-operator -n "$NAMESPACE" --timeout=180s || true
"$KUBECTL_BIN" apply -f manifests/sample-localllm.yaml

sleep 3

echo "==> cluster state"
"$KUBECTL_BIN" get ns
"$KUBECTL_BIN" get pods -n "$NAMESPACE"
"$KUBECTL_BIN" get localllms -A
"$KUBECTL_BIN" logs -n "$NAMESPACE" deployment/local-llm-operator --tail=50 || true
