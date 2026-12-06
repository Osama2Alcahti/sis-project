#!/usr/bin/env bash
# =============================================================================
# push.sh - Builds, tags, and pushes the C++ SIS application image to Docker Hub.
# Usage: ./scripts/push.sh [tag]   (defaults to IMAGE_TAG from .env, e.g. v1.0)
# =============================================================================

set -euo pipefail

on_error() {
    local exit_code=$?
    echo "[ERROR] push.sh failed at line ${1} (exit code: ${exit_code})" >&2
    exit "${exit_code}"
}
trap 'on_error ${LINENO}' ERR

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENV_FILE="${PROJECT_ROOT}/.env"

if [[ -f "${ENV_FILE}" ]]; then
    set -a
    # shellcheck source=/dev/null
    source "${ENV_FILE}"
    set +a
elif [[ -f "${PROJECT_ROOT}/.env.example" ]]; then
    set -a
    # shellcheck source=/dev/null
    source "${PROJECT_ROOT}/.env.example"
    set +a
fi

DOCKER_USERNAME="${DOCKER_USERNAME:-osamaalchati1}"
IMAGE_NAME="${IMAGE_NAME:-sis-project-app}"
TAG="${1:-${IMAGE_TAG:-v1.0}}"
FULL_REPO="${DOCKER_USERNAME}/${IMAGE_NAME}"

echo "[INFO] Building Docker image '${FULL_REPO}:${TAG}' and '${FULL_REPO}:latest'..."
docker build \
    -t "${FULL_REPO}:${TAG}" \
    -t "${FULL_REPO}:latest" \
    "${PROJECT_ROOT}"

echo "[INFO] Pushing '${FULL_REPO}:${TAG}' to Docker Hub..."
docker push "${FULL_REPO}:${TAG}"

echo "[INFO] Pushing '${FULL_REPO}:latest' to Docker Hub..."
docker push "${FULL_REPO}:latest"

echo "[OK] Image published successfully!"
echo "     Docker Hub: https://hub.docker.com/r/${FULL_REPO}"
