#
#  Client App
#

set(SOURCES
        ${VENDOR_DIR}/magic_enum/magic_enum.h
        ${VENDOR_DIR}/raudio/raudio.h
        ${VENDOR_DIR}/raudio/raudio.c
        resources/minecraft/minecraft_logo.rc
        Source/Main.cpp
        Source/HudLayer.cpp
        Source/HudLayer.h
        Source/GameDefines.h
        Source/ClientWorld.h
        Source/ClientWorld.cpp
        Source/SoundManager.cpp
        Source/SoundManager.h
        Source/Utils/directionVector.h
        Source/GameLayer.cpp
        Source/GameLayer.h
        Source/Player.cpp
        Source/Player.h
        Source/Physics/Physics.cpp
        Source/Physics/Physics.h
        Source/ViewFrustum.h
        Source/ChunkOffsetIt.h
        Source/ChunkOffsetIt.cpp
        Source/SetChunkMesh.h
)

add_executable(Minecraft
        Source/NetworkClientWorldListener.h)

target_sources(Minecraft PRIVATE ${SOURCES})

add_compile_definitions(GLFW_INCLUDE_NONE)
add_compile_definitions(SUPPORT_FILEFORMAT_OGG)

target_link_libraries(Minecraft PRIVATE Core)
target_link_libraries(Minecraft PRIVATE Common)
target_link_libraries(Minecraft PRIVATE Server)

target_include_directories(Minecraft PRIVATE "${VENDOR_DIR}/raudio")
target_include_directories(Minecraft PUBLIC "Source")

target_compile_definitions(Minecraft PRIVATE RAUDIO_STANDALONE)
target_compile_definitions(Minecraft PUBLIC RESOURCES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/resources/")
target_compile_definitions(Minecraft PUBLIC SHADERS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Shaders/")