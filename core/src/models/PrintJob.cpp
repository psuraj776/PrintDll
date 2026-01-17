#include "../../include/models/PrintJob.hpp"
#include <sstream>

namespace PrintCapture {
namespace Core {

PrintJob::PrintJob()
    : status(PrintJobStatus::Unknown)
    , interceptionPoint(InterceptionPoint::Unknown)
    , dataFormat(PrintDataFormat::Unknown)
    , sourceProcessId(0)
    , pageCount(0)
    , copies(1)
    , isColor(false)
    , isDuplex(false)
    , dataSizeBytes(0)
    , startTime(std::chrono::system_clock::now())
{
}

bool PrintJob::IsComplete() const {
    return status == PrintJobStatus::Completed || 
           status == PrintJobStatus::Failed || 
           status == PrintJobStatus::Cancelled;
}

std::string PrintJob::ToString() const {
    std::ostringstream oss;
    oss << "PrintJob[" << jobId << "]:\n"
        << "  Status: " << Core::ToString(status) << "\n"
        << "  Interception Point: " << Core::ToString(interceptionPoint) << "\n"
        << "  Data Format: " << Core::ToString(dataFormat) << "\n"
        << "  Application: " << applicationName << " (PID: " << sourceProcessId << ")\n"
        << "  Document: " << documentName << "\n"
        << "  Printer: " << printerName << "\n"
        << "  Pages: " << pageCount << ", Copies: " << copies << "\n"
        << "  Data Size: " << dataSizeBytes << " bytes\n";
    
    if (!errorMessage.empty()) {
        oss << "  Error: " << errorMessage << "\n";
    }
    
    return oss.str();
}

} // namespace Core
} // namespace PrintCapture