#pragma once

#include "common/Result.hpp"
#include "common/Types.hpp"
#include "interfaces/ILogger.hpp"
#include <memory>
#include <string>
#include <sys/types.h>

namespace PrintCapture {
namespace Linux {

class LinuxInjector {
public:
    explicit LinuxInjector(std::shared_ptr<Core::ILogger> logger);
    ~LinuxInjector();
    
    // Inject a shared library into a target process
    // @param targetPid: Process ID to inject into
    // @param soPath: Full path to .so file (must exist)
    // @return Result<void>: Success or error message
    Core::Result<void> InjectLibrary(Core::ProcessId targetPid, const std::string& soPath);

private:
    // Step 1: Attach to target process using ptrace
    Core::Result<void> AttachToProcess(pid_t pid);
    
    // Step 2: Detach from target process
    Core::Result<void> DetachFromProcess(pid_t pid);
    
    // Step 3: Read memory from target process
    Core::Result<void> ReadMemory(pid_t pid, void* addr, void* buffer, size_t size);
    
    // Step 4: Write memory to target process
    Core::Result<void> WriteMemory(pid_t pid, void* addr, const void* buffer, size_t size);
    
    // Step 5: Get CPU registers from target process
    Core::Result<void*> GetInstructionPointer(pid_t pid);
    
    // Step 6: Set CPU registers in target process
    Core::Result<void> SetInstructionPointer(pid_t pid, void* addr);
    
    // Step 7: Find dlopen address in target's libc
    Core::Result<void*> FindDlopenAddress(pid_t pid);
    
    // Step 8: Find free memory region in target process
    Core::Result<void*> FindFreeMemory(pid_t pid, size_t size);
    
    // Step 9: Execute shellcode in target process
    Core::Result<void> ExecuteShellcode(pid_t pid, void* shellcodeAddr, void* parameter);
    
    // Helper: Get error string from errno
    static std::string GetErrorString(int errorCode);
    
    std::shared_ptr<Core::ILogger> logger_;
};

} // namespace Linux
} // namespace PrintCapture