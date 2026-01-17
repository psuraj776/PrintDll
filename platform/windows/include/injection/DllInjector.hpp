#pragma once

#include "common/Result.hpp"
#include "common/Types.hpp"
#include "interfaces/ILogger.hpp"
#include <memory>
#include <string>
#include <windows.h>

namespace PrintCapture {
namespace Windows {

class DllInjector {
public:
    explicit DllInjector(std::shared_ptr<PrintCapture::Core::ILogger> logger);
    ~DllInjector();

    // Inject the DLL into the target process
    Result<void> InjectDll(PrintCapture::Core::ProcessId targetProcessId, const std::wstring& dllPath);

private:
    // Step 1: Open target process
    Result<HANDLE> OpenTargetProcess(PrintCapture::Core::ProcessId targetProcessId);

    // Step 2: Allocate memory in target process
    Result<void*> AllocateMemoryInTarget(HANDLE hProcess, size_t size);

    // Step 3: Write DLL path to target process memory
    Result<void> WriteDllPathToTarget(HANDLE hProcess, void* remoteMemory,
                                      const std::wstring& dllPath);

    // Step 4: Get address of LoadLibraryW
    Result<void*> GetLoadLibraryAddress();

    // Step 5: Create remote thread to load the DLL
    Result<HANDLE> CreateRemoteThreadInTarget(HANDLE hProcess, void* loadLibraryAddr,
                                              void* remoteMemory);

    // Step 6: Wait for remote thread to complete
    Result<void> WaitForRemoteThread(HANDLE hThread);

    // Cleanup resources
    void CleanupHandle(HANDLE& handle);

    std::shared_ptr<PrintCapture::Core::ILogger> logger_;

    static std::string GetLastErrorAsString();
};

} // namespace Windows
} // namespace PrintCapture