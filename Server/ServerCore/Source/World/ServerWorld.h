#pragma once
#include <boost/asio/thread_pool.hpp>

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
        void update();

        void PlayerChunkStreaming(ChunkPos chunkPos, RemotePlayer &remotePlayer, Network::NetworkChannel *networkChannel);

    private:
        void propagadeLight(ChunkPos chunkPos);
        TerrainGenerator m_terrainGenerator;
        AsyncQueue<std::shared_ptr<ChunkData> > m_generatedChunks{};
        UniquePriorityQueue m_updateQueue;
        ChunkSet m_pendingChunkData;

        boost::asio::thread_pool m_backgroundPool{2};
        std::atomic<int> m_activeThreadsCount{0};
        const int MAX_WORKER_THREADS = 2;
    };
}
