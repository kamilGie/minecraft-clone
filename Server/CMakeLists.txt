#
#  Server
#

add_subdirectory(ServerCore)

add_executable(MinecraftServer Main.cpp)

target_link_libraries(MinecraftServer PRIVATE Common)
target_link_libraries(MinecraftServer PRIVATE Server)
