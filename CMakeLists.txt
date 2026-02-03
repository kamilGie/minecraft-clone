cmake_minimum_required(VERSION 3.10)
project(Minecraft)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(VENDOR_DIR "${CMAKE_SOURCE_DIR}/vendor")

include_directories(${CMAKE_SOURCE_DIR})
include(Dependencies.cmake)

add_subdirectory(Common)
add_subdirectory(Server)
add_subdirectory(Client)