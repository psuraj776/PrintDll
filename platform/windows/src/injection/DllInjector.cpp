#include "injection/DllInjector.hpp"
#include <sstream>

namespace PrintCapture {
namespace Windows {

// Constructor
DllInjector::DllInjector(std::shared_ptr<PrintCapture::Core::ILogger> logger)
    : logger_(std::move(logger)) {
        if (logger_) {
            logger_->Info("DllInjector initialized.");
        }
}

// Destructor
DllInjector::~DllInjector() {
    if (logger_) {
        logger_->Info("DllInjector destroyed.");
    }
}

// Helper to get last error as string
std::string DllInjector::GetLastErrorAsString() {
    DWORD errorCode = ::GetLastError();
    if (errorCode == 0) {
        return "No error.";
    }

    // Ask windows to format the error message
    LPSTR messageBuffer = nullptr;
    size_t size = FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, 
        errorCode, 
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), 
        (LPSTR)&messageBuffer, 
        0, 
        nullptr
    );


    std::string message(messageBuffer, size);

    // Free the buffer allocated by FormatMessage
    ::LocalFree(messageBuffer);

    // Build final error string
    std::ostringstream oss;
    oss << "Error " << errorCode << ": " << message;
    return oss.str();
}

// Helper: Cleanup handle
void DllInjector::CleanupHandle(HANDLE& handle) {
    if (handle && handle != INVALID_HANDLE_VALUE) {
        ::CloseHandle(handle);
        handle = nullptr;
    }
}

// Main injection method - orchestrates all 6 steps
PrintCapture::Core::Result<void> DllInjector::InjectDll(
    PrintCapture::Core::ProcessId targetProcessId, 
    const std::wstring& dllPath) 
{
    if (logger_) {
        logger_->Info("Starting DLL injection for process ID: " + std::to_string(targetProcessId));
    }

    HANDLE hProcess = nullptr;
    void* remoteMemory = nullptr;
    HANDLE hThread = nullptr;

    // Step 1: Open the target process
    auto processResult = OpenTargetProcess(targetProcessId);
    if (!processResult) {
        return PrintCapture::Core::Result<void>::Error(
            "Failed to open target process: " + processResult.ErrorMessage());
    }
    hProcess = processResult.Value();

    // Step 2: Allocate memory in target process for DLL path
    size_t dllPathSize = (dllPath.length() + 1) * sizeof(wchar_t);  // +1 for null terminator
    auto memResult = AllocateMemoryInTarget(hProcess, dllPathSize);
    if (!memResult) {
        CleanupHandle(hProcess);
        return PrintCapture::Core::Result<void>::Error(
            "Failed to allocate memory in target process: " + memResult.ErrorMessage());
    }
    remoteMemory = memResult.Value();

    // Step 3: Write DLL path to target memory
    auto writeResult = WriteDllPathToTarget(hProcess, remoteMemory, dllPath);
    if (!writeResult) {
        ::VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CleanupHandle(hProcess);
        return PrintCapture::Core::Result<void>::Error(
            "Failed to write DLL path to target process: " + writeResult.ErrorMessage());
    }

    // Step 4: Get LoadLibraryW address
    auto loadLibResult = GetLoadLibraryAddress();
    if (!loadLibResult) {
        ::VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CleanupHandle(hProcess);
        return PrintCapture::Core::Result<void>::Error(
            "Failed to get LoadLibraryW address: " + loadLibResult.ErrorMessage());
    }
    void* loadLibraryAddr = loadLibResult.Value();

    // Step 5: Create remote thread to execute LoadLibraryW
    auto threadResult = CreateRemoteThreadInTarget(hProcess, loadLibraryAddr, remoteMemory);
    if (!threadResult) {
        ::VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CleanupHandle(hProcess);
        return PrintCapture::Core::Result<void>::Error(
            "Failed to create remote thread in target process: " + threadResult.ErrorMessage());
    }
    hThread = threadResult.Value();

    // Step 6: Wait for thread to complete
    auto waitResult = WaitForRemoteThread(hThread);

    // Cleanup resources (always do this, even on success)
    ::VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
    CleanupHandle(hThread);
    CleanupHandle(hProcess);

    if (!waitResult) {
        return PrintCapture::Core::Result<void>::Error(
            "Remote thread failed: " + waitResult.ErrorMessage());
    }

    if (logger_) {
        logger_->Info("DLL injection completed successfully.");
    }

    return PrintCapture::Core::Result<void>::Success();
}

// Step 1: Open target process with required permissions
PrintCapture::Core::Result<HANDLE> DllInjector::OpenTargetProcess(
    PrintCapture::Core::ProcessId targetProcessId)
{
    if(logger_) {
        logger_->Debug("Opening target process with ID: " + std::to_string(targetProcessId));
    }

    // Open with permissions needed for injection
    HANDLE hProcess = ::OpenProcess(
        PROCESS_CREATE_THREAD |    // CreateRemoteThread needs this
        PROCESS_VM_OPERATION |     // VirtualAllocEx needs this
        PROCESS_VM_WRITE |         // WriteProcessMemory needs this
        PROCESS_QUERY_INFORMATION, // Optional: for validation
        FALSE,                     // Don't inherit handle to child processes
        targetProcessId            // Target process ID
    );
    if (hProcess == nullptr) {
        return PrintCapture::Core::Result<HANDLE>::Error("Failed to open target process: " + GetLastErrorAsString());
    }

    return PrintCapture::Core::Result<HANDLE>::Success(hProcess);
}

// Step 2: Allocate memory in target process for DLL path
PrintCapture::Core::Result<void*> DllInjector::AllocateMemoryInTarget(
    HANDLE hProcess, size_t size)
{
    if(logger_) {
        logger_->Debug("Allocating memory in target process.");
    }

    void* remoteAddr = ::VirtualAllocEx(
        hProcess,                 // Target process handle
        nullptr,                  // Let Windows choose the address
        size,                     // Number of bytes to allocate
        MEM_COMMIT | MEM_RESERVE, // Reserve and commit in one step
        PAGE_READWRITE            // Memory protection: readable and writable
    );

    if (remoteAddr == nullptr) {
        return PrintCapture::Core::Result<void*>::Error("Failed to allocate memory in target process: " + GetLastErrorAsString());
    }

    if (logger_) {
        logger_->Debug("Allocated memory at address: 0x" + 
                       std::to_string(reinterpret_cast<uintptr_t>(remoteAddr)));
    }

    return PrintCapture::Core::Result<void*>::Success(remoteAddr);
}

// Step 3: Write DLL path string to allocated memory
PrintCapture::Core::Result<void> DllInjector::WriteDllPathToTarget(
    HANDLE hProcess, void* remoteAddr, const std::wstring& dllPath)
{
    if(logger_) {
        logger_->Debug("Writing DLL path to target process memory: " +
            std::string(dllPath.begin(), dllPath.end()));
    }

    size_t pathSize = (dllPath.length() + 1) * sizeof(wchar_t);
    SIZE_T bytesWritten = 0;

    BOOL result = ::WriteProcessMemory(
        hProcess,         // Target process handle
        remoteAddr,       // Where to write in target process
        dllPath.c_str(),  // Source data (our DLL path string)
        pathSize,         // Number of bytes to write
        &bytesWritten     // Output: actual bytes written
    );

    if (!result || bytesWritten != pathSize) {
        return PrintCapture::Core::Result<void>::Error("Failed to write DLL path to target process: " + GetLastErrorAsString());
    }

    if (logger_) {
        logger_->Debug("Wrote " + std::to_string(bytesWritten) + " bytes");
    }

    return PrintCapture::Core::Result<void>::Success();
}

// Step 4: Get LoadLibraryW address from kernel32.dll
PrintCapture::Core::Result<void*> DllInjector::GetLoadLibraryAddress() 
{
    if (logger_) {
        logger_->Debug("Getting address of LoadLibraryW.");
    }

    // Get handle to kernel32.dll (already loaded in every process)
    HMODULE hKernel32 = ::GetModuleHandleA("kernel32.dll");
    if (hKernel32 == nullptr) {
        return PrintCapture::Core::Result<void*>::Error("Failed to get handle of kernel32.dll: " + GetLastErrorAsString());
    }

    // Get address of LoadLibraryW function
    void* loadLibraryAddr = reinterpret_cast<void*>(::GetProcAddress(hKernel32, "LoadLibraryW"));
    if (loadLibraryAddr == nullptr) {
        return PrintCapture::Core::Result<void*>::Error("Failed to get address of LoadLibraryW: " + GetLastErrorAsString());
    }

    if (logger_) {
        logger_->Debug("Successfully obtained LoadLibraryW address: 0x" + 
            std::to_string(reinterpret_cast<uintptr_t>(loadLibraryAddr)));
    }

    return PrintCapture::Core::Result<void*>::Success(loadLibraryAddr);
}

// Step 5: Create remote thread
PrintCapture::Core::Result<HANDLE> DllInjector::CreateRemoteThreadInTarget(
    HANDLE hProcess, void* startAddr, void* parameter) {
    
    if (logger_) {
        logger_->Debug("Creating remote thread");
    }

    DWORD threadId = 0;
    HANDLE hThread = ::CreateRemoteThread(
        hProcess,              // Target process handle
        nullptr,               // Default security attributes
        0,                     // Default stack size
        reinterpret_cast<LPTHREAD_START_ROUTINE>(startAddr), // LoadLibraryW address
        parameter,             // DLL path string (in target's memory)
        0,                     // Start immediately (not suspended)
        &threadId              // Output: thread ID
    );

    if (hThread == nullptr) {
        return PrintCapture::Core::Result<HANDLE>::Error(
            "CreateRemoteThread failed: " + GetLastErrorAsString()
        );
    }

    if (logger_) {
        logger_->Debug("Remote thread created with ID: " + std::to_string(threadId));
    }

    return PrintCapture::Core::Result<HANDLE>::Success(hThread);
}

// Step 6: Wait for thread completion
PrintCapture::Core::Result<void> DllInjector::WaitForRemoteThread(HANDLE hThread) {
    
    if (logger_) {
        logger_->Debug("Waiting for remote thread to complete");
    }

    // Wait up to 5 seconds for the thread to finish
    DWORD waitResult = ::WaitForSingleObject(hThread, 5000);

    if (waitResult == WAIT_TIMEOUT) {
        return PrintCapture::Core::Result<void>::Error(
            "Remote thread timed out (LoadLibrary took too long)"
        );
    }

    if (waitResult == WAIT_FAILED) {
        return PrintCapture::Core::Result<void>::Error(
            "WaitForSingleObject failed: " + GetLastErrorAsString()
        );
    }

    // Check if LoadLibrary succeeded by getting thread exit code
    DWORD exitCode = 0;
    if (!::GetExitCodeThread(hThread, &exitCode)) {
        return PrintCapture::Core::Result<void>::Error(
            "GetExitCodeThread failed: " + GetLastErrorAsString()
        );
    }

    // LoadLibraryW returns HMODULE (non-zero on success, NULL on failure)
    if (exitCode == 0) {
        return PrintCapture::Core::Result<void>::Error(
            "LoadLibraryW failed in target process (returned NULL)"
        );
    }

    if (logger_) {
        logger_->Info("Remote thread completed successfully. DLL module handle: 0x" + 
                      std::to_string(exitCode));
    }

    return PrintCapture::Core::Result<void>::Success();
}

} // namespace Windows
} // namespace PrintCapture