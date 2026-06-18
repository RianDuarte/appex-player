#pragma once
#include "Types.hpp"
#include <memory>
#include <string>
#include <source_location>
#include <format>

namespace appex {

#define LOG_TRACE(...)    Logger::Instance().Trace(std::source_location::current(), __VA_ARGS__)
#define LOG_DEBUG(...)    Logger::Instance().Debug(std::source_location::current(), __VA_ARGS__)
#define LOG_INFO(...)     Logger::Instance().Info(std::source_location::current(), __VA_ARGS__)
#define LOG_WARN(...)     Logger::Instance().Warn(std::source_location::current(), __VA_ARGS__)
#define LOG_ERROR(...)    Logger::Instance().Error(std::source_location::current(), __VA_ARGS__)
#define LOG_CRITICAL(...) Logger::Instance().Critical(std::source_location::current(), __VA_ARGS__)

class Logger {
public:
    static Logger& Instance();

    void Init(const std::string& filePath = "appex.log", LogLevel level = LogLevel::INFO);
    void Shutdown();
    void SetLevel(LogLevel level);

    template<typename... Args>
    void Trace(std::source_location loc, std::format_string<Args...> fmt, Args&&... args) {
        Log(LogLevel::TRACE, loc, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    void Debug(std::source_location loc, std::format_string<Args...> fmt, Args&&... args) {
        Log(LogLevel::DEBUG, loc, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    void Info(std::source_location loc, std::format_string<Args...> fmt, Args&&... args) {
        Log(LogLevel::INFO, loc, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    void Warn(std::source_location loc, std::format_string<Args...> fmt, Args&&... args) {
        Log(LogLevel::WARN, loc, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    void Error(std::source_location loc, std::format_string<Args...> fmt, Args&&... args) {
        Log(LogLevel::ERROR, loc, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    void Critical(std::source_location loc, std::format_string<Args...> fmt, Args&&... args) {
        Log(LogLevel::CRITICAL, loc, std::format(fmt, std::forward<Args>(args)...));
    }

    void Log(LogLevel level, std::source_location loc, const std::string& message);

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;

    Logger() = default;
    ~Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
};

} // namespace appex
