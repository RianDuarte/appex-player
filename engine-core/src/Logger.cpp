#include "engine-core/Logger.hpp"
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>

namespace appex {

class Logger::Impl {
public:
    std::shared_ptr<spdlog::logger> logger;

    static spdlog::level::level_enum ToSpdlog(LogLevel lvl) {
        switch (lvl) {
            case LogLevel::TRACE: return spdlog::level::trace;
            case LogLevel::DEBUG: return spdlog::level::debug;
            case LogLevel::INFO:  return spdlog::level::info;
            case LogLevel::WARN:  return spdlog::level::warn;
            case LogLevel::ERROR: return spdlog::level::err;
            case LogLevel::CRITICAL: return spdlog::level::critical;
            case LogLevel::OFF:   return spdlog::level::off;
        }
        return spdlog::level::info;
    }
};

Logger& Logger::Instance() {
    static Logger instance;
    return instance;
}

void Logger::Init(const std::string& filePath, LogLevel level) {
    m_impl = std::make_unique<Impl>();

    try {
        auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        consoleSink->set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");

        auto fileSink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            filePath, 5 * 1024 * 1024, 3);
        fileSink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");

        std::vector<spdlog::sink_ptr> sinks{ fileSink, consoleSink };
        m_impl->logger = std::make_shared<spdlog::logger>("appex", sinks.begin(), sinks.end());
        m_impl->logger->set_level(Impl::ToSpdlog(level));
        m_impl->logger->flush_on(spdlog::level::warn);

        spdlog::register_logger(m_impl->logger);
    }
    catch (const spdlog::spdlog_ex& ex) {
        spdlog::warn("Logger init failed: {}", ex.what());
    }
}

void Logger::Shutdown() {
    if (m_impl && m_impl->logger) {
        m_impl->logger->flush();
    }
    m_impl.reset();
}

void Logger::SetLevel(LogLevel level) {
    if (m_impl && m_impl->logger) {
        m_impl->logger->set_level(Impl::ToSpdlog(level));
    }
}

void Logger::Log(LogLevel level, std::source_location loc, const std::string& message) {
    if (!m_impl || !m_impl->logger) return;
    m_impl->logger->log(Impl::ToSpdlog(level),
        "[{}:{}] {}", loc.file_name(), loc.line(), message);
}

} // namespace appex
