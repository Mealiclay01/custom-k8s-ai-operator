# Local cluster validation plan

## 1. Build the container image

```bash
cd "/Users/anas/Desktop/All Desktop/Custom Kubernetes AI Operator in C"
docker build -t local-llm-operator:latest .
kind load docker-image local-llm-operator:latest --name kind-cluster
```

## 2. Apply the CRD and operator manifests

```bash
kubectl apply -f manifests/crd.yaml
kubectl apply -f manifests/operator-live-namespaced.yaml
kubectl apply -f manifests/sample-localllm.yaml
```

## 3. Verify the operator is running

```bash
kubectl get pods -n local-llm
kubectl logs -n local-llm deployment/local-llm-operator
kubectl get localllms -A
```

## 4. Check reconcile behavior

```bash
kubectl get localllms -n local-llm -o yaml
kubectl describe localllms mistral-7b -n local-llm
kubectl get svc,pvc,deployments -n local-llm
```

## 5. Trigger a live status update

```bash
kubectl patch --subresource=status localllms.mistral-7b -n local-llm --type merge -p '{"status":{"phase":"Ready","availableReplicas":1,"endpoint":"http://mistral-7b.local-llm.svc.cluster.local:8000"}}'
```

## 6. Validate the serving deployment

```bash
kubectl get deployment mistral-7b -n local-llm
kubectl get pvc mistral-7b -n local-llm
kubectl get svc mistral-7b -n local-llm
```
