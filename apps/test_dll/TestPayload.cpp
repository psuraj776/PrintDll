#include <windows.h>
#include <string>

// DllMain is called when the DLL is loaded/unloaded
BOOL APIENTRY DllMain(
    HMODULE hModule,           // Handle to this DLL
    DWORD ul_reason_for_call,  // Why we're being called
    LPVOID lpReserved          // Reserved
) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        // DLL just got loaded into a process
        {
            // Get the process ID we're running in
            DWORD pid = ::GetCurrentProcessId();
            
            // Show a message box to prove we're injected
            std::wstring message = L"TestPayload.dll successfully injected!\n\n";
            message += L"Running in Process ID: " + std::to_wstring(pid);
            
            ::MessageBoxW(
                nullptr,                    // No parent window
                message.c_str(),            // Message text
                L"DLL Injection Success",   // Title
                MB_OK | MB_ICONINFORMATION  // Style: OK button, info icon
            );
            
            // Log to debugger (visible in DebugView or Visual Studio output)
            ::OutputDebugStringW((L"[TestPayload] Loaded into PID " + std::to_wstring(pid) + L"\n").c_str());
        }
        break;

    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
        break;

    case DLL_PROCESS_DETACH:
        // DLL is being unloaded
        ::OutputDebugStringW(L"[TestPayload] Unloading\n");
        break;
    }
    return TRUE;  // Success
}
