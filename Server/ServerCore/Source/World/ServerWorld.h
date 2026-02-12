#pragma once
#include <boost/asio/thread_pool.hpp>
#include <__thread/jthread.h>

#include "TerrainGenerator.h"
#include "Common/Utils/AsyncQueue.h"
#include "Common/World/World.h"


namespace Mc::Network {
    class NetworkChannel;
}

namespace Mc::Server {
    struct RemotePlayer;

    class ServerWorld : public World {
        public:
        ServerWorld(int seed);

        void updateMap();

        void PlayerChunkStreaming(RemotePlayer &remotePlayer);

    private:
        void propagadeLight(ChunkPos chunkPos);
        TerrainGenerator m_terrainGenerator;
        AsyncQueue<std::shared_ptr<ChunkData> > m_generatedChunks{};
        UniquePriorityQueue m_updateQueue;
        ChunkSet m_DecoratedChunks;
        ChunkSet m_decorateQueue;
        ChunkSet m_propagateQueue;
        ChunkSet m_DoneQueue;
        ChunkSet m_completedChunks;
        ChunkSet m_pendingChunkData;
        boost::unordered_flat_map<ChunkPos, uint8_t > m_neighboursCount;
        boost::unordered_flat_map<ChunkPos, uint8_t > m_neighboursDecoratedCount;
        boost::unordered_flat_map<ChunkPos, uint8_t > m_neighboursPropagatedCount;

        boost::asio::thread_pool m_backgroundPool{4};
        std::atomic<int> m_activeThreadsCount{0};
        const int MAX_WORKER_THREADS = 4;
        std::jthread updateThread;
    };
}
