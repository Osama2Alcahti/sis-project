# Student Information System (SIS)

A containerized C++17 command-line Student Information System backed by PostgreSQL (`libpqxx`) and orchestrated purely with idempotent Bash scripts and Docker (no Docker Compose).

## Project Structure

- `include/` & `src/` — C++17 application headers and source files
- `sql/` — PostgreSQL database initialization schema (`init.sql`)
- `scripts/` — Bash orchestration scripts (`start.sh`, `stop.sh`, `reset.sh`, `status.sh`, `push.sh`)
- `tests/` — Unit and PostgreSQL integration tests (CTest)
- `Dockerfile` — Multi-stage Ubuntu build for the C++ CLI container

## Docker Hub

Public application image: https://hub.docker.com/r/osamaalchati1/sis-project-app

*(Full documentation will be completed in `README.md`, `INSTALL.md`, and `MANUAL.md`.)*
