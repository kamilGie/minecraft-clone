#pragma once
#include <array>
#include <memory>

#include "../../../Common/TerrainGenerator.h"
#include "Common/Type.h"
#include "glm/vec3.hpp"
#include <boost/asio/thread_pool.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>
#include "Common/World.h"

#include "ChunkOffsetIt.h"
#include "Common/Utils/AsyncQueue.h"

namespace Mc {
    struct ChunkMeshResult {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        ChunkPos pos;
        std::array<uint8_t, CHUNK_VOLUME> updatedLight{};
    };

    class ClientWorld {
    public:
        Block::Type GetBlockAt(glm::vec3 position) const;

        void SetBlockType(glm::vec3 position, Block::Type newType);


        uint8_t GetLightAt(glm::vec3 position) const;

        void SetLight(glm::vec3 position, uint8_t newType);

        void BreakBlock(const glm::vec3 &pos, float damaging_time);

        void PlaceBlock(const glm::vec3 &pos, Block::Type blockType);

        int distance(ChunkPos chunkPos);

        void Update(float deltaTime, glm::vec3 position);

        void OnImGuiRender();

        const std::vector<ChunkPos> &GetChunksToDraw() const { return m_chunksToDraw; };

        std::vector<std::unique_ptr<ChunkMeshResult> > SyncAndGetReadyMeshes();

        AsyncQueue<std::shared_ptr<ChunkData> > m_generatedChunks;
    private:
        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};

        boost::asio::thread_pool m_backgroundPool{1};
        boost::asio::thread_pool m_urgentPool{3};
        AsyncQueue<std::unique_ptr<ChunkMeshResult> > m_meshResults;

        using ChunkMap = boost::unordered_flat_map<ChunkPos, std::shared_ptr<ChunkData> >;
        using ChunkSet = boost::unordered_flat_set<ChunkPos>;
    public:
        ChunkMap m_chunkData;
        ChunkSet m_chunkGenerated;
        ChunkSet m_dirtyChunks;

        UniquePriorityQueue m_updateQueue;
        std::atomic<int> m_activeThreadsCount{0};
        const int MAX_WORKER_THREADS = 3;

        int m_renderDistance{INITIAL_RENDER_DISTANCE};
        ChunkOffsetIt m_chunkOffsetIt{m_renderDistance};

        std::vector<ChunkPos> m_chunksToDraw{};
    };
}
