#
#  Client App
#

set(SOURCES
        ${CMAKE_SOURCE_DIR}/vendor/magic_enum.h
        ${CMAKE_SOURCE_DIR}/vendor/raudio/raudio.h

        ${CMAKE_SOURCE_DIR}/vendor/raudio/raudio.c
        ${CMAKE_SOURCE_DIR}/vendor/SimplexNoise/SimplexNoise.cpp
        ${CMAKE_SOURCE_DIR}/vendor/SimplexNoise/SimplexNoise.h
        Source/Main.cpp
        Source/HudLayer.cpp
        Source/HudLayer.h
        Source/GameDefines.h
        Source/GameLayer.cpp
        Source/GameLayer.h
        Source/World.h
        Source/World.cpp
        Source/Type.h
        Source/SoundManager.cpp
        Source/SoundManager.h
        Source/Utils/directionVector.h
        Source/Utils/PositionTo.h
        Source/GameLayer.cpp
        Source/GameLayer.h
        Source/Player.cpp
        Source/Player.h
        Source/Player.h
        Source/Physics/Physics.cpp
        Source/Physics/Physics.h
        Source/TerrainGenerator.cpp
        Source/TerrainGenerator.h
        Source/ViewFrustum.h
        Source/ChunkOffsetIt.h
        Source/ChunkOffsetIt.cpp
        Source/SetChunkMesh.h
)

add_executable(App)

target_sources(App PRIVATE ${SOURCES})

add_compile_definitions(GLFW_INCLUDE_NONE)

target_link_libraries(App PRIVATE Core)
target_link_libraries(App PRIVATE Common)
target_link_libraries(App PRIVATE Server)

target_include_directories(App PRIVATE "../../vendor")
target_include_directories(App PRIVATE "../../vendor/raudio")
target_include_directories(App PRIVATE "../../vendor/SimplexNoise")

target_include_directories(App PRIVATE Source)

target_compile_definitions(App PUBLIC RESOURCES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/resources/")
target_compile_definitions(App PUBLIC SHADERS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Shaders/")
# Set working directory for VS debugger
set_target_properties(App PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")