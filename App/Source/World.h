#pragma once
#include <array>
#include <memory>
#include <shared_mutex>

#include "TerrainGenerator.h"
#include "Type.h"
#include "glm/vec3.hpp"
#include <boost/asio/thread_pool.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>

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
        auto operator<=>(const ChunkPos &o) const = default;
    };

    inline std::size_t hash_value(const ChunkPos& p) {
        std::size_t seed = 0;
        boost::hash_combine(seed, p.x);
        boost::hash_combine(seed, p.z);
        return seed;
    }

    struct ChunkMeshResult {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        ChunkPos pos;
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
        World();

        Block::Type GetBlockAt(glm::vec3 position) const;
        void SetBlockType(glm::vec3 position, Block::Type newType);

        void BreakBlock(const glm::vec3 &pos, float damaging_time);
        void PlaceBlock(const glm::vec3 &pos, Block::Type blockType);

        void Update(glm::vec3 position);
        void OnImGuiRender();

        const std::vector<ChunkPos>& GetChunksToDraw() const { return m_chunksToDraw; };
        const std::vector<std::unique_ptr<ChunkMeshResult>> GetMeshResult();

        int m_renderDistance{10};

    private:
        static ChunkMeshResult SetChunkMesh(const ChunkSnapshot& data);

        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};

        boost::asio::thread_pool m_threadPool{2};
        AsyncQueue<std::unique_ptr<ChunkMeshResult> > m_meshResults;
        AsyncQueue<std::unique_ptr<ChunkData> > m_generatedChunks;

        using ChunkMap = boost::unordered_flat_map<ChunkPos, std::shared_ptr<ChunkData>>;
        using ChunkSet = boost::unordered_flat_set<ChunkPos>;
        ChunkMap m_chunkData;
        ChunkSet m_chunkGenerated;
        ChunkSet m_dirtyChunks;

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
