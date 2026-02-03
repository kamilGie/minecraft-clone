#
# Server Core
#

set(SOURCES
        Include/GameServer.h
        Source/GameServer.cpp
)

add_library(Server STATIC ${SOURCES})

target_include_directories(Server PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Include")
target_include_directories(Server PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

target_link_libraries(Server PRIVATE Common)