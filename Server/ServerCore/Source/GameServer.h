#pragma once
#include <boost/unordered/unordered_flat_set.hpp>

#include "Common/Network/NetworkChannel.h"
#include "ServerSpecification.h"
#include "Common/TerrainGenerator.h"
#include "Common/World.h"

namespace Mc::Server {
    struct RemotePlayer {
        glm::vec3 position{-9999};
        using ChunkSet = boost::unordered_flat_set<ChunkPos>;
        ChunkSet m_chunkGenerated;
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

        using ChunkMap = boost::unordered_flat_map<ChunkPos, std::shared_ptr<ChunkData> >;
        ChunkMap m_chunkData;
    };
}
