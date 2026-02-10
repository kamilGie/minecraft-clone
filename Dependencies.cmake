#
# Dependencies
#

include(FetchContent)

# GLFW
find_package(glfw3 3.4 QUIET)
if (NOT glfw3_FOUND)
    FetchContent_Declare(
            glfw3
            DOWNLOAD_EXTRACT_TIMESTAMP OFF
            URL https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip
    )
    FetchContent_GetProperties(glfw3)
    if (NOT glfw3_POPULATED)
        set(FETCHCONTENT_QUIET NO)
        FetchContent_MakeAvailable(glfw3)
    endif ()
endif ()

# OpenGL
find_package(OpenGL REQUIRED)

# GLAD
FetchContent_Declare(
        glad
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
        URL https://github.com/Dav1dde/glad/archive/refs/tags/v2.0.8.zip
)

FetchContent_GetProperties(glad)
if (NOT glad_POPULATED)
    set(FETCHCONTENT_QUIET NO)
    FetchContent_MakeAvailable(glad)

    add_subdirectory("${glad_SOURCE_DIR}/cmake" glad_cmake)
    glad_add_library(glad REPRODUCIBLE EXCLUDE_FROM_ALL LOADER API gl:core=4.6)
    set_target_properties(glad PROPERTIES FOLDER "Dependencies")
endif ()

# GLM
find_package(glm 1.0.1 QUIET)
if (NOT glm_FOUND)
    FetchContent_Declare(
            glm
            DOWNLOAD_EXTRACT_TIMESTAMP OFF
            URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip
    )
    FetchContent_GetProperties(glm)
    if (NOT glm_POPULATED)
        set(FETCHCONTENT_QUIET NO)
        FetchContent_MakeAvailable(glm)
    endif ()
    set_target_properties(glm PROPERTIES FOLDER "Dependencies")
endif ()


# ImGui
find_package(imgui 1.92.5 QUIET)
if (NOT imgui_FOUND)
    FetchContent_Declare(
            imgui
            GIT_REPOSITORY https://github.com/ocornut/imgui
            GIT_TAG docking
    )
    FetchContent_MakeAvailable(imgui)
    FetchContent_GetProperties(imgui SOURCE_DIR IMGUI_SOURCE_DIR)

    add_library(imgui STATIC
            ${IMGUI_SOURCE_DIR}/imgui.cpp
            ${IMGUI_SOURCE_DIR}/imgui_draw.cpp
            ${IMGUI_SOURCE_DIR}/imgui_widgets.cpp
            ${IMGUI_SOURCE_DIR}/imgui_tables.cpp
            ${IMGUI_SOURCE_DIR}/imgui_demo.cpp
            ${IMGUI_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
            ${IMGUI_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    )

    target_include_directories(imgui PUBLIC
            ${IMGUI_SOURCE_DIR}
            ${IMGUI_SOURCE_DIR}/backends
    )

    target_link_libraries(imgui PUBLIC glfw glad)
    target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_LOADER_GLAD)
    set_target_properties(imgui PROPERTIES FOLDER "Dependencies")
endif ()


# spdlog
find_package(spdlog 1.14.1 QUIET)
if (NOT spdlog_FOUND)
    FetchContent_Declare(
            spdlog
            DOWNLOAD_EXTRACT_TIMESTAMP OFF
            URL https://github.com/gabime/spdlog/archive/refs/tags/v1.14.1.zip
    )
    FetchContent_GetProperties(spdlog)
    if (NOT spdlog_POPULATED)
        set(FETCHCONTENT_QUIET NO)
        FetchContent_MakeAvailable(spdlog)
    endif ()
    set_target_properties(spdlog PROPERTIES FOLDER "Dependencies")
endif ()

# boost
find_package(Boost 1.84.0 QUIET CONFIG)
if (NOT Boost_FOUND)
    set(BOOST_INCLUDE_LIBRARIES asio heap)
    set(BOOST_ENABLE_CMAKE ON)
    FetchContent_Declare(
            Boost
            DOWNLOAD_EXTRACT_TIMESTAMP OFF
            URL https://github.com/boostorg/boost/releases/download/boost-1.84.0/boost-1.84.0.tar.xz
    )
    FetchContent_GetProperties(Boost)
    if (NOT Boost_POPULATED)
        set(FETCHCONTENT_QUIET NO)
        FetchContent_MakeAvailable(Boost)
    endif ()
endif ()

# spdlog
find_package(enet 2.6.5 QUIET)
if (NOT enet_FOUND)
    FetchContent_Declare(
            enet
            DOWNLOAD_EXTRACT_TIMESTAMP OFF
            URL https://github.com/zpl-c/enet/archive/refs/tags/v2.6.5.zip
    )
    FetchContent_GetProperties(enet)
    if (NOT enet_POPULATED)
        set(FETCHCONTENT_QUIET NO)
        FetchContent_MakeAvailable(enet)
    endif ()
endif ()

