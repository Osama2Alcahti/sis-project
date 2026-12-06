#!/usr/bin/env bash
# =============================================================================
# reset.sh - Removes SIS containers, private network, AND PostgreSQL volume.
# Performs a complete clean slate reset of the environment and database data.
# =============================================================================

set -euo pipefail

on_error() {
    local exit_code=$?
    echo "[ERROR] reset.sh failed at line ${1} (exit code: ${exit_code})" >&2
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

DOCKER_VOLUME="${DOCKER_VOLUME:-sis-pgdata}"

echo "[INFO] Resetting Student Information System (containers, network, and volume)..."
bash "${PROJECT_ROOT}/scripts/stop.sh"

if docker volume inspect "${DOCKER_VOLUME}" >/dev/null 2>&1; then
    echo "[INFO] Removing volume '${DOCKER_VOLUME}'..."
    docker volume rm "${DOCKER_VOLUME}" >/dev/null
else
    echo "[INFO] Volume '${DOCKER_VOLUME}' is not present."
fi

echo "[OK] Full reset complete. All containers, network, and database data removed."
