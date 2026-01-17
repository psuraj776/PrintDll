#include "injection/LinuxInjector.hpp"
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/mman.h>
#include <unistd.h>
#include <dlfcn.h>
#include <errno.h>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>

namespace PrintCapture {
namespace Linux {

// Constructor
LinuxInjector::LinuxInjector(std::shared_ptr<Core::ILogger> logger)
    : logger_(std::move(logger)) {
    if (logger_) {
        logger_->Info("LinuxInjector initialized");
    }
}

// Destructor
LinuxInjector::~LinuxInjector() {
    if (logger_) {
        logger_->Info("LinuxInjector destroyed");
    }
}

// Helper: Convert errno to string
std::string LinuxInjector::GetErrorString(int errorCode) {
    char buffer[256];
    // strerror_r is thread-safe version of strerror
    strerror_r(errorCode, buffer, sizeof(buffer));
    
    std::ostringstream oss;
    oss << "Error " << errorCode << ": " << buffer;
    return oss.str();
}

// Main injection method - orchestrates all steps
Core::Result<void> LinuxInjector::InjectLibrary(
    Core::ProcessId targetPid, 
    const std::string& soPath) {
    
    if (logger_) {
        logger_->Info("Starting library injection into PID " + std::to_string(targetPid));
    }

    pid_t pid = static_cast<pid_t>(targetPid);
    
    // Validate .so file exists
    std::ifstream file(soPath);
    if (!file.good()) {
        return Core::Result<void>::Error("Shared library not found: " + soPath);
    }
    file.close();

    // Step 1: Attach to target process
    auto attachResult = AttachToProcess(pid);
    if (!attachResult) {
        return Core::Result<void>::Error(
            "Failed to attach to process: " + attachResult.ErrorMessage());
    }

    // From here, we MUST detach on any error to avoid leaving process frozen
    
    // Step 2: Find dlopen address in target's libc
    auto dlopenResult = FindDlopenAddress(pid);
    if (!dlopenResult) {
        DetachFromProcess(pid);
        return Core::Result<void>::Error(
            "Failed to find dlopen: " + dlopenResult.ErrorMessage());
    }
    void* dlopenAddr = dlopenResult.Value();

    // Step 3: Find free memory for .so path and shellcode
    size_t memoryNeeded = soPath.length() + 1 + 512;  // path + shellcode
    auto memResult = FindFreeMemory(pid, memoryNeeded);
    if (!memResult) {
        DetachFromProcess(pid);
        return Core::Result<void>::Error(
            "Failed to find free memory: " + memResult.ErrorMessage());
    }
    void* remoteMemory = memResult.Value();

    // Step 4: Write .so path to target memory
    auto writeResult = WriteMemory(pid, remoteMemory, soPath.c_str(), soPath.length() + 1);
    if (!writeResult) {
        DetachFromProcess(pid);
        return Core::Result<void>::Error(
            "Failed to write library path: " + writeResult.ErrorMessage());
    }

    // Step 5: Calculate shellcode address (after the path string)
    void* shellcodeAddr = static_cast<char*>(remoteMemory) + soPath.length() + 1;
    // Align to 8 bytes for x86_64
    shellcodeAddr = reinterpret_cast<void*>(
        (reinterpret_cast<uintptr_t>(shellcodeAddr) + 7) & ~7UL
    );

    // Step 6: Execute shellcode to call dlopen
    auto execResult = ExecuteShellcode(pid, shellcodeAddr, remoteMemory);
    
    // Step 7: Always detach
    DetachFromProcess(pid);

    if (!execResult) {
        return Core::Result<void>::Error(
            "Shellcode execution failed: " + execResult.ErrorMessage());
    }

    if (logger_) {
        logger_->Info("Library injection completed successfully");
    }

    return Core::Result<void>::Success();
}

// Step 1: Attach to target process using ptrace
Core::Result<void> LinuxInjector::AttachToProcess(pid_t pid) {
    if (logger_) {
        logger_->Debug("Attaching to process " + std::to_string(pid));
    }

    // Send PTRACE_ATTACH request
    if (ptrace(PTRACE_ATTACH, pid, nullptr, nullptr) == -1) {
        return Core::Result<void>::Error(
            "ptrace(PTRACE_ATTACH) failed: " + GetErrorString(errno));
    }

    // Wait for process to stop (becomes SIGSTOP state)
    int status;
    if (waitpid(pid, &status, 0) == -1) {
        // Attachment failed, try to detach
        ptrace(PTRACE_DETACH, pid, nullptr, nullptr);
        return Core::Result<void>::Error(
            "waitpid() failed: " + GetErrorString(errno));
    }

    // Check if process actually stopped
    if (!WIFSTOPPED(status)) {
        ptrace(PTRACE_DETACH, pid, nullptr, nullptr);
        return Core::Result<void>::Error(
            "Process did not stop after attach");
    }

    if (logger_) {
        logger_->Debug("Successfully attached to process");
    }

    return Core::Result<void>::Success();
}

// Step 2: Detach from target process
Core::Result<void> LinuxInjector::DetachFromProcess(pid_t pid) {
    if (logger_) {
        logger_->Debug("Detaching from process " + std::to_string(pid));
    }

    // Detach and let process continue running
    if (ptrace(PTRACE_DETACH, pid, nullptr, nullptr) == -1) {
        return Core::Result<void>::Error(
            "ptrace(PTRACE_DETACH) failed: " + GetErrorString(errno));
    }

    return Core::Result<void>::Success();
}

} // namespace Linux
} // namespace PrintCapture