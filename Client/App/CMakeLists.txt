#
#  Client App
#

set(SOURCES
        ${VENDOR_DIR}/magic_enum/magic_enum.h
        ${VENDOR_DIR}/raudio/raudio.h
        ${VENDOR_DIR}/raudio/raudio.c
        ${VENDOR_DIR}/SimplexNoise/SimplexNoise.cpp
        ${VENDOR_DIR}/SimplexNoise/SimplexNoise.h
        resources/minecraft/minecraft_logo.rc
        Source/Main.cpp
        Source/HudLayer.cpp
        Source/HudLayer.h
        Source/GameDefines.h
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
        Source/Physics/Physics.cpp
        Source/Physics/Physics.h
        Source/TerrainGenerator.cpp
        Source/TerrainGenerator.h
        Source/ViewFrustum.h
        Source/ChunkOffsetIt.h
        Source/ChunkOffsetIt.cpp
        Source/SetChunkMesh.h
)

add_executable(Minecraft)

target_sources(Minecraft PRIVATE ${SOURCES})

add_compile_definitions(GLFW_INCLUDE_NONE)

target_link_libraries(Minecraft PRIVATE Core)
target_link_libraries(Minecraft PRIVATE Common)
target_link_libraries(Minecraft PRIVATE Server)

target_include_directories(Minecraft PRIVATE "${VENDOR_DIR}/raudio")
target_include_directories(Minecraft PRIVATE "${VENDOR_DIR}/SimplexNoise")
target_include_directories(Minecraft PUBLIC "Source")

target_compile_definitions(Minecraft PUBLIC RESOURCES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/resources/")
target_compile_definitions(Minecraft PUBLIC SHADERS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Shaders/")