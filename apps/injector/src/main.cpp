#include <windows.h>
#include <iostream>
#include <iomanip>
#include <memory>
#include <string>
#include "injection/DllInjector.hpp"
#include "interfaces/ILogger.hpp"

// Simple console logger for testing
class ConsoleLogger : public PrintCapture::Core::ILogger {
public:
    void Log(PrintCapture::Core::LogLevel level, const std::string& message) override {
        // Get timestamp
        SYSTEMTIME st;
        ::GetLocalTime(&st);
        
        // Format: [HH:MM:SS] [LEVEL] Message
        std::cout << "[" 
                  << std::setfill('0') << std::setw(2) << st.wHour << ":"
                  << std::setfill('0') << std::setw(2) << st.wMinute << ":"
                  << std::setfill('0') << std::setw(2) << st.wSecond << "] ";
        
        switch (level) {
            case PrintCapture::Core::LogLevel::Debug:    std::cout << "[DEBUG] "; break;
            case PrintCapture::Core::LogLevel::Info:     std::cout << "[INFO]  "; break;
            case PrintCapture::Core::LogLevel::Warning:  std::cout << "[WARN]  "; break;
            case PrintCapture::Core::LogLevel::Error:    std::cout << "[ERROR] "; break;
            case PrintCapture::Core::LogLevel::Critical: std::cout << "[CRIT]  "; break;
        }
        
        std::cout << message << std::endl;
    }
};

int main(int argc, char* argv[]) {
    std::cout << "=== PrintCapture DLL Injector ===" << std::endl;
    std::cout << "Version 1.0.0" << std::endl;
    std::cout << std::endl;
    
    // Parse command line arguments
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <PID> <DLL_PATH>" << std::endl;
        std::cerr << std::endl;
        std::cerr << "Arguments:" << std::endl;
        std::cerr << "  PID       - Target process ID to inject into" << std::endl;
        std::cerr << "  DLL_PATH  - Path to DLL file to inject" << std::endl;
        std::cerr << std::endl;
        std::cerr << "Example:" << std::endl;
        std::cerr << "  " << argv[0] << " 1234 TestPayload.dll" << std::endl;
        std::cerr << "  " << argv[0] << " 5678 C:\\\\path\\\\to\\\\PrintHook.dll" << std::endl;
        return 1;
    }
    
    // Get target process ID
    DWORD targetPid = static_cast<DWORD>(std::atoi(argv[1]));
    if (targetPid == 0) {
        std::cerr << "Error: Invalid PID '" << argv[1] << "'" << std::endl;
        return 1;
    }
    
    // Get DLL path (convert to wide string)
    std::string dllPathNarrow = argv[2];
    std::wstring dllPath(dllPathNarrow.begin(), dllPathNarrow.end());
    
    // Check if DLL file exists
    if (::GetFileAttributesW(dllPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::wcerr << L"Error: DLL not found: " << dllPath << std::endl;
        return 1;
    }
    
    // Convert to absolute path (LoadLibraryW needs full path)
    wchar_t absolutePath[MAX_PATH];
    if (!::GetFullPathNameW(dllPath.c_str(), MAX_PATH, absolutePath, nullptr)) {
        std::cerr << "Error: Failed to get absolute path" << std::endl;
        return 1;
    }
    dllPath = absolutePath;
    
    std::wcout << L"Target PID: " << targetPid << std::endl;
    std::wcout << L"DLL Path:   " << dllPath << std::endl;
    std::cout << std::endl;
    
    // Create logger and injector
    auto logger = std::make_shared<ConsoleLogger>();
    PrintCapture::Windows::DllInjector injector(logger);
    
    // Perform injection
    std::cout << "Starting injection..." << std::endl;
    std::cout << std::string(50, '=') << std::endl;
    auto result = injector.InjectDll(targetPid, dllPath);
    std::cout << std::string(50, '=') << std::endl;
    
    if (result) {
        std::cout << std::endl;
        std::cout << "✓ Injection succeeded!" << std::endl;
        std::cout << std::endl;
        std::cout << "The DLL has been loaded into the target process." << std::endl;
        std::cout << "Check the target process for effects (e.g., message box)." << std::endl;
        return 0;
    } else {
        std::cerr << std::endl;
        std::cerr << "✗ Injection failed: " << result.ErrorMessage() << std::endl;
        std::cerr << std::endl;
        std::cerr << "Common causes:" << std::endl;
        std::cerr << "  - Process doesn't exist or already exited" << std::endl;
        std::cerr << "  - Insufficient privileges (try running as Administrator)" << std::endl;
        std::cerr << "  - Target is a protected system process" << std::endl;
        std::cerr << "  - DLL architecture mismatch (32-bit vs 64-bit)" << std::endl;
        return 1;
    }
}