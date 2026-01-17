#pragma once

#include <memory>
#include <string>

namespace PrintCapture {
namespace Core {

class PrintJob;

/**
 * @interface IPrintJobObserver
 * @brief Interface for observing print job events
 * 
 * Implementers of this interface can receive notifications about print job lifecycle events.
 */
class IPrintJobObserver {
public:
    virtual ~IPrintJobObserver() = default;

    /**
     * @brief Called when a print job is started
     * @param job Shared pointer to the PrintJob that has started
     */
    virtual void OnPrintJobStarted(std::shared_ptr<PrintJob> job) = 0;

    /**
     * @brief Called when print job data is processed
     * @param job Shared pointer to the PrintJob
     * @param bytesProcessed Number of bytes processed
     */
    virtual void OnPrintJobData(std::shared_ptr<PrintJob> job, size_t bytesProcessed) = 0;

    /**
     * @brief Called when a print job is completed successfully
     * @param job Shared pointer to the PrintJob that has completed
     */
    virtual void OnPrintJobCompleted(std::shared_ptr<PrintJob> job) = 0;    

    /**
     * @brief Called when a print job fails
     * @param job Shared pointer to the PrintJob that has failed
     * @param errorMessage Description of the failure
     */
    virtual void OnPrintJobFailed(std::shared_ptr<PrintJob> job, const std::string& errorMessage) = 0;
};

} // namespace Core
} // namespace PrintCapture