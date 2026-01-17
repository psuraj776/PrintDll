add_library(PrintCaptureLinux STATIC
    src/platform/LinuxPlatformAdapter.cpp
)

target_include_directories(PrintCaptureLinux PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(PrintCaptureLinux PUBLIC
    PrintCaptureCore
)
