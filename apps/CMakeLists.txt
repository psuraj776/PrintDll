# Applications

# Windows-only tools
if(WIN32)
    # Temporary test DLL (for learning/testing injection)
    add_subdirectory(test_dll)
    
    # Production injector tool
    add_subdirectory(injector)
    
    # TODO: Add monitor app later
    # TODO: Add test_printer app later
endif()

message(STATUS "Injector tool configured")