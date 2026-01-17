#pragma once

#include <vector>
#include <memory>
#include <string>
#include "IPrintInterceptor.hpp"

namespace PrintCapture {
namespace Core {

/**
 * @interface IPlatformAdapter
 * @brief Factory for creating platform-specific interceptors
 * 
 * PATTERN: Abstract Factory
 * 
 * Each platform (Windows, Linux, macOS) provides an implementation
 * that knows how to create the appropriate interceptors for that OS.
 * 
 * WHY THIS EXISTS:
 * - Core code doesn't know about platform details
 * - Apps can load the right platform adapter at runtime
 * - Easy to add new platforms without changing core
 * 
 * USAGE:
 *   auto adapter = PlatformAdapterFactory::Create();
 *   auto interceptors = adapter->GetAvailableInterceptors();
 *   interceptors[0]->Start();
 */
class IPlatformAdapter {
public:
    virtual ~IPlatformAdapter() = default;

    /**
     * @brief Get all available interceptors for this platform
     * @return Vector of interceptors (user chooses which to use)
     * 
     * Windows might return: [GdiInterceptor, WinspoolInterceptor, SpoolMonitor]
     * Linux might return: [CupsInterceptor]
     */
    virtual std::vector<std::shared_ptr<IPrintInterceptor>> GetAvailableInterceptors() const = 0;

    /**
     * @brief Get the platform name
     * @return "Windows", "Linux", "macOS", etc.
     */
    virtual std::string GetPlatformName() const = 0;

    /**
     * @brief Check if this platform supports a specific interception type
     * @param type Type name (e.g., "gdi_hook", "cups_filter")
     * @return true if supported on this platform
     */
    virtual bool SupportsInterceptionType(const std::string& type) const = 0;
};

/**
 * @class PlatformAdapterFactory
 * @brief Factory for creating the correct platform adapter
 * 
 * This is implemented in platform-specific code and linked at build time.
 * 
 * On Windows: Links WindowsPlatformAdapter implementation
 * On Linux: Links LinuxPlatformAdapter implementation
 */
class PlatformAdapterFactory {
public:
    /**
     * @brief Create the platform adapter for the current OS
     * @return Platform-specific adapter implementation
     * 
     * Implementation is in platform-specific code:
     * - platform/windows/src/platform/WindowsPlatformAdapter.cpp
     * - platform/linux/src/platform/LinuxPlatformAdapter.cpp
     */
    static std::unique_ptr<IPlatformAdapter> Create();
};

} // namespace Core
} // namespace PrintCapture