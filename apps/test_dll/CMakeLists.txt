# Test DLL for injection testing (temporary - for learning only)
if(NOT WIN32)
    message(WARNING "Test DLL skipped (Windows only)")
    return()
endif()

# Create the test DLL
add_library(TestPayload SHARED
    TestPayload.cpp
)

# This is a minimal DLL with no dependencies
set_target_properties(TestPayload PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

# C++17
target_compile_features(TestPayload PRIVATE cxx_std_17)

message(STATUS "Test DLL (TestPayload) configured - TEMPORARY for testing only")
