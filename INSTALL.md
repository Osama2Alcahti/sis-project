# Installation Guide

This guide explains how to install prerequisites, configure the environment, and start the **Student Information System (SIS)** on Ubuntu Linux or Windows (via WSL 2 + Ubuntu).

---

## 1. Prerequisites

| Tool | Minimum Version | Purpose |
| :--- | :--- | :--- |
| Ubuntu Linux (or WSL 2 Ubuntu) | 22.04 / 24.04 LTS | Host Bash environment |
| Docker Engine / Docker Desktop | 24.0+ | Running PostgreSQL & C++ containers |
| Git | 2.30+ | Version control |
| ShellCheck | 0.8+ | Static analysis of Bash scripts |
| CMake + g++ + `libpqxx-dev` *(optional)* | CMake 3.16+, GCC 11+ | Only required for native host builds (Docker builds inside Ubuntu 24.04 automatically) |

### Installing on Ubuntu
```bash
sudo apt-get update
sudo apt-get install -y git shellcheck build-essential cmake pkg-config libpqxx-dev libpq-dev
```

Install Docker Engine following https://docs.docker.com/engine/install/ubuntu/ and ensure your user is in the `docker` group:
```bash
sudo usermod -aG docker "$USER"
newgrp docker
docker --version
```

### Installing on Windows 10/11 (WSL 2 + Docker Desktop)
1. Open **PowerShell as Administrator** and run:
   ```powershell
   wsl --install -d Ubuntu
   ```
2. Restart Windows, launch the **Ubuntu** app from the Start menu, and set your Linux username/password.
3. Install **Docker Desktop for Windows** with the **WSL 2** backend enabled.
4. In Docker Desktop → **Settings → Resources → WSL Integration**, enable integration for **Ubuntu** and click **Apply**.
5. Inside the Ubuntu terminal, verify Docker works:
   ```bash
   docker ps
   ```

---

## 2. Clone and Configure

```bash
git clone https://github.com/Osama2Alcahti/sis-project.git
cd sis-project

# Ensure scripts are executable
chmod +x scripts/*.sh sis
```

### Environment Variables (`.env`)
Copy `.env.example` to `.env` if you want to customize credentials or container names:
```bash
cp .env.example .env
```

> **Note:** If `.env` does not exist when you run `./scripts/start.sh`, the script automatically copies `.env.example` to `.env` for convenience.

Key variables in `.env`:
- `POSTGRES_IMAGE` — Official PostgreSQL image (default: `postgres:latest`)
- `POSTGRES_DB`, `POSTGRES_USER`, `POSTGRES_PASSWORD` — PostgreSQL credentials
- `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER`, `DB_PASSWORD` — App connection settings over the private bridge network
- `DOCKER_NETWORK`, `DOCKER_VOLUME`, `DB_CONTAINER`, `APP_CONTAINER` — Docker resource names
- `DOCKER_USERNAME`, `IMAGE_NAME`, `IMAGE_TAG` — Docker Hub publishing target (`osamaalchati1/sis-project-app:v1.0`)

---

## 3. Start and Verify the System

```bash
# 1. Start the full system (idempotent — safe to run twice)
./scripts/start.sh

# 2. Verify all resources and PostgreSQL readiness
./scripts/status.sh

# 3. Run unit & integration tests inside the container
docker exec sis-app /usr/local/bin/sis_unit_tests
docker exec sis-app /usr/local/bin/sis_integration_tests

# 4. Run ShellCheck static analysis
shellcheck -x scripts/*.sh sis
```

---

## 4. Pulling the Pre-Built Image from Docker Hub (Optional)

You can pull the publicly published application image directly from Docker Hub:
```bash
docker pull osamaalchati1/sis-project-app:v1.0
docker pull osamaalchati1/sis-project-app:latest
```

Docker Hub page: https://hub.docker.com/r/osamaalchati1/sis-project-app

---

## 5. Native Local Build (Optional, Ubuntu 24.04)

To compile and run CTest directly on an Ubuntu 24.04 host without Docker:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/unit_tests
```
