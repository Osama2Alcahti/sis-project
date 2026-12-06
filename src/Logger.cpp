#include "Logger.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace sis {

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

Logger::~Logger() {
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
}

void Logger::configure(const std::string& logFilePath, LogLevel minLevel) {
    std::lock_guard<std::mutex> lock(mutex_);
    minLevel_ = minLevel;

    if (file_.is_open()) {
        file_.close();
    }

    if (!logFilePath.empty()) {
        std::error_code ec;
        std::filesystem::path p(logFilePath);
        if (p.has_parent_path()) {
            std::filesystem::create_directories(p.parent_path(), ec);
        }
        file_.open(logFilePath, std::ios::out | std::ios::app);
    }
}

void Logger::configureFromEnv() {
    const char* fileEnv = std::getenv("SIS_LOG_FILE");
    const char* levelEnv = std::getenv("SIS_LOG_LEVEL");

    std::string filePath = (fileEnv != nullptr) ? std::string(fileEnv) : "";
    LogLevel level = (levelEnv != nullptr) ? parseLevel(levelEnv) : LogLevel::INFO;
    configure(filePath, level);
}

void Logger::log(LogLevel level, const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (static_cast<int>(level) < static_cast<int>(minLevel_)) {
        return;
    }

    const std::string formatted =
        "[" + currentTimestamp() + "] [" + levelToString(level) + "] " + message;

    if (file_.is_open()) {
        file_ << formatted << '\n';
        file_.flush();
    }

    if (level == LogLevel::WARN || level == LogLevel::ERROR) {
        std::cerr << formatted << '\n';
    }
}

void Logger::debug(const std::string& message) { log(LogLevel::DEBUG, message); }
void Logger::info(const std::string& message)  { log(LogLevel::INFO, message); }
void Logger::warn(const std::string& message)  { log(LogLevel::WARN, message); }
void Logger::error(const std::string& message) { log(LogLevel::ERROR, message); }

LogLevel Logger::parseLevel(const std::string& levelStr) {
    std::string upper = levelStr;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    if (upper == "DEBUG") return LogLevel::DEBUG;
    if (upper == "WARN" || upper == "WARNING") return LogLevel::WARN;
    if (upper == "ERROR") return LogLevel::ERROR;
    return LogLevel::INFO;
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO";
        case LogLevel::WARN:  return "WARN";
        case LogLevel::ERROR: return "ERROR";
    }
    return "INFO";
}

std::string Logger::currentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm utcTm{};
#if defined(_WIN32)
    gmtime_s(&utcTm, &tt);
#else
    gmtime_r(&tt, &utcTm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&utcTm, "%Y-%m-%d %H:%M:%S UTC");
    return oss.str();
}

} // namespace sis
