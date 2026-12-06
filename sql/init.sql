-- =============================================================================
-- Student Information System (SIS) - PostgreSQL Schema Initialization
-- Automatically executed by the official postgres image on first boot.
-- =============================================================================

CREATE TABLE IF NOT EXISTS students (
    id          INTEGER PRIMARY KEY CHECK (id > 0),
    name        VARCHAR(100) NOT NULL CHECK (char_length(trim(name)) > 0),
    surname     VARCHAR(100) NOT NULL CHECK (char_length(trim(surname)) > 0),
    department  VARCHAR(100) NOT NULL CHECK (char_length(trim(department)) > 0),
    email       VARCHAR(255) NOT NULL UNIQUE CHECK (email ~* '^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$'),
    created_at  TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    updated_at  TIMESTAMPTZ NOT NULL DEFAULT NOW()
);

CREATE INDEX IF NOT EXISTS idx_students_department ON students (department);
