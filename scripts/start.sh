#!/usr/bin/env bash
# =============================================================================
# start.sh - Idempotent Docker orchestration script for SIS (No Docker Compose)
# Creates bridge network and named volume, starts PostgreSQL, waits via
# pg_isready, builds the C++ application image, and starts the app container.
# Safe to run multiple times without errors.
# =============================================================================

set -euo pipefail

on_error() {
    local exit_code=$?
    echo "[ERROR] start.sh failed at line ${1} (exit code: ${exit_code})" >&2
    exit "${exit_code}"
}
trap 'on_error ${LINENO}' ERR

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENV_FILE="${PROJECT_ROOT}/.env"
ENV_EXAMPLE="${PROJECT_ROOT}/.env.example"

# Ensure .env exists (bootstrap from .env.example on fresh checkout)
if [[ ! -f "${ENV_FILE}" ]]; then
    if [[ -f "${ENV_EXAMPLE}" ]]; then
        echo "[INFO] .env not found; creating .env from .env.example..."
        cp "${ENV_EXAMPLE}" "${ENV_FILE}"
    else
        echo "[ERROR] Neither .env nor .env.example found in ${PROJECT_ROOT}" >&2
        exit 1
    fi
fi

set -a
# shellcheck source=/dev/null
source "${ENV_FILE}"
set +a

POSTGRES_IMAGE="${POSTGRES_IMAGE:-postgres:latest}"
POSTGRES_DB="${POSTGRES_DB:-sis_db}"
POSTGRES_USER="${POSTGRES_USER:-sis_user}"
POSTGRES_PASSWORD="${POSTGRES_PASSWORD:-sis_secure_pass}"

DB_HOST="${DB_HOST:-sis-postgres}"
DB_PORT="${DB_PORT:-5432}"
DB_NAME="${DB_NAME:-${POSTGRES_DB}}"
DB_USER="${DB_USER:-${POSTGRES_USER}}"
DB_PASSWORD="${DB_PASSWORD:-${POSTGRES_PASSWORD}}"

SIS_LOG_FILE="${SIS_LOG_FILE:-/var/log/sis/sis.log}"
SIS_LOG_LEVEL="${SIS_LOG_LEVEL:-INFO}"

DOCKER_NETWORK="${DOCKER_NETWORK:-sis-net}"
DOCKER_VOLUME="${DOCKER_VOLUME:-sis-pgdata}"
DB_CONTAINER="${DB_CONTAINER:-sis-postgres}"
APP_CONTAINER="${APP_CONTAINER:-sis-app}"

DOCKER_USERNAME="${DOCKER_USERNAME:-osamaalchati1}"
IMAGE_NAME="${IMAGE_NAME:-sis-project-app}"
IMAGE_TAG="${IMAGE_TAG:-v1.0}"
APP_IMAGE="${DOCKER_USERNAME}/${IMAGE_NAME}:${IMAGE_TAG}"
APP_IMAGE_LATEST="${DOCKER_USERNAME}/${IMAGE_NAME}:latest"

# 1. Create private bridge network (idempotent)
if ! docker network inspect "${DOCKER_NETWORK}" >/dev/null 2>&1; then
    echo "[INFO] Creating private Docker bridge network '${DOCKER_NETWORK}'..."
    docker network create --driver bridge "${DOCKER_NETWORK}" >/dev/null
else
    echo "[INFO] Docker network '${DOCKER_NETWORK}' already exists."
fi

# 2. Create named volume for PostgreSQL persistence (idempotent)
if ! docker volume inspect "${DOCKER_VOLUME}" >/dev/null 2>&1; then
    echo "[INFO] Creating named Docker volume '${DOCKER_VOLUME}'..."
    docker volume create "${DOCKER_VOLUME}" >/dev/null
else
    echo "[INFO] Docker volume '${DOCKER_VOLUME}' already exists."
fi

# 3. Start PostgreSQL container (idempotent)
if docker container inspect "${DB_CONTAINER}" >/dev/null 2>&1; then
    if [[ "$(docker inspect -f '{{.State.Running}}' "${DB_CONTAINER}")" == "true" ]]; then
        echo "[INFO] PostgreSQL container '${DB_CONTAINER}' is already running."
    else
        echo "[INFO] Starting existing PostgreSQL container '${DB_CONTAINER}'..."
        docker start "${DB_CONTAINER}" >/dev/null
    fi
    # Ensure container is attached to the private bridge network
    if [[ -z "$(docker inspect -f "{{index .NetworkSettings.Networks \"${DOCKER_NETWORK}\"}}" "${DB_CONTAINER}" 2>/dev/null || true)" ]] || \
       [[ "$(docker inspect -f "{{index .NetworkSettings.Networks \"${DOCKER_NETWORK}\"}}" "${DB_CONTAINER}" 2>/dev/null)" == "<no value>" ]]; then
        docker network connect "${DOCKER_NETWORK}" "${DB_CONTAINER}" >/dev/null
    fi
else
    echo "[INFO] Starting PostgreSQL container '${DB_CONTAINER}' (${POSTGRES_IMAGE})..."
    docker run -d \
        --name "${DB_CONTAINER}" \
        --network "${DOCKER_NETWORK}" \
        --restart unless-stopped \
        -e "POSTGRES_DB=${POSTGRES_DB}" \
        -e "POSTGRES_USER=${POSTGRES_USER}" \
        -e "POSTGRES_PASSWORD=${POSTGRES_PASSWORD}" \
        -v "${DOCKER_VOLUME}:/var/lib/postgresql" \
        -v "${PROJECT_ROOT}/sql/init.sql:/docker-entrypoint-initdb.d/01-init.sql:ro" \
        "${POSTGRES_IMAGE}" >/dev/null
fi

# 4. Wait for PostgreSQL readiness with pg_isready
echo "[INFO] Waiting for PostgreSQL to become ready..."
MAX_RETRIES=30
RETRY_COUNT=0
until docker exec "${DB_CONTAINER}" pg_isready -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" >/dev/null 2>&1; do
    RETRY_COUNT=$((RETRY_COUNT + 1))
    if [[ "${RETRY_COUNT}" -ge "${MAX_RETRIES}" ]]; then
        echo "[ERROR] PostgreSQL did not become ready after $((MAX_RETRIES * 2)) seconds." >&2
        docker logs --tail 20 "${DB_CONTAINER}" >&2 || true
        exit 1
    fi
    sleep 2
done
echo "[OK] PostgreSQL is ready."

# 5. Build C++ application Docker image
echo "[INFO] Building C++ application image '${APP_IMAGE}'..."
docker build \
    -t "${APP_IMAGE}" \
    -t "${APP_IMAGE_LATEST}" \
    "${PROJECT_ROOT}"

# 6. Start C++ application container on the same private network (idempotent)
DESIRED_IMAGE_ID="$(docker image inspect -f '{{.Id}}' "${APP_IMAGE}")"

start_app_container() {
    echo "[INFO] Starting C++ application container '${APP_CONTAINER}'..."
    docker run -d \
        --name "${APP_CONTAINER}" \
        --network "${DOCKER_NETWORK}" \
        --restart unless-stopped \
        -e "DB_HOST=${DB_HOST}" \
        -e "DB_PORT=${DB_PORT}" \
        -e "DB_NAME=${DB_NAME}" \
        -e "DB_USER=${DB_USER}" \
        -e "DB_PASSWORD=${DB_PASSWORD}" \
        -e "SIS_LOG_FILE=${SIS_LOG_FILE}" \
        -e "SIS_LOG_LEVEL=${SIS_LOG_LEVEL}" \
        "${APP_IMAGE}" >/dev/null
}

if docker container inspect "${APP_CONTAINER}" >/dev/null 2>&1; then
    CURRENT_IMAGE_ID="$(docker inspect -f '{{.Image}}' "${APP_CONTAINER}")"
    if [[ "${CURRENT_IMAGE_ID}" == "${DESIRED_IMAGE_ID}" ]] && \
       [[ "$(docker inspect -f '{{.State.Running}}' "${APP_CONTAINER}")" == "true" ]]; then
        echo "[INFO] Application container '${APP_CONTAINER}' is already running with latest build."
    else
        echo "[INFO] Updating application container '${APP_CONTAINER}'..."
        docker rm -f "${APP_CONTAINER}" >/dev/null
        start_app_container
    fi
else
    start_app_container
fi

echo ""
echo "[OK] Student Information System is up and running!"
echo "     Try: ./sis list"
echo "          ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu"
echo "          ./scripts/status.sh"
