# User Manual — Student Information System (SIS)

This manual covers all Bash orchestration scripts, CLI commands, transaction & validation rules, logging, and troubleshooting for the Student Information System.

---

## 1. Container Orchestration Scripts

All scripts reside in `scripts/` and must be run from the project root (or via their path). Docker Compose is **not** used.

| Script | Behavior | Preserves DB Data? |
| :--- | :--- | :--- |
| `./scripts/start.sh` | Creates bridge network `sis-net` & volume `sis-pgdata`, starts `sis-postgres`, waits via `pg_isready`, builds C++ image, and starts `sis-app`. **Idempotent** (safe to run repeatedly). | Yes |
| `./scripts/status.sh` | Displays status of `sis-postgres`, `sis-app`, PostgreSQL `pg_isready` health, `sis-net`, and `sis-pgdata`. | Yes |
| `./scripts/stop.sh` | Stops and removes `sis-app`, `sis-postgres`, and `sis-net`. | **Yes** (`sis-pgdata` kept) |
| `./scripts/reset.sh` | Stops and removes containers, `sis-net`, **and** deletes the named volume `sis-pgdata`. | **No** (clean slate) |
| `./scripts/push.sh [tag]` | Builds, tags (`<tag>` and `latest`), and pushes `osamaalchati1/sis-project-app` to Docker Hub. | N/A |

---

## 2. CLI Reference (`./sis`)

The root `./sis` script forwards all arguments to `/usr/local/bin/sis` inside the running `sis-app` container via `docker exec`.

### Help & Version
```bash
./sis --help
./sis --version
```

### Add a Student
```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```
- **Required flags:** `--id`, `--name`, `--surname`, `--dept` (or `--department`), `--email`.
- **Validation rules:**
  - `--id`: Positive integer (`> 0`). Must be unique.
  - `--name`, `--surname`, `--dept`: Non-empty after trimming, max 100 characters.
  - `--email`: Valid email format, max 255 characters. Must be unique.

### List All Students
```bash
./sis list
```
Outputs all records ordered by ascending `id` in an aligned table:
```text
+------+------+---------+------------+----------------+
| ID   | NAME | SURNAME | DEPARTMENT | EMAIL          |
+------+------+---------+------------+----------------+
| 1001 | Ali  | Yilmaz  | CSE        | ali@school.edu |
+------+------+---------+------------+----------------+
Total: 1 student(s)
```

### Update a Student
```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --name Mehmet --dept "Software Engineering"
```
- **Required:** `--id` plus **at least one** of `--name`, `--surname`, `--dept` (`--department`), `--email`.
- Uses a `SELECT ... FOR UPDATE` row lock inside a `pqxx::work` transaction so concurrent updates remain consistent.

### Delete a Student
```bash
./sis delete --id 1001
```
- Removes the student inside a transaction and returns exit code `4` if no matching student exists.

---

## 3. Exit Codes

| Exit Code | Meaning |
| :---: | :--- |
| `0` | Success |
| `1` | Unexpected / database connection error |
| `2` | CLI syntax or input validation error |
| `3` | Conflict error (duplicate student ID or duplicate email) |
| `4` | Not found error (student ID does not exist) |

---

## 4. Transaction Management & Logging

- **Transactions:** Every write (`add`, `addStudentsBatch`, `update`, `delete`) runs inside a `pqxx::work` transaction. On any constraint violation or runtime error, `txn.abort()` explicitly rolls back all changes so partial state is never persisted.
- **Logs:** Timestamped UTC logs (`[YYYY-MM-DD HH:MM:SS UTC] [LEVEL] message`) are written to `/var/log/sis/sis.log` inside `sis-app`. Warnings and errors also print to `stderr`.

Inspect application logs at any time:
```bash
docker exec sis-app cat /var/log/sis/sis.log
```

---

## 5. Publishing to Docker Hub

1. Sign in to Docker Hub with your school account (`osamaalchati1`):
   ```bash
   docker login
   ```
2. Build and push version `v1.0` and `latest`:
   ```bash
   ./scripts/push.sh v1.0
   ```

---

## 6. Troubleshooting

- **`Application container 'sis-app' is not running`**: Run `./scripts/start.sh` first, then verify with `./scripts/status.sh`.
- **`Permission denied` when running `./scripts/start.sh` or `./sis`**: Run `chmod +x scripts/*.sh sis`.
- **Line ending error (`/usr/bin/env: 'bash\r'`) on Windows/WSL**: Run `sed -i 's/\r$//' scripts/*.sh sis`.
- **Database schema or password mismatch after changing `.env`**: Run `./scripts/reset.sh` followed by `./scripts/start.sh` to recreate the PostgreSQL volume with the new credentials.
