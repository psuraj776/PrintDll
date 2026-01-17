#pragma once

#include <cstdint>
#include <string>

namespace PrintCapture {
namespace Core {
    using ProcessId = uint32_t;
    using ThreadId = uint32_t;
    using Handle = void*;

    enum class PrintJobStatus {
        Completed,
        Failed,
        Cancelled,
        Paused,
        Printing,
        Queued,
        Unknown
    };

    enum class InterceptionPoint {
        GdiApi,
        WinspoolApi,
        SpoolerFile,
        PrintProcessor,
        CupsBackend,
        CupsFilter,
        Unknown
    };

    enum class PrintDataFormat {
        Raw,
        Emf,
        Xps,
        Pdf,
        Raster,
        Text,
        Unknown
    };

    //Helpers to convert enums to string for logging/debugging
    inline std::string ToString(PrintJobStatus status) {
        switch (status) {
            case PrintJobStatus::Completed: return "Completed";
            case PrintJobStatus::Failed: return "Failed";
            case PrintJobStatus::Cancelled: return "Cancelled";
            case PrintJobStatus::Paused: return "Paused";
            case PrintJobStatus::Printing: return "Printing";
            case PrintJobStatus::Queued: return "Queued";
            default: return "Unknown";
        }
    }
    inline std::string ToString(InterceptionPoint point) {
        switch (point) {
            case InterceptionPoint::GdiApi: return "GdiApi";
            case InterceptionPoint::WinspoolApi: return "WinspoolApi";
            case InterceptionPoint::SpoolerFile: return "SpoolerFile";
            case InterceptionPoint::PrintProcessor: return "PrintProcessor";
            case InterceptionPoint::CupsBackend: return "CupsBackend";
            case InterceptionPoint::CupsFilter: return "CupsFilter";
            default: return "Unknown";
        }
    }
    inline std::string ToString(PrintDataFormat format) {
        switch (format) {
            case PrintDataFormat::Raw: return "Raw";
            case PrintDataFormat::Emf: return "Emf";
            case PrintDataFormat::Xps: return "Xps";
            case PrintDataFormat::Pdf: return "Pdf";
            case PrintDataFormat::Raster: return "Raster";
            case PrintDataFormat::Text: return "Text";
            default: return "Unknown";
        }
    }
} // namespace Core
} // namespace PrintCapture