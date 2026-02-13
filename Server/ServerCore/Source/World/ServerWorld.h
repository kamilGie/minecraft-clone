#pragma once
#include <future>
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


        void Update(const std::array<std::shared_ptr<RemotePlayer>, 32> &remotePlayers);

    private:
        ChunkSet GenerateChunks(ChunkSet);

        void DecorateChunk(ChunkPos chunkPos);
        void PropagateChunk(ChunkPos chunkPos);
        void GenerateChunk(ChunkPos chunkPos);

    private:
        ChunkMap m_generateBufferChunkMap;

        std::future<ChunkSet> m_generateTask;

        TerrainGenerator m_terrainGenerator;
        AsyncQueue<std::shared_ptr<ChunkColumn> > m_generatedChunks{};
        ChunkSet m_DecoratedChunks;
        ChunkSet m_DoneQueue;
        ChunkSet m_pendingChunkData;
        boost::unordered_flat_map<ChunkPos, uint8_t > m_neighboursCount;
        boost::unordered_flat_map<ChunkPos, uint8_t > m_neighboursDecoratedCount;
        boost::unordered_flat_map<ChunkPos, uint8_t > m_neighboursPropagatedCount;
    };
}
