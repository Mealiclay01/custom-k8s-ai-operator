# Production runbook for a real kind cluster

This runbook is intended for a real local Kubernetes deployment using kind, not a demo-only build.

## 1. Prerequisites

- Docker Desktop or Docker Engine
- kind 0.20+
- kubectl matching the cluster version
- Network access to pull the base Ubuntu image and any model artifact source you use

Verify the environment:

```bash
kind version
kubectl version --client
kubectl config current-context
docker version
```

## 2. Create or reuse the cluster

```bash
cd /Users/anas/Desktop/Custom Kubernetes AI Operator in C
./scripts/bootstrap-kind.sh
```

Optional explicit overrides:

```bash
CLUSTER_NAME=local-llm NAMESPACE=local-llm IMAGE_NAME=local-llm-operator:latest ./scripts/bootstrap-kind.sh
```

## 3. Validate CRD registration

```bash
kubectl get crd | grep localllm
kubectl get ns
kubectl get pods -n local-llm
kubectl get deployment -n local-llm
kubectl get localllms -A
```

## 4. Inspect operator health

```bash
kubectl logs -n local-llm deployment/local-llm-operator --tail=200
kubectl describe pod -n local-llm -l app=local-llm-operator
```

## 5. Validate reconciliation flow

```bash
kubectl get localllms -n local-llm -o yaml
kubectl describe localllms mistral-7b -n local-llm
kubectl get svc,pvc,deployments -n local-llm
```

Expected result:

- the operator pod is Running
- the CRD is present
- the LocalLLM object exists
- the status is patched from Pending/Progressing to Ready when the reconcile loop succeeds
- a PVC and runtime deployment are created for the model workload

## 6. Force a status patch for a live validation check

```bash
kubectl patch --subresource=status localllms.mistral-7b -n local-llm --type merge -p '{"status":{"phase":"Ready","availableReplicas":1,"endpoint":"http://mistral-7b.local-llm.svc.cluster.local:8000"}}'
```

## 7. Production safeguards

- Keep the operator namespace explicit and consistent with the configured environment values.
- Ensure the model cache root is writable in the container; the project falls back to /tmp if /var/lib/local-llm-models is not writable.
- Do not rely on the default namespace for real workloads.
- Use cluster-scoped RBAC only when necessary; namespaced RBAC is safer for dev/test deployments.
- Validate image pull and cluster readiness before applying the sample LocalLLM resource.

## 8. Troubleshooting

If pods do not start:

```bash
kubectl describe deployment local-llm-operator -n local-llm
kubectl get events -n local-llm --sort-by=.metadata.creationTimestamp
```

If the CRD is not recognized:

```bash
kubectl apply -f manifests/crd.yaml
kubectl get crd localllms.ai.example.io
```

If the operator logs show TLS or auth problems:

```bash
kubectl exec -n local-llm deploy/local-llm-operator -- env | grep -E 'K8S|LOCAL_LLM'
```
