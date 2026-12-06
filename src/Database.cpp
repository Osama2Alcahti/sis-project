#include "Database.hpp"
#include "Logger.hpp"

#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace sis {

namespace {

std::string getEnvOrDefault(const char* name, const std::string& fallback) {
    const char* val = std::getenv(name);
    if (val == nullptr || val[0] == '\0') {
        return fallback;
    }
    return std::string(val);
}

std::string quoteConnValue(const std::string& val) {
    std::string out = "'";
    for (char c : val) {
        if (c == '\'' || c == '\\') {
            out.push_back('\\');
        }
        out.push_back(c);
    }
    out.push_back('\'');
    return out;
}

} // namespace

DbConfig Database::loadConfigFromEnv() {
    DbConfig cfg;
    cfg.host = getEnvOrDefault("DB_HOST", "sis-postgres");
    cfg.dbname = getEnvOrDefault("DB_NAME", getEnvOrDefault("POSTGRES_DB", "sis_db"));
    cfg.user = getEnvOrDefault("DB_USER", getEnvOrDefault("POSTGRES_USER", "sis_user"));
    cfg.password = getEnvOrDefault("DB_PASSWORD", getEnvOrDefault("POSTGRES_PASSWORD", ""));

    const std::string portStr = getEnvOrDefault("DB_PORT", "5432");
    try {
        cfg.port = std::stoi(portStr);
        if (cfg.port <= 0 || cfg.port > 65535) {
            throw std::out_of_range("port out of range");
        }
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid DB_PORT value: '" + portStr + "'");
    }

    return cfg;
}

std::string Database::buildConnectionString(const DbConfig& config) {
    std::ostringstream oss;
    oss << "host=" << quoteConnValue(config.host)
        << " port=" << config.port
        << " dbname=" << quoteConnValue(config.dbname)
        << " user=" << quoteConnValue(config.user);
    if (!config.password.empty()) {
        oss << " password=" << quoteConnValue(config.password);
    }
    oss << " connect_timeout=5";
    return oss.str();
}

Database::Database(const DbConfig& config) : config_(config) {
    try {
        const std::string connStr = buildConnectionString(config_);
        conn_ = std::make_unique<pqxx::connection>(connStr);
        if (!conn_->is_open()) {
            throw std::runtime_error("PostgreSQL connection opened in closed state.");
        }
        Logger::instance().info("Connected to PostgreSQL database '" + config_.dbname +
                                "' at " + config_.host + ":" + std::to_string(config_.port));
    } catch (const std::exception& ex) {
        Logger::instance().error(std::string("Database connection failed: ") + ex.what());
        throw std::runtime_error(
            "Unable to connect to PostgreSQL at " + config_.host + ":" +
            std::to_string(config_.port) + " (db=" + config_.dbname + "): " + ex.what());
    }
}

pqxx::connection& Database::connection() {
    if (!conn_ || !conn_->is_open()) {
        throw std::runtime_error("Database connection is not open.");
    }
    return *conn_;
}

bool Database::isOpen() const {
    return conn_ && conn_->is_open();
}

void Database::ensureSchema() {
    pqxx::work txn(connection());
    try {
        txn.exec(R"SQL(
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
        )SQL");
        txn.commit();
        Logger::instance().debug("Verified PostgreSQL 'students' schema.");
    } catch (const std::exception& ex) {
        txn.abort();
        Logger::instance().error(std::string("Schema initialization failed: ") + ex.what());
        throw;
    }
}

} // namespace sis
