#
# Core
#

set(SOURCES
vendor/stb/stb_image.h
vendor/stb/stb_image.cpp
vendor/stb/stb_truetype.h
vendor/stb/stb_truetype.cpp
vendor/raudio/raudio.h
vendor/raudio/raudio.c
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
)

add_library(Core STATIC
        Source/Core/LayerStack.cpp
        Source/Core/LayerStack.h
        Source/Core/ImguiLayer.cpp
        Source/Core/ImguiLayer.h)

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

target_include_directories(Core PUBLIC "Source" "vendor/stb")
target_include_directories(Core PUBLIC "Source" "vendor/raudio")
