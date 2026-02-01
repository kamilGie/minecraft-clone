#
# Core
#

set(SOURCES
        vendor/magic_enum.h
        vendor/stb/stb_image.h
        vendor/stb/stb_image.cpp
        vendor/stb/stb_truetype.h
        vendor/stb/stb_truetype.cpp
        vendor/raudio/raudio.h
        vendor/raudio/raudio.c
        vendor/SimplexNoise/SimplexNoise.cpp
        vendor/SimplexNoise/SimplexNoise.h
        Source/Core/Application.h
        Source/Core/Application.cpp
        Source/Core/Window.h
        Source/Core/Window.cpp
        Source/Core/Layer.h
        Source/Core/Layer.cpp
        Source/Core/Event.h
        Source/Core/WindowEvents.h
        Source/Core/InputEvents.h
        Source/Core/Renderer/Renderer.h
        Source/Core/Renderer/Renderer.cpp
        Source/Core/Renderer/shader.h
        Source/Core/Renderer/Shader.cpp
        Source/Core/Renderer/GLUtils.h
        Source/Core/Renderer/GLUtils.cpp
        Source/Core/LayerStack.cpp
        Source/Core/LayerStack.h
        Source/Core/ImGui/ImguiLayer.cpp
        Source/Core/ImGui/ImguiLayer.h
        Source/Core/Utils/arrayGet.h
        Source/Core/Renderer/indexBuffer.cpp
        Source/Core/Renderer/VertexBufferLayout.h
        Source/Core/Renderer/VertexBufferLayout.cpp
        Source/Core/Renderer/vertexBuffer.h
        Source/Core/Renderer/VertexBuffer.cpp
        Source/Core/Renderer/VertexArray.h
        Source/Core/Renderer/VertexArray.cpp
        Source/Core/Renderer/Texture.h
        Source/Core/Renderer/Texture.cpp
        Source/Core/Renderer/Primitives/SelectionBoxMesh.h
        Source/Core/Log/Log.cpp
        Source/Core/Log/Log.h
        Source/Core/Log/LogFormatters.h
        Source/Core/ImGui/ImGuiConsole.h
        Source/Core/ImGui/ImGuiUtils.h
)

add_library(Core STATIC
        Source/Core/Renderer/ChunkVertexArray.h
        Source/Core/Utils/AsyncQueue.h)

target_sources(Core PRIVATE ${SOURCES})

# Match VS filters to directory structure on disk
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${SOURCES})

add_compile_definitions(
        GLFW_INCLUDE_NONE
)

target_link_libraries(Core glfw)
target_link_libraries(Core glad)
target_link_libraries(Core glm)
target_link_libraries(Core imgui)
target_link_libraries(Core spdlog::spdlog)
target_link_libraries(Core Boost::asio)
target_link_libraries(Core Boost::heap)

target_include_directories(Core PUBLIC "Source" "vendor")
target_include_directories(Core PUBLIC "Source" "vendor/stb")
target_include_directories(Core PUBLIC "Source" "vendor/raudio")
target_include_directories(Core PUBLIC "Source" "vendor/SimplexNoise")

target_compile_definitions(Core PUBLIC
        $<$<BOOL:${ENABLE_IMGUI}>:ENABLE_IMGUI>
        $<$<BOOL:${ENABLE_LOGGING}>:ENABLE_LOGGING>
)