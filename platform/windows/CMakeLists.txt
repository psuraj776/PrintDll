# Windows Platform Library
cmake_minimum_required(VERSION 3.15)

# Only build this on Windows
if(NOT WIN32)
    message(WARNING "Windows platform library skipped (not on Windows)")
    return()
endif()

# Collect all Windows source files
file(GLOB_RECURSE WINDOWS_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

# Collect all Windows headers
file(GLOB_RECURSE WINDOWS_HEADERS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
)

# Create the Windows platform static library
add_library(PrintCaptureWindows STATIC
    ${WINDOWS_SOURCES}
    ${WINDOWS_HEADERS}
)

# Include directories
target_include_directories(PrintCaptureWindows
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_SOURCE_DIR}/core/include
)

# Link against the core library
target_link_libraries(PrintCaptureWindows
    PUBLIC
        PrintCaptureCore
    PRIVATE
        kernel32    # For CreateRemoteThread, VirtualAllocEx, etc.
)

# Set C++17 standard
target_compile_features(PrintCaptureWindows PUBLIC cxx_std_17)

# Windows-specific compiler flags
if(MSVC)
    target_compile_options(PrintCaptureWindows PRIVATE
        /W4          # Warning level 4
        /WX          # Treat warnings as errors
        /permissive- # Strict standards conformance
    )
else()
    # MinGW or other Windows compilers
    target_compile_options(PrintCaptureWindows PRIVATE
        -Wall
        -Wextra
        -Werror
    )
endif()

# Output location
set_target_properties(PrintCaptureWindows PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

message(STATUS "Windows platform library configured")