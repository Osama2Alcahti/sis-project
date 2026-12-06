#pragma once

#include <fstream>
#include <mutex>
#include <string>

namespace sis {

enum class LogLevel {
    DEBUG = 0,
    INFO  = 1,
    WARN  = 2,
    ERROR = 3
};

class Logger {
public:
    static Logger& instance();

    void configure(const std::string& logFilePath, LogLevel minLevel);
    void configureFromEnv();

    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);

    static LogLevel parseLevel(const std::string& levelStr);
    static std::string levelToString(LogLevel level);

private:
    Logger() = default;
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::string currentTimestamp() const;

    std::mutex mutex_;
    std::ofstream file_;
    LogLevel minLevel_ = LogLevel::INFO;
};

} // namespace sis
