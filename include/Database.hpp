#pragma once

#include <memory>
#include <pqxx/pqxx>
#include <string>

namespace sis {

struct DbConfig {
    std::string host = "sis-postgres";
    int port = 5432;
    std::string dbname = "sis_db";
    std::string user = "sis_user";
    std::string password = "";
};

class Database {
public:
    explicit Database(const DbConfig& config);
    ~Database() = default;

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    static DbConfig loadConfigFromEnv();
    static std::string buildConnectionString(const DbConfig& config);

    pqxx::connection& connection();
    bool isOpen() const;
    void ensureSchema();

private:
    DbConfig config_;
    std::unique_ptr<pqxx::connection> conn_;
};

} // namespace sis
