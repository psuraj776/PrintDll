cmake_minimum_required(VERSION 3.15)
project(PrintCapture VERSION 1.0.0 LANGUAGES CXX)

# C++17 required
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4)  # High warning level
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Build type default
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Platform: ${CMAKE_SYSTEM_NAME}")

# Core library (platform-agnostic)
add_subdirectory(core)

# Platform-specific code
if(WIN32)
    message(STATUS "Building Windows platform support")
    add_subdirectory(platform/windows)
elseif(UNIX AND NOT APPLE)
    message(STATUS "Building Linux platform support")
    add_subdirectory(platform/linux)
elseif(APPLE)
    message(STATUS "macOS support not yet implemented")
endif()

# Applications (optional, can be disabled)
option(BUILD_APPS "Build application executables" ON)
if(BUILD_APPS)
    add_subdirectory(apps)
endif()
