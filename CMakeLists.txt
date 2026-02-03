cmake_minimum_required(VERSION 3.10)
project(Minecraft)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(${CMAKE_SOURCE_DIR})
include_directories(${CMAKE_SOURCE_DIR}/vendor)
include(Dependencies.cmake)

add_subdirectory(Common)
add_subdirectory(Client)
add_subdirectory(server)