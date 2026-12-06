#!/usr/bin/env bash
# =============================================================================
# stop.sh - Stops and removes SIS containers and private Docker bridge network.
# Preserves the PostgreSQL named volume so student records persist across restarts.
# =============================================================================

set -euo pipefail

on_error() {
    local exit_code=$?
    echo "[ERROR] stop.sh failed at line ${1} (exit code: ${exit_code})" >&2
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

DOCKER_NETWORK="${DOCKER_NETWORK:-sis-net}"
DOCKER_VOLUME="${DOCKER_VOLUME:-sis-pgdata}"
DB_CONTAINER="${DB_CONTAINER:-sis-postgres}"
APP_CONTAINER="${APP_CONTAINER:-sis-app}"

remove_container() {
    local name="$1"
    if docker container inspect "${name}" >/dev/null 2>&1; then
        echo "[INFO] Stopping and removing container '${name}'..."
        docker rm -f "${name}" >/dev/null
    else
        echo "[INFO] Container '${name}' is not present."
    fi
}

echo "[INFO] Stopping Student Information System..."
remove_container "${APP_CONTAINER}"
remove_container "${DB_CONTAINER}"

if docker network inspect "${DOCKER_NETWORK}" >/dev/null 2>&1; then
    echo "[INFO] Removing network '${DOCKER_NETWORK}'..."
    docker network rm "${DOCKER_NETWORK}" >/dev/null
else
    echo "[INFO] Network '${DOCKER_NETWORK}' is not present."
fi

echo "[OK] System stopped. Named volume '${DOCKER_VOLUME}' was preserved."
echo "     Run './scripts/reset.sh' to also delete stored database data."
