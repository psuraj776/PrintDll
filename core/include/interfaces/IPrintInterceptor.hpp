#pragma once

#include "../common/Result.hpp"
#include <memory>
#include <string>

namespace PrintCapture {
namespace Core {
/**
 * @interface IPrintInterceptor
 * @brief Abstract interface for all print interception mechanisms
 * 
 * Every interception technique (GDI hooks, spooler monitoring, CUPS, etc.)
 * implements this interface.
 */

class IPrintInterceptor {
public:
    virtual ~IPrintInterceptor() = default;

    /**
     * @brief Start intercepting print jobs
     * @return Success or error details
     */
    virtual Result<void> Start() = 0;

    /**
     * @brief Stop interception and clean up
     * @return Success or error details
     */
    virtual Result<void> Sop() = 0;

    /**
     * @brief Check if currently active
     */
    virtual bool IsActive() const = 0;

    /**
     * @brief Get human-readable name
     * @return Name like "GDI Hook Interceptor"
     */
    virtual std::string GetName() const = 0;

    /**
     * @brief Get detailed description
     * @return Description of capabilities
     */
    virtual std::string GetDescription() const = 0;

    
};

} // namespace Core
} // namespace PrintCapture