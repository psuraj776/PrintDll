# Core library (platform-agnostic)
add_library(PrintCaptureCore STATIC
    # Source files
    src/models/PrintJob.cpp
    
    # Headers
    include/interfaces/IPrintInterceptor.hpp
    include/interfaces/IPrintJobObserver.hpp
    include/interfaces/IPlatformAdapter.hpp
    include/interfaces/ILogger.hpp
    include/models/PrintJob.hpp
    include/models/Document.hpp
    include/common/Result.hpp
    include/common/Types.hpp
)

target_include_directories(PrintCaptureCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
