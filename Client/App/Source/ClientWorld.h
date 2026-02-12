#pragma once
#include <array>
#include <memory>

#include "Common/Type.h"
#include "glm/vec3.hpp"
#include <boost/asio/thread_pool.hpp>
#include <boost/unordered/unordered_flat_set.hpp>
#include "Common/World/World.h"

#include "ChunkOffsetIt.h"
#include "Common/Network/NetworkChannel.h"
#include "Common/Utils/AsyncQueue.h"

namespace Mc {
    struct ChunkMeshResult {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        ChunkPos pos;
        std::array<uint8_t, CHUNK_VOLUME> updatedLight{};
    };

    class ClientWorld : public World {
    public:
        void BreakBlock(const glm::vec3 &pos, float damaging_time);

        void PlaceBlock(const glm::vec3 &pos, Block::Type blockType);

        void Update(float deltaTime, glm::vec3 position);

        void OnImGuiRender();

        const std::vector<ChunkPos> &GetChunksToDraw() const { return m_chunksToDraw; }

        std::vector<std::unique_ptr<ChunkMeshResult> > SyncAndGetReadyMeshes();

        AsyncQueue<std::shared_ptr<ChunkData> > m_generatedChunks;

        ChunkMap& chunksData() { return m_chunksData; };
    private:
        ChunkPos lastChunkPos{-999 ,-999};

        AsyncQueue<std::unique_ptr<ChunkMeshResult> > m_meshResults;

    public:
        ChunkSet m_chunkGenerated;

        boost::asio::thread_pool m_backgroundPool{2};
        std::atomic<int> m_activeThreadsCount{0};
        const int MAX_WORKER_THREADS = 2;

        int m_renderDistance{INITIAL_RENDER_DISTANCE};
        ChunkOffsetIt m_chunkOffsetIt{m_renderDistance};

        std::vector<ChunkPos> m_chunksToDraw{};
    };
}
