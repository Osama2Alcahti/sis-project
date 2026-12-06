#!/usr/bin/env bash
# =============================================================================
# status.sh - Displays status of SIS containers, Docker network, and DB volume.
# =============================================================================

set -euo pipefail

on_error() {
    local exit_code=$?
    echo "[ERROR] status.sh failed at line ${1} (exit code: ${exit_code})" >&2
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
POSTGRES_USER="${POSTGRES_USER:-sis_user}"
POSTGRES_DB="${POSTGRES_DB:-sis_db}"

print_container_status() {
    local name="$1"
    if docker container inspect "${name}" >/dev/null 2>&1; then
        local state
        state="$(docker inspect -f '{{.State.Status}}' "${name}")"
        local image
        image="$(docker inspect -f '{{.Config.Image}}' "${name}")"
        echo "  - ${name}: ${state} (image: ${image})"
    else
        echo "  - ${name}: not created"
    fi
}

echo "========================================"
echo " Student Information System - Status"
echo "========================================"

echo "Containers:"
print_container_status "${DB_CONTAINER}"
print_container_status "${APP_CONTAINER}"

echo ""
echo "Database Readiness:"
if docker container inspect "${DB_CONTAINER}" >/dev/null 2>&1 && \
   [[ "$(docker inspect -f '{{.State.Running}}' "${DB_CONTAINER}")" == "true" ]]; then
    if docker exec "${DB_CONTAINER}" pg_isready -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" >/dev/null 2>&1; then
        echo "  - PostgreSQL (${POSTGRES_DB}): READY"
    else
        echo "  - PostgreSQL (${POSTGRES_DB}): STARTING / NOT READY"
    fi
else
    echo "  - PostgreSQL (${POSTGRES_DB}): STOPPED"
fi

echo ""
echo "Docker Network:"
if docker network inspect "${DOCKER_NETWORK}" >/dev/null 2>&1; then
    echo "  - ${DOCKER_NETWORK}: exists (driver: $(docker network inspect -f '{{.Driver}}' "${DOCKER_NETWORK}"))"
else
    echo "  - ${DOCKER_NETWORK}: not created"
fi

echo ""
echo "Docker Volume:"
if docker volume inspect "${DOCKER_VOLUME}" >/dev/null 2>&1; then
    echo "  - ${DOCKER_VOLUME}: exists"
else
    echo "  - ${DOCKER_VOLUME}: not created"
fi
echo "========================================"
