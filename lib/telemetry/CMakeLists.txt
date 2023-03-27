add_subdirectory(core)
add_subdirectory(stub)

if(USE_OPENTELEMETRY)
    add_subdirectory(opentelemetry)
endif()
