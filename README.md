# Student Information System (SIS)

[![SIS CI Pipeline](https://github.com/Osama2Alcahti/sis-project/actions/workflows/ci.yml/badge.svg)](https://github.com/Osama2Alcahti/sis-project/actions/workflows/ci.yml)

A containerized **C++17** command-line Student Information System connected to **PostgreSQL** (`libpqxx`), orchestrated purely with idempotent **Bash scripts** and **Docker** (no Docker Compose).

- **Author:** Osama Alchati (`osama.alchati@stu.fbu.edu.tr`)
- **GitHub Repository:** https://github.com/Osama2Alcahti/sis-project
- **Public Docker Hub Image:** https://hub.docker.com/r/osamaalchati1/sis-project-app (`osamaalchati1/sis-project-app:v1.0` & `:latest`)

---

## Architecture

```text
+-----------------------------------------------------------------------+
|  Host (Ubuntu / WSL2)                                                 |
|  ./scripts/start.sh | stop.sh | reset.sh | status.sh | push.sh        |
|  ./sis <command>  --(docker exec)-->  sis-app container               |
+-----------------------------------------------------------------------+
                                    |
                   Private Docker Bridge Network (sis-net)
                                    |
         +--------------------------+--------------------------+
         |                                                     |
         v                                                     v
+-----------------------------+               +--------------------------------+
|  sis-app (C++17 + libpqxx)  |   TCP 5432    |  sis-postgres (postgres:latest)|
|  Image: osamaalchati1/      | ------------> |  Schema: sql/init.sql          |
|         sis-project-app     |               |  Named Volume: sis-pgdata      |
|  Logs: /var/log/sis/sis.log |               |  Readiness: pg_isready         |
+-----------------------------+               +--------------------------------+
```

### Core Components
- **Database Container (`sis-postgres`)**: Official `postgres:latest` image persisting data in the named volume `sis-pgdata` and initializing `students` via `sql/init.sql`.
- **Application Container (`sis-app`)**: Multi-stage Ubuntu 24.04 `Dockerfile` compiling C++17 code with CMake and `libpqxx`, keeping the final runtime image minimal.
- **Bash Orchestration (`scripts/`)**: `start.sh`, `stop.sh`, `reset.sh`, `status.sh`, and `push.sh` written with `set -euo pipefail`, `trap`, `.env` configuration, `pg_isready` polling, full idempotency, and zero `shellcheck` warnings.

---

## Features

- **CRUD Operations:** `add`, `list`, `update`, and `delete` student records (`id`, `name`, `surname`, `department`, `email`).
- **Transaction Management:** Explicit PostgreSQL transactions (`pqxx::work`) with `commit()` and automatic/explicit `abort()` rollback on errors (including atomic multi-record batch inserts and `SELECT ... FOR UPDATE` row locking on updates).
- **Input Validation & Error Handling:** Strict positive integer ID parsing, whitespace trimming, length bounds, email regex validation, parameterized queries, and distinct exit codes.
- **Structured Logging:** UTC-timestamped audit & error logging written to `/var/log/sis/sis.log` (and `stderr` for warnings/errors).
- **Automated Testing:** 16 automated tests (10 unit tests + 6 PostgreSQL integration tests including rollback verification) via CTest.
- **CI/CD Pipeline:** GitHub Actions runs `shellcheck`, checks no-Compose compliance, compiles C++17, runs CTest against PostgreSQL, and tests Docker orchestration end-to-end.

---

## Quick Start

```bash
git clone https://github.com/Osama2Alcahti/sis-project.git
cd sis-project
chmod +x scripts/*.sh sis

# Start PostgreSQL + C++ application containers (idempotent)
./scripts/start.sh

# Perform CRUD operations
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001

# Inspect container, network, and volume status
./scripts/status.sh

# Stop containers & network (preserves database volume)
./scripts/stop.sh

# Full clean reset (also removes database volume)
./scripts/reset.sh
```

---

## Running Tests

### Inside the Running Application Container
```bash
./scripts/start.sh
docker exec sis-app /usr/local/bin/sis_unit_tests
docker exec sis-app /usr/local/bin/sis_integration_tests
```

### Static Analysis (ShellCheck)
```bash
shellcheck -x scripts/*.sh sis
```

---

## Project Layout

```text
sis-project/
├── .github/workflows/ci.yml   # GitHub Actions CI pipeline
├── CMakeLists.txt             # C++17 CMake build & CTest configuration
├── Dockerfile                 # Multi-stage Ubuntu 24.04 C++ build & runtime image
├── .dockerignore              # Minimal Docker build context
├── .env.example               # Environment variable template
├── include/                   # C++ headers (Student, Logger, Validator, Database, StudentRepository, Cli)
├── src/                       # C++ implementations & main.cpp
├── sql/init.sql               # PostgreSQL students table DDL
├── scripts/
│   ├── start.sh               # Idempotent stack startup & readiness check
│   ├── stop.sh                # Teardown containers & network (keeps volume)
│   ├── reset.sh               # Teardown containers, network & volume
│   ├── status.sh              # Container, DB health, network & volume report
│   └── push.sh                # Build, tag & push image to Docker Hub
├── sis                        # Root CLI wrapper forwarding commands to sis-app
├── tests/                     # Unit tests & PostgreSQL integration tests
├── README.md
├── INSTALL.md
├── MANUAL.md
└── LICENSE
```

---

## Documentation

- [Installation Guide (INSTALL.md)](INSTALL.md)
- [User Manual (MANUAL.md)](MANUAL.md)
- [Docker Hub Image](https://hub.docker.com/r/osamaalchati1/sis-project-app)
