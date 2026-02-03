#
#  Server
#

add_subdirectory(ServerCore)

add_executable(ServerApp Main.cpp)

target_link_libraries(ServerApp PRIVATE Common)
target_link_libraries(ServerApp PRIVATE Server)
