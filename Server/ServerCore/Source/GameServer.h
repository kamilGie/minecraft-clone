#pragma once
#include <boost/asio/thread_pool.hpp>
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
        UniquePriorityQueue m_updateQueue;
        ChunkSet m_dirtyChunks;

        void propagadeLight(ChunkPos chunkPos);

        boost::asio::thread_pool m_backgroundPool{4};
        std::atomic<int> m_activeThreadsCount{0};
        const int MAX_WORKER_THREADS = 4;
        AsyncQueue<std::shared_ptr<ChunkData> > m_generatedChunks{};

        using ChunkMap = boost::unordered_flat_map<ChunkPos, std::shared_ptr<ChunkData> >;
        ChunkMap m_chunkData;
    };
}
