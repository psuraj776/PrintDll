#pragma once

#include <string>
#include <vector>
#include <chrono>
#include "../common/Types.hpp"

namespace PrintCapture {
namespace Core {

/**
 * @class PrintJob
 * @brief Represents a single print job captured by the system
 * 
 * This is the core data model. Every interception technique
 * populates this structure with whatever information it can extract.
 * 
 * DESIGN:
 * - Some fields may be empty depending on interception point
 * - GDI hooks might know document name but not final format
 * - Spooler monitors know format but might not know the app
 */
class PrintJob {
public:
    PrintJob();
    ~PrintJob() = default;

    // Identification
    std::string jobId;                    // Unique job identifier

    // Status & Interception
    PrintJobStatus status;               // Current job status
    InterceptionPoint interceptionPoint;      // Where it was intercepted
    PrintDataFormat dataFormat;           // Format of the print data

    // Source information
    std::string applicationName;               // Name of the source application
    ProcessId sourceProcessId;             // Process ID of the source application
    std::string userName;               // User who initiated the print job

    // Document information
    std::string documentName;             // Name of the document being printed
    std::string printerName;              // Target printer name
    int pageCount;                      // Number of pages
    int copies;                          // Number of copies

    // Print settings (optional)
    std::string paperSize;               // e.g., A4, Letter
    bool isColor;                               // Color or monochrome
    bool isDuplex;                         // Duplex printing

    // Data 
    std::vector<uint8_t> rawData;         // Raw print data (if captured)
    size_t dataSizeBytes;             // Size of the print data

    // Timestamps
    std::chrono::system_clock::time_point startTime;  // When the job started
    std::chrono::system_clock::time_point endTime;   // When the job ended

    // Error information
    std::string errorMessage;        // Error details if failed

    // Helper methods
    bool IsComplete() const;        // True if job is completed successfully
    std::string ToString() const;  // Human-readable summary
};

} // namespace Core
} // namespace PrintCapture