#pragma once
#include <boost/asio/thread_pool.hpp>
#include <boost/unordered/unordered_flat_set.hpp>
#include <stop_token>

#include "enet.h"
#include "Common/Network/NetworkChannel.h"
#include "ServerSpecification.h"
#include "Common/World/World.h"
#include "World/ServerWorld.h"

namespace Mc::Server {
    struct RemotePlayer {
        glm::vec3 position{-9999};
        ChunkSet chunksLoaded{};
        uint32_t playerId=0;
    };

    class GameServer {
    public:
        explicit GameServer(std::unique_ptr<ServerSpecification> spec,std::stop_token st);
        void Start();

        std::array<std::shared_ptr<RemotePlayer>,32> m_remotePlayers{};

    private:

        std::unique_ptr<Network::ServerNetworkChannel> m_networkChannel;
        std::unique_ptr<ServerSpecification> m_spec;
        std::stop_token m_st;
        ServerWorld m_world;
    };
}
