#pragma once
#include <array>
#include <memory>
#include <shared_mutex>

#include "TerrainGenerator.h"
#include "Type.h"
#include "glm/vec3.hpp"
#include <boost/asio/thread_pool.hpp>

#include "Core/Utils/AsyncQueue.h"

namespace Mc {
    constexpr int CHUNK_WIDTH = 16;
    constexpr int CHUNK_HEIGHT = 256;
    constexpr int CHUNK_VOLUME = CHUNK_WIDTH * CHUNK_WIDTH * CHUNK_HEIGHT;

    inline int fast_mod(const int x) {
        return x & (CHUNK_WIDTH - 1);
    }

    struct ChunkPos {
        int x, z;

        bool operator==(const ChunkPos &o) const { return x == o.x && z == o.z; }
        bool operator!=(const ChunkPos &o) const { return x != o.x || z != o.z; }
    };

    struct ChunkMeshResult {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        ChunkPos pos;
    };

    struct ChunkPosHash {
        size_t operator()(const ChunkPos &p) const noexcept {
            auto h1 = std::hash<int>{}(p.x);
            auto h2 = std::hash<int>{}(p.z);
            return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
        }
    };

    struct ChunkData {
        ChunkPos pos{};
        void SetBlockType(int x, int y, int z, Block::Type);
        Block::Type GetBlockType(int x, int y, int z) const;
        std::array<Block::Type, CHUNK_VOLUME> blocks{};
    };

    struct ChunkSnapshot {
        ChunkData center;
        ChunkData left, right, front, back;
    };

    class World {
    public:
        Block::Type GetBlockType(glm::vec3 position) const;

        World();

        void SetBlockType(glm::vec3 position, Block::Type newType);

        std::vector<ChunkPos> GetChunksToDraw();
        std::vector<std::unique_ptr<ChunkMeshResult> > GetMeshResult();

        void BreakBlock(const glm::vec3 &pos, float damaging_time);

        void PlaceBlock(const glm::vec3 &pos, Block::Type blockType);

        std::atomic<int> m_renderDistance{10};

        void OnImGuiRender();

        void UpdateChunkLoading(glm::vec3 position);

    private:
        static ChunkMeshResult SetChunkMesh(ChunkData blocks, std::array<ChunkData, 4> nblocks);

        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};

        boost::asio::thread_pool m_threadPool{3};
        AsyncQueue<std::unique_ptr<ChunkMeshResult> > m_meshResults;
        std::vector<ChunkPos> m_dirtyChunks;
        AsyncQueue<std::unique_ptr<ChunkData> > m_generatedChunks;

        std::unordered_map<ChunkPos, std::unique_ptr<ChunkData>, ChunkPosHash> m_chunkData;
        std::unordered_set<ChunkPos, ChunkPosHash> m_chunkGenerated{};

        struct ChunkOffset {
            int x, z;
            float distSq;
        };

        std::vector<ChunkOffset> m_offsets;

        void fillOffset();

        std::atomic<bool> m_renderDistanceChange = true;

        std::vector<ChunkPos> m_chunksToDraw{};
    };
}
