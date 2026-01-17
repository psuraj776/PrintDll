#pragma once

#include <string>

namespace PrintCapture {
namespace Core {

/**
 * @enum LogLevel
 * @brief Logging severity levels
 */
enum class LogLevel {
    Debug,      // Detailed debug information
    Info,       // General informational messages
    Warning,    // Warning messages
    Error,      // Error messages
    Critical    // Critical failures
};

/**
 * @interface ILogger
 * @brief Abstract logging interface
 * 
 * Allows pluggable logging backends (console, file, system log, etc.)
 * 
 * Implementations only need to override Log().
 * Convenience methods (Debug, Info, etc.) are provided.
 */
class ILogger {
public:
    virtual ~ILogger() = default;

    /**
     * @brief Log a message at the specified level
     * @param level Severity level
     * @param message The message to log
     * 
     * This is the ONLY method implementations must override.
     */
    virtual void Log(LogLevel level, const std::string& message) = 0;

    /**
     * @brief Convenience method for debug logs
     * 
     * Default implementation calls Log(LogLevel::Debug, message).
     * Can be overridden if needed.
     */
    virtual void Debug(const std::string& message) {
        Log(LogLevel::Debug, message);
    }

    /**
     * @brief Convenience method for info logs
     */
    virtual void Info(const std::string& message) {
        Log(LogLevel::Info, message);
    }

    /**
     * @brief Convenience method for warnings
     */
    virtual void Warning(const std::string& message) {
        Log(LogLevel::Warning, message);
    }

    /**
     * @brief Convenience method for errors
     */
    virtual void Error(const std::string& message) {
        Log(LogLevel::Error, message);
    }

    /**
     * @brief Convenience method for critical errors
     */
    virtual void Critical(const std::string& message) {
        Log(LogLevel::Critical, message);
    }
};

} // namespace Core
} // namespace PrintCapture