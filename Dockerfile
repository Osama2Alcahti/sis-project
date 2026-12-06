# =============================================================================
# Multi-stage Dockerfile for C++17 Student Information System (SIS)
# Stage 1: Compile C++ application and test binaries using CMake + libpqxx
# Stage 2: Minimal Ubuntu 24.04 runtime image containing only runtime libraries
# =============================================================================

FROM ubuntu:24.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        pkg-config \
        libpqxx-dev \
        libpq-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY CMakeLists.txt ./
COPY include/ ./include/
COPY src/ ./src/
COPY tests/ ./tests/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel

# -----------------------------------------------------------------------------
# Runtime Stage
# -----------------------------------------------------------------------------
FROM ubuntu:24.04 AS runtime

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        libpqxx-7.8t64 \
        libpq5 \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/* \
    && mkdir -p /var/log/sis

WORKDIR /app

COPY --from=builder /app/build/sis /usr/local/bin/sis
COPY --from=builder /app/build/unit_tests /usr/local/bin/sis_unit_tests
COPY --from=builder /app/build/integration_tests /usr/local/bin/sis_integration_tests

ENV DB_HOST=sis-postgres \
    DB_PORT=5432 \
    DB_NAME=sis_db \
    DB_USER=sis_user \
    SIS_LOG_FILE=/var/log/sis/sis.log \
    SIS_LOG_LEVEL=INFO

# Keep container alive on the private Docker network for CLI invocation via `docker exec`
CMD ["sleep", "infinity"]
