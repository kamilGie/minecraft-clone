cmake_minimum_required(VERSION 3.10)

project(Minecraft)

set(CMAKE_CXX_STANDARD 23)

if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/Zc:preprocessor>)
endif()

# for vim
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Dependencies
include(Dependencies.cmake)

# Projects
add_subdirectory(Core)
add_subdirectory(App)