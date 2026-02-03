#
# Server Core
#

set(SOURCES
        Include/GameServer.h
        Source/GameServer.cpp
)

add_library(Server STATIC ${SOURCES})

target_include_directories(Server PUBLIC "Include")
target_include_directories(Server PRIVATE "Source")

target_link_libraries(Server PRIVATE Common)