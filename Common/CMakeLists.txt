#
# Common
#

set(SOURCES
        ${VENDOR_DIR}/SimplexNoise/SimplexNoise.cpp
        ${VENDOR_DIR}/SimplexNoise/SimplexNoise.h
        Log/Log.cpp
        Log/Log.h
        Log/LogFormatters.h
        Utils/AsyncQueue.h
        Network/NetworkChannel.h
        Network/NetworkTypes.h
        World/World.h
        Type.h
        Utils/PositionTo.h
        Utils/ChunkNeighbours.h
        Ligth.h
        World/World.cpp
        World/WorldListener.h
        World/ChunkColumn.h
        Utils/Timer.h
        World/LocalChunkContext.h
)

add_library(Common STATIC
        World/ChunkColumn.cpp
        Network/RemoteNetworkChannel.h
        Network/RemoteNetworkChannel.cpp
        Network/LocalNetworkChannel.cpp
        Network/LocalNetworkChannel.h)

target_sources(Common PRIVATE ${SOURCES})

target_link_libraries(Common PUBLIC glm::glm)
target_link_libraries(Common PUBLIC spdlog::spdlog)
target_link_libraries(Common PUBLIC enet::enet_static)
if(WIN32)
    target_link_libraries(Common PUBLIC ws2_32 winmm)
endif()
target_link_libraries(Common PUBLIC Boost::asio)
target_link_libraries(Common PUBLIC Boost::heap)
target_include_directories(Common PUBLIC "${VENDOR_DIR}/magic_enum")
target_include_directories(Common PUBLIC "${VENDOR_DIR}/SimplexNoise")

if (MSVC)
    target_compile_options(Common PUBLIC $<$<COMPILE_LANGUAGE:CXX>:/Zc:preprocessor>)
endif ()
target_compile_definitions(Common PUBLIC $<$<BOOL:${ENABLE_LOGGING}>:ENABLE_LOGGING>)