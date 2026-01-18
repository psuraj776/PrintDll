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

// Step 3: Read memory from target process
Core::Result<void> LinuxInjector::ReadMemory(
    pid_t pid, void* addr, void* buffer, size_t size) {
    
    if (logger_) {
        logger_->Debug("Reading " + std::to_string(size) + " bytes from 0x" + 
                       std::to_string(reinterpret_cast<uintptr_t>(addr)));
    }

    // ptrace reads in word-sized chunks (8 bytes on x86_64)
    size_t wordSize = sizeof(long);
    unsigned char* dst = static_cast<unsigned char*>(buffer);
    uintptr_t srcAddr = reinterpret_cast<uintptr_t>(addr);

    // Read word by word
    for (size_t i = 0; i < size; i += wordSize) {
        errno = 0;
        long word = ptrace(PTRACE_PEEKDATA, pid, srcAddr + i, nullptr);
        
        if (word == -1 && errno != 0) {
            return Core::Result<void>::Error(
                "ptrace(PTRACE_PEEKDATA) failed: " + GetErrorString(errno));
        }

        // Copy the word (or remaining bytes if less than wordSize)
        size_t bytesToCopy = std::min(wordSize, size - i);
        std::memcpy(dst + i, &word, bytesToCopy);
    }

    return Core::Result<void>::Success();
}

// Step 4: Write memory to target process
Core::Result<void> LinuxInjector::WriteMemory(
    pid_t pid, void* addr, const void* buffer, size_t size) {
    
    if (logger_) {
        logger_->Debug("Writing " + std::to_string(size) + " bytes to 0x" + 
                       std::to_string(reinterpret_cast<uintptr_t>(addr)));
    }

    // ptrace writes in word-sized chunks (8 bytes on x86_64)
    size_t wordSize = sizeof(long);
    const unsigned char* src = static_cast<const unsigned char*>(buffer);
    uintptr_t dstAddr = reinterpret_cast<uintptr_t>(addr);

    // Write word by word
    for (size_t i = 0; i < size; i += wordSize) {
        long word = 0;
        
        // If partial word at end, read existing data first
        if (i + wordSize > size) {
            errno = 0;
            word = ptrace(PTRACE_PEEKDATA, pid, dstAddr + i, nullptr);
            if (word == -1 && errno != 0) {
                return Core::Result<void>::Error(
                    "ptrace(PTRACE_PEEKDATA) failed: " + GetErrorString(errno));
            }
        }

        // Copy our data into the word
        size_t bytesToCopy = std::min(wordSize, size - i);
        std::memcpy(&word, src + i, bytesToCopy);

        // Write the word
        if (ptrace(PTRACE_POKEDATA, pid, dstAddr + i, word) == -1) {
            return Core::Result<void>::Error(
                "ptrace(PTRACE_POKEDATA) failed: " + GetErrorString(errno));
        }
    }

    return Core::Result<void>::Success();
}

// Step 5: Get instruction pointer from target process
Core::Result<void*> LinuxInjector::GetInstructionPointer(pid_t pid) {
    struct user_regs_struct regs;
    
    if (ptrace(PTRACE_GETREGS, pid, nullptr, &regs) == -1) {
        return Core::Result<void*>::Error(
            "ptrace(PTRACE_GETREGS) failed: " + GetErrorString(errno));
    }

    // RIP on x86_64, EIP on x86_32
    #ifdef __x86_64__
        void* rip = reinterpret_cast<void*>(regs.rip);
    #else
        void* rip = reinterpret_cast<void*>(regs.eip);
    #endif

    if (logger_) {
        logger_->Debug("Current RIP: 0x" + std::to_string(reinterpret_cast<uintptr_t>(rip)));
    }

    return Core::Result<void*>::Success(rip);
}

// Step 6: Set instruction pointer in target process
Core::Result<void> LinuxInjector::SetInstructionPointer(pid_t pid, void* addr) {
    struct user_regs_struct regs;
    
    // Get current registers
    if (ptrace(PTRACE_GETREGS, pid, nullptr, &regs) == -1) {
        return Core::Result<void>::Error(
            "ptrace(PTRACE_GETREGS) failed: " + GetErrorString(errno));
    }

    // Modify RIP/EIP
    #ifdef __x86_64__
        regs.rip = reinterpret_cast<unsigned long long>(addr);
    #else
        regs.eip = reinterpret_cast<unsigned long>(addr);
    #endif

    // Write back modified registers
    if (ptrace(PTRACE_SETREGS, pid, nullptr, &regs) == -1) {
        return Core::Result<void>::Error(
            "ptrace(PTRACE_SETREGS) failed: " + GetErrorString(errno));
    }

    if (logger_) {
        logger_->Debug("Set RIP to 0x" + std::to_string(reinterpret_cast<uintptr_t>(addr)));
    }

    return Core::Result<void>::Success();
}

// Step 7: Find dlopen address in target's libc
Core::Result<void*> LinuxInjector::FindDlopenAddress(pid_t pid) {
    if (logger_) {
        logger_->Debug("Finding dlopen address in target process");
    }

    // 1. Parse /proc/pid/maps to find libc base address
    std::string mapsPath = "/proc/" + std::to_string(pid) + "/maps";
    std::ifstream mapsFile(mapsPath);
    if (!mapsFile.is_open()) {
        return Core::Result<void*>::Error("Failed to open " + mapsPath);
    }

    void* libcBase = nullptr;
    std::string line;
    
    while (std::getline(mapsFile, line)) {
        // Look for libc.so line like:
        // 7f1234567000-7f1234678000 r-xp ... /lib/x86_64-linux-gnu/libc.so.6
        if (line.find("libc") != std::string::npos && 
            line.find(".so") != std::string::npos &&
            line.find("r-xp") != std::string::npos) {  // Executable region
            
            // Parse base address (first field)
            size_t dashPos = line.find('-');
            if (dashPos != std::string::npos) {
                std::string addrStr = line.substr(0, dashPos);
                libcBase = reinterpret_cast<void*>(std::stoull(addrStr, nullptr, 16));
                break;
            }
        }
    }
    mapsFile.close();

    if (!libcBase) {
        return Core::Result<void*>::Error("Could not find libc in target process maps");
    }

    if (logger_) {
        logger_->Debug("Found libc base at 0x" + 
                       std::to_string(reinterpret_cast<uintptr_t>(libcBase)));
    }

    // 2. Find dlopen in OUR process's libc
    void* ourDlopen = dlsym(RTLD_DEFAULT, "dlopen");
    if (!ourDlopen) {
        return Core::Result<void*>::Error("Failed to find dlopen symbol: " + std::string(dlerror()));
    }

    // 3. Find OUR libc base address
    void* ourLibcBase = nullptr;
    std::ifstream ourMaps("/proc/self/maps");
    while (std::getline(ourMaps, line)) {
        if (line.find("libc") != std::string::npos && 
            line.find(".so") != std::string::npos &&
            line.find("r-xp") != std::string::npos) {
            
            size_t dashPos = line.find('-');
            if (dashPos != std::string::npos) {
                std::string addrStr = line.substr(0, dashPos);
                ourLibcBase = reinterpret_cast<void*>(std::stoull(addrStr, nullptr, 16));
                break;
            }
        }
    }
    ourMaps.close();

    if (!ourLibcBase) {
        return Core::Result<void*>::Error("Could not find our own libc base");
    }

    // 4. Calculate offset from base
    uintptr_t offset = reinterpret_cast<uintptr_t>(ourDlopen) - 
                       reinterpret_cast<uintptr_t>(ourLibcBase);

    // 5. Apply offset to target's libc base
    void* targetDlopen = reinterpret_cast<void*>(
        reinterpret_cast<uintptr_t>(libcBase) + offset
    );

    if (logger_) {
        logger_->Debug("dlopen offset: 0x" + std::to_string(offset));
        logger_->Debug("Target dlopen at: 0x" + 
                       std::to_string(reinterpret_cast<uintptr_t>(targetDlopen)));
    }

    return Core::Result<void*>::Success(targetDlopen);
}

// Step 8: Find free memory region in target process
Core::Result<void*> LinuxInjector::FindFreeMemory(pid_t pid, size_t size) {
    if (logger_) {
        logger_->Debug("Finding free memory region (" + std::to_string(size) + " bytes)");
    }

    // Parse /proc/pid/maps to find a writable region
    std::string mapsPath = "/proc/" + std::to_string(pid) + "/maps";
    std::ifstream mapsFile(mapsPath);
    if (!mapsFile.is_open()) {
        return Core::Result<void*>::Error("Failed to open " + mapsPath);
    }

    void* freeAddr = nullptr;
    std::string line;

    while (std::getline(mapsFile, line)) {
        // Look for writable region: rw-p or rwxp
        if (line.find("rw") != std::string::npos) {
            // Parse address range
            size_t dashPos = line.find('-');
            size_t spacePos = line.find(' ');
            
            if (dashPos != std::string::npos && spacePos != std::string::npos) {
                std::string startStr = line.substr(0, dashPos);
                std::string endStr = line.substr(dashPos + 1, spacePos - dashPos - 1);
                
                uintptr_t start = std::stoull(startStr, nullptr, 16);
                uintptr_t end = std::stoull(endStr, nullptr, 16);
                size_t regionSize = end - start;

                // Check if region is large enough
                if (regionSize >= size) {
                    // Use middle of region to avoid overwriting important data
                    freeAddr = reinterpret_cast<void*>(start + regionSize / 2);
                    break;
                }
            }
        }
    }
    mapsFile.close();

    if (!freeAddr) {
        return Core::Result<void*>::Error("Could not find suitable memory region");
    }

    if (logger_) {
        logger_->Debug("Found memory at 0x" + 
                       std::to_string(reinterpret_cast<uintptr_t>(freeAddr)));
    }

    return Core::Result<void*>::Success(freeAddr);
}

// Step 9: Execute shellcode in target process
Core::Result<void> LinuxInjector::ExecuteShellcode(
    pid_t pid, void* shellcodeAddr, void* parameter) {
    
    if (logger_) {
        logger_->Debug("Executing shellcode at 0x" + 
                       std::to_string(reinterpret_cast<uintptr_t>(shellcodeAddr)));
    }

    // Get dlopen address for shellcode
    auto dlopenResult = FindDlopenAddress(pid);
    if (!dlopenResult) {
        return Core::Result<void>::Error(
            "Failed to find dlopen: " + dlopenResult.ErrorMessage());
    }
    void* dlopenAddr = dlopenResult.Value();

    // Build x86_64 shellcode to call dlopen(path, RTLD_NOW)
    std::vector<unsigned char> shellcode;
    
    // movabs rax, dlopen_address (10 bytes)
    shellcode.push_back(0x48);  // REX.W prefix
    shellcode.push_back(0xB8);  // movabs rax, imm64
    uint64_t dlopenAddrValue = reinterpret_cast<uint64_t>(dlopenAddr);
    for (int i = 0; i < 8; i++) {
        shellcode.push_back((dlopenAddrValue >> (i * 8)) & 0xFF);
    }

    // movabs rdi, path_address (10 bytes) - first parameter
    shellcode.push_back(0x48);  // REX.W prefix
    shellcode.push_back(0xBF);  // movabs rdi, imm64
    uint64_t pathAddr = reinterpret_cast<uint64_t>(parameter);
    for (int i = 0; i < 8; i++) {
        shellcode.push_back((pathAddr >> (i * 8)) & 0xFF);
    }

    // mov esi, 0x00000001 (5 bytes) - RTLD_NOW flag (second parameter)
    shellcode.push_back(0xBE);  // mov esi, imm32
    shellcode.push_back(0x01);  // RTLD_NOW = 1
    shellcode.push_back(0x00);
    shellcode.push_back(0x00);
    shellcode.push_back(0x00);

    // call rax (2 bytes)
    shellcode.push_back(0xFF);
    shellcode.push_back(0xD0);

    // int3 - breakpoint (1 byte)
    shellcode.push_back(0xCC);

    if (logger_) {
        logger_->Debug("Shellcode size: " + std::to_string(shellcode.size()) + " bytes");
    }

    // Save original registers
    struct user_regs_struct originalRegs;
    if (ptrace(PTRACE_GETREGS, pid, nullptr, &originalRegs) == -1) {
        return Core::Result<void>::Error(
            "Failed to get registers: " + GetErrorString(errno));
    }

    // Write shellcode to target
    auto writeResult = WriteMemory(pid, shellcodeAddr, shellcode.data(), shellcode.size());
    if (!writeResult) {
        return Core::Result<void>::Error(
            "Failed to write shellcode: " + writeResult.ErrorMessage());
    }

    // Set RIP to shellcode
    auto setRipResult = SetInstructionPointer(pid, shellcodeAddr);
    if (!setRipResult) {
        return Core::Result<void>::Error(
            "Failed to set RIP: " + setRipResult.ErrorMessage());
    }

    // Execute (continue until breakpoint)
    if (ptrace(PTRACE_CONT, pid, nullptr, nullptr) == -1) {
        return Core::Result<void>::Error(
            "ptrace(PTRACE_CONT) failed: " + GetErrorString(errno));
    }

    // Wait for breakpoint (int3)
    int status;
    if (waitpid(pid, &status, 0) == -1) {
        return Core::Result<void>::Error(
            "waitpid failed: " + GetErrorString(errno));
    }

    // Check if stopped by signal (should be SIGTRAP from int3)
    if (!WIFSTOPPED(status) || WSTOPSIG(status) != SIGTRAP) {
        return Core::Result<void>::Error(
            "Unexpected stop status: " + std::to_string(status));
    }

    // Get return value (RAX contains dlopen result)
    struct user_regs_struct newRegs;
    if (ptrace(PTRACE_GETREGS, pid, nullptr, &newRegs) == -1) {
        return Core::Result<void>::Error(
            "Failed to get result registers: " + GetErrorString(errno));
    }

    if (newRegs.rax == 0) {
        // dlopen returned NULL - failure
        return Core::Result<void>::Error("dlopen returned NULL in target process");
    }

    if (logger_) {
        logger_->Info("dlopen succeeded, handle: 0x" + std::to_string(newRegs.rax));
    }

    // Restore original registers
    if (ptrace(PTRACE_SETREGS, pid, nullptr, &originalRegs) == -1) {
        return Core::Result<void>::Error(
            "Failed to restore registers: " + GetErrorString(errno));
    }

    return Core::Result<void>::Success();
}

} // namespace Linux
} // namespace PrintCapture