# PrintCapture - System Architecture

## Overview

PrintCapture is a cross-platform print interception system designed to capture and analyze print jobs across Windows and Linux.

**Core Philosophy:**
- Platform-agnostic core
- Clean separation between interfaces and implementations
- Modern C++17 with RAII and smart pointers
- No exceptions (Result<T> for error handling)

---

## Architecture Layers

```
┌─────────────────────────────────────────────────────────┐
│                  Applications                           │
│  (injector, monitor, test_printer)                      │
└────────────────┬────────────────────────────────────────┘
                 │
                 ↓ uses
┌─────────────────────────────────────────────────────────┐
│              Core (Platform-Agnostic)                    │
│  ┌─────────────────────────────────────────────────┐   │
│  │ Interfaces:                                      │   │
│  │  - IPrintInterceptor                             │   │
│  │  - IPrintJobObserver                             │   │
│  │  - IPlatformAdapter                              │   │
│  │  - ILogger                                       │   │
│  └─────────────────────────────────────────────────┘   │
│  ┌─────────────────────────────────────────────────┐   │
│  │ Models:                                          │   │
│  │  - PrintJob                                      │   │
│  │  - Document                                      │   │
│  └─────────────────────────────────────────────────┘   │
│  ┌─────────────────────────────────────────────────┐   │
│  │ Common:                                          │   │
│  │  - Result<T> (error handling)                    │   │
│  │  - Types (ProcessId, Handle, enums)             │   │
│  └─────────────────────────────────────────────────┘   │
└────────────────┬────────────────────────────────────────┘
                 │
                 ↓ implements
        ┌────────┴────────┐
        ↓                 ↓
┌───────────────┐  ┌──────────────┐
│   Windows     │  │    Linux     │
│ Platform Code │  │ Platform Code│
└───────────────┘  └──────────────┘
```

---

## Core Components

### 1. **Interfaces** (`core/include/interfaces/`)

#### **IPrintInterceptor**
Abstract interface for all print interception techniques.

```cpp
class IPrintInterceptor {
    virtual Result<void> Start() = 0;
    virtual Result<void> Stop() = 0;
    virtual bool IsActive() const = 0;
    virtual std::string GetName() const = 0;
    virtual std::string GetDescription() const = 0;
};
```

**Implementations:**
- Windows: `GdiInterceptor`, `WinspoolInterceptor`, `SpoolMonitorInterceptor`
- Linux: `CupsInterceptor`

**Pattern:** Strategy Pattern (different algorithms for same task)

---

#### **IPrintJobObserver**
Observer pattern for receiving print job notifications.

```cpp
class IPrintJobObserver {
    virtual void OnPrintJobStarted(std::shared_ptr<PrintJob> job) = 0;
    virtual void OnPrintJobData(std::shared_ptr<PrintJob> job, size_t bytes) = 0;
    virtual void OnPrintJobCompleted(std::shared_ptr<PrintJob> job) = 0;
    virtual void OnPrintJobFailed(std::shared_ptr<PrintJob> job, const std::string& error) = 0;
};
```

**Pattern:** Observer Pattern (1-to-many notification)

**Thread Safety:** Callbacks may occur on background threads - implementations must be thread-safe.

---

#### **IPlatformAdapter**
Factory for creating platform-specific interceptors.

```cpp
class IPlatformAdapter {
    virtual std::vector<std::shared_ptr<IPrintInterceptor>> GetAvailableInterceptors() = 0;
    virtual std::string GetPlatformName() const = 0;
    virtual bool SupportsInterceptionType(const std::string& type) const = 0;
};

class PlatformAdapterFactory {
    static std::unique_ptr<IPlatformAdapter> Create();  // Links at build time
};
```

**Pattern:** Abstract Factory (creates families of related objects)

**Usage:**
```cpp
auto adapter = PlatformAdapterFactory::Create();  // Auto-detects platform
auto interceptors = adapter->GetAvailableInterceptors();
```

---

#### **ILogger**
Logging abstraction with pluggable backends.

```cpp
class ILogger {
    virtual void Log(LogLevel level, const std::string& message) = 0;
    
    // Convenience methods (have default implementations)
    virtual void Debug(const std::string& message);
    virtual void Info(const std::string& message);
    virtual void Warning(const std::string& message);
    virtual void Error(const std::string& message);
    virtual void Critical(const std::string& message);
};
```

**Implementations:** User-provided (ConsoleLogger, FileLogger, etc.)

---

### 2. **Models** (`core/include/models/`)

#### **PrintJob**
Represents a captured print job with all metadata.

```cpp
class PrintJob {
    std::string jobId;
    PrintJobStatus status;
    InterceptionPoint interceptionPoint;
    PrintDataFormat dataFormat;
    
    std::string applicationName;
    ProcessId sourceProcessId;
    std::string documentName;
    std::string printerName;
    
    std::vector<uint8_t> rawData;
    size_t dataSizeBytes;
    
    std::chrono::system_clock::time_point startTime;
    std::chrono::system_clock::time_point endTime;
};
```

**Design:** Not all fields are required - depends on interception point.

---

### 3. **Common Types** (`core/include/common/`)

#### **Result<T>**
Type-safe error handling without exceptions.

```cpp
template <typename T>
class Result {
    static Result Success(T value);
    static Result Error(std::string message);
    
    bool IsSuccess() const;
    bool IsError() const;
    const T& Value() const;
    const std::string& ErrorMessage() const;
};
```

**Why:** Safe across DLL boundaries, explicit error handling, no exception overhead.

---

#### **Types.hpp**
Platform-agnostic type definitions.

```cpp
using ProcessId = uint32_t;
using ThreadId = uint32_t;
using Handle = void*;

enum class PrintJobStatus { Unknown, Queued, Printing, Completed, Failed, Cancelled };
enum class InterceptionPoint { GdiApi, WinspoolApi, SpoolerFile, ... };
enum class PrintDataFormat { Raw, Emf, Xps, Pdf, ... };
```

**Why:** Abstracts platform-specific types (DWORD, pid_t, etc.)

---

## Platform Implementations

### **Windows** (`platform/windows/`)

#### **Interception Techniques:**

1. **GDI Hooking** (`GdiInterceptor`)
   - Hooks: `StartDocW`, `StartPage`, `EndPage`, `EndDoc`, etc.
   - Captures: High-level drawing commands
   - Coverage: Most desktop applications

2. **Winspool Hooking** (`WinspoolInterceptor`)
   - Hooks: `StartDocPrinter`, `WritePrinter`, `EndDocPrinter`
   - Captures: Print spooler API calls
   - Coverage: Both GDI and XPS paths

3. **Spooler Monitoring** (`SpoolMonitorInterceptor`)
   - Watches: `C:\Windows\System32\spool\PRINTERS\`
   - Captures: Spool files (EMF, XPS, RAW)
   - Coverage: All jobs that go through spooler

#### **Components:**
- **Injection** (`injection/`): DLL injection into target processes
- **Hooks** (`hooks/`): API hooking engine (MinHook/Detours wrapper)
- **Interceptors** (`interceptors/`): Concrete interceptor implementations

---

### **Linux** (`platform/linux/`)

#### **Interception Techniques:**

1. **CUPS Integration** (`CupsInterceptor`)
   - Backend/Filter plugin for CUPS
   - Intercepts jobs before rendering
   - Coverage: All CUPS print jobs

---

## Data Flow

### **Typical Print Job Lifecycle:**

```
User clicks "Print"
    ↓
Application calls GDI/Winspool/CUPS
    ↓
Interceptor hooks detect the call
    ↓
Create PrintJob object
    ↓
Populate with metadata (app name, document, etc.)
    ↓
Notify all registered observers
    ↓
    ├─ Observer 1: Log to file
    ├─ Observer 2: Update UI
    └─ Observer 3: Upload to server
    ↓
Capture print data as it's generated
    ↓
OnPrintJobData() called (may be multiple times)
    ↓
Job completes or fails
    ↓
OnPrintJobCompleted() or OnPrintJobFailed() called
```

---

## Design Patterns Used

| Pattern | Where Used | Purpose |
|---------|-----------|---------|
| **Strategy** | IPrintInterceptor | Different interception algorithms |
| **Observer** | IPrintJobObserver | Notification of print events |
| **Abstract Factory** | IPlatformAdapter | Create platform-specific objects |
| **Factory Method** | PlatformAdapterFactory::Create() | Platform detection |
| **RAII** | Everywhere (smart pointers) | Automatic resource management |

---

## Error Handling Strategy

**No Exceptions!**

All operations return `Result<T>`:

```cpp
Result<void> DoSomething() {
    if (failed) {
        return Result<void>::Error("Reason for failure");
    }
    return Result<void>::Success();
}

// Usage:
auto result = DoSomething();
if (result.IsError()) {
    logger.Error(result.ErrorMessage());
}
```

**Reasons:**
- Safe across DLL boundaries
- No exception overhead
- Explicit error handling (can't be ignored)
- Works in kernel mode (if we extend there)

---

## Thread Safety

**Observers must be thread-safe!**

Callbacks occur on background threads:
- File watchers run on worker threads
- Hook callbacks run on hooked thread context

**Use mutexes to protect shared data:**

```cpp
class MyObserver : public IPrintJobObserver {
    void OnPrintJobStarted(std::shared_ptr<PrintJob> job) override {
        std::lock_guard<std::mutex> lock(mutex_);
        jobs_.push_back(job);  // Protected
    }
private:
    std::mutex mutex_;
    std::vector<PrintJob> jobs_;
};
```

---

## Memory Management

**Modern C++ - No raw pointers!**

- **Ownership:** `std::unique_ptr<T>`
- **Shared ownership:** `std::shared_ptr<T>`
- **No ownership:** Raw pointer `T*` or reference `T&`

**Example:**
```cpp
// Unique ownership
auto interceptor = std::make_unique<GdiInterceptor>();

// Shared ownership (PrintJob shared among observers)
auto job = std::make_shared<PrintJob>();
observer1->OnPrintJobStarted(job);
observer2->OnPrintJobStarted(job);  // Both share ownership

// No ownership (just using, not owning)
void ProcessJob(const PrintJob& job) {
    // Just reading job, not managing lifetime
}
```

---

## Build System

**CMake** with platform-specific compilation:

```cmake
if(WIN32)
    add_subdirectory(platform/windows)
elseif(UNIX)
    add_subdirectory(platform/linux)
endif()
```

Only the relevant platform code is compiled and linked.

---

## Future Extensions

### **Planned:**
1. macOS support (CUPS-based, similar to Linux)
2. Advanced filtering (block/modify jobs)
3. OCR integration (extract text from images)
4. Network printer support
5. Kernel-mode driver (for deeper interception)

### **Extensibility Points:**
- New interceptors: Implement `IPrintInterceptor`
- New platforms: Implement `IPlatformAdapter`
- New observers: Implement `IPrintJobObserver`
- New logging: Implement `ILogger`

---

## Learning Resources

See `docs/` folder for:
- `windows_printing.md` - Windows print architecture deep dive
- `linux_cups.md` - CUPS architecture overview
- `dll_injection.md` - DLL injection techniques explained
- `hooking_theory.md` - API hooking fundamentals

---

## Key Takeaways

✅ **Platform-agnostic core** - Same interfaces work everywhere  
✅ **Multiple interception strategies** - Choose what works best  
✅ **Observer pattern** - Flexible job processing  
✅ **RAII & smart pointers** - No memory leaks  
✅ **Result<T>** - Safe error handling  
✅ **Thread-safe design** - Background processing ready  

---

**This is a learning project AND production-quality architecture.**
