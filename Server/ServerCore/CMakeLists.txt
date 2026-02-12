#
# Server Core
#

set(SOURCES
        Include/ServerSpecification.h
        Include/StartServer.h

        Source/GameServer.h
        Source/GameServer.cpp
        Source/StartServer.cpp

        Source/World/TerrainGenerator.cpp
        Source/World/TerrainGenerator.h

        Source/World/ServerWorld.cpp
        Source/World/ServerWorld.h
        Source/World/NetworkServerWorldListener.h
)

add_library(Server STATIC ${SOURCES})

target_include_directories(Server PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Include")
target_include_directories(Server PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

target_link_libraries(Server PRIVATE Common)