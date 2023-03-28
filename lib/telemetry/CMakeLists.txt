add_subdirectory(core)

if(USE_OPENTELEMETRY)
    add_subdirectory(opentelemetry)
else()
    add_subdirectory(stub)
endif()
