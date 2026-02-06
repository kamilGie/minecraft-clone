#pragma once
#include "Common/Network/NetworkChannel.h"
#include "Common/Utils/AsyncQueue.h"
#include "../Include/ServerSpecification.h"
#include "Common/TerrainGenerator.h"

namespace Mc::Server {
    struct RemotePlayer {
        glm::vec3 position{-9999};
    };

    class GameServer {
    public:
        explicit GameServer(std::unique_ptr<ServerSpecification> spec,std::stop_token st);
        void Start();

        RemotePlayer m_remotePlayers;

    private:
        std::unique_ptr<Network::NetworkChannel> m_networkChannel;
        std::unique_ptr<ServerSpecification> m_spec;
        std::stop_token m_st;
        TerrainGenerator m_terrainGenerator;
    };
}
