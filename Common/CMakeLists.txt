#
# Common
#

set(SOURCES
        Log/Log.cpp
        Log/Log.h
        Log/LogFormatters.h
)

add_library(Common STATIC)

target_sources(Common PRIVATE ${SOURCES})

target_link_libraries(Common glm)
target_link_libraries(Common spdlog::spdlog)

if(MSVC)
    target_compile_options(Common PUBLIC $<$<COMPILE_LANGUAGE:CXX>:/Zc:preprocessor>)
endif()
target_compile_definitions(Common PUBLIC $<$<BOOL:${ENABLE_LOGGING}>:ENABLE_LOGGING>)