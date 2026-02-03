#
# Client Core
#

set(SOURCES
       ${CMAKE_SOURCE_DIR}/vendor/magic_enum.h
       ${CMAKE_SOURCE_DIR}/vendor/stb/stb_image.h
       ${CMAKE_SOURCE_DIR}/vendor/stb/stb_image.cpp
       ${CMAKE_SOURCE_DIR}/vendor/stb/stb_truetype.h
       ${CMAKE_SOURCE_DIR}/vendor/stb/stb_truetype.cpp
       ${CMAKE_SOURCE_DIR}/vendor/raudio/raudio.h
       ${CMAKE_SOURCE_DIR}/vendor/raudio/raudio.c
       ${CMAKE_SOURCE_DIR}/vendor/SimplexNoise/SimplexNoise.cpp
       ${CMAKE_SOURCE_DIR}/vendor/SimplexNoise/SimplexNoise.h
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
        Source/Core/Renderer/Shader.h
        Source/Core/Renderer/Shader.cpp
        Source/Core/Renderer/GLUtils.h
        Source/Core/Renderer/GLUtils.cpp
        Source/Core/LayerStack.cpp
        Source/Core/LayerStack.h
        Source/Core/ImGui/ImguiLayer.cpp
        Source/Core/ImGui/ImguiLayer.h
        Source/Core/Utils/arrayGet.h
        Source/Core/Renderer/IndexBuffer.cpp
        Source/Core/Renderer/VertexBufferLayout.h
        Source/Core/Renderer/VertexBufferLayout.cpp
        Source/Core/Renderer/vertexBuffer.h
        Source/Core/Renderer/VertexBuffer.cpp
        Source/Core/Renderer/VertexArray.h
        Source/Core/Renderer/VertexArray.cpp
        Source/Core/Renderer/Texture.h
        Source/Core/Renderer/Texture.cpp
        Source/Core/Renderer/Primitives/SelectionBoxMesh.h
        Source/Core/ImGui/ImGuiConsole.h
        Source/Core/ImGui/ImGuiUtils.h
        Source/Core/Renderer/ChunkVertexArray.h
        Source/Core/Utils/AsyncQueue.h
)

add_library(Core STATIC)

target_sources(Core PRIVATE ${SOURCES})

# Match VS filters to directory structure on disk
source_group(TREE "${CMAKE_SOURCE_DIR}" FILES ${SOURCES})

add_compile_definitions(
        GLFW_INCLUDE_NONE
)

target_link_libraries(Core PRIVATE Common)

target_link_libraries(Core PUBLIC glfw)
target_link_libraries(Core PUBLIC  glad)
target_link_libraries(Core PUBLIC glm)
target_link_libraries(Core PUBLIC imgui)
target_link_libraries(Core PUBLIC Boost::asio)
target_link_libraries(Core PUBLIC Boost::heap)

target_include_directories(Core PUBLIC "Source" "../../vendor")
target_include_directories(Core PUBLIC "Source" "../../vendor/stb")
target_include_directories(Core PUBLIC "Source" "../../vendor/raudio")
target_include_directories(Core PUBLIC "Source" "../../vendor/SimplexNoise")

target_compile_definitions(Core PUBLIC
        $<$<BOOL:${ENABLE_IMGUI}>:ENABLE_IMGUI>
)