# Production injector tool
if(NOT WIN32)
    message(WARNING "Injector tool skipped (Windows only)")
    return()
endif()

# Create the injector executable
add_executable(injector
    src/main.cpp
)

# Link against Windows platform library
target_link_libraries(injector
    PRIVATE
        PrintCaptureWindows
        PrintCaptureCore
)

# Include paths
target_include_directories(injector
    PRIVATE
        ${CMAKE_SOURCE_DIR}/core/include
        ${CMAKE_SOURCE_DIR}/platform/windows/include
)

# C++17
target_compile_features(injector PRIVATE cxx_std_17)

# Output to bin directory
set_target_properties(injector PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

message(STATUS "Injector tool configured")
