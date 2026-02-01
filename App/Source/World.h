#pragma once
#include <array>
#include <memory>

#include "TerrainGenerator.h"
#include "Type.h"
#include "glm/vec3.hpp"
#include <boost/asio/thread_pool.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>

#include "ChunkOffsetIt.h"
#include "Core/Utils/AsyncQueue.h"


namespace Mc {
    constexpr int CHUNK_WIDTH = 16;
    constexpr int CHUNK_HEIGHT = 256;
    constexpr int CHUNK_VOLUME = CHUNK_WIDTH * CHUNK_WIDTH * CHUNK_HEIGHT;
    constexpr int INITIAL_RENDER_DISTANCE = 10;

    struct ChunkPos {
        int x, z;

        auto operator<=>(const ChunkPos &o) const = default;
    };

    inline std::size_t hash_value(const ChunkPos &p) {
        std::size_t seed = 0;
        boost::hash_combine(seed, p.x);
        boost::hash_combine(seed, p.z);
        return seed;
    }


    struct ChunkMeshResult {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        ChunkPos pos;
        std::array<uint8_t, CHUNK_VOLUME> updatedLight{};
        std::bitset<4> updatedLightChunks{};
    };

    struct ChunkData {
        ChunkPos pos{};

        void SetBlockType(int x, int y, int z, Block::Type);
        Block::Type GetBlockType(int x, int y, int z) const;

        void SetLight(int x, int y, int z, uint8_t light);
        uint8_t GetLight(int x, int y, int z) const;

        std::array<Block::Type, CHUNK_VOLUME> blocks{};
        std::array<uint8_t, CHUNK_VOLUME> light{};
    };

    struct ChunkSnapshot {
        ChunkData center;
        ChunkData left, right, front, back;
        ChunkData frontLeft, frontRight, backLeft, backRight;
    };

    enum class ChunkNeighbour {
        LEFT,
        RIGHT,
        FRONT,
        BACK
    };

    struct DirtyChunk {
        ChunkPos pos{};
        std::optional<ChunkNeighbour> trigeringChunk=std::nullopt;
        bool priority{false};
        auto operator<=>(const DirtyChunk &) const = default;
    };

    inline std::size_t hash_value(const DirtyChunk &p) {
        std::size_t seed = 0;
        boost::hash_combine(seed, p.pos);
        return seed;
    }

    class World {
    public:
        Block::Type GetBlockAt(glm::vec3 position) const;

        void SetBlockType(glm::vec3 position, Block::Type newType);

        void BreakBlock(const glm::vec3 &pos, float damaging_time);

        void PlaceBlock(const glm::vec3 &pos, Block::Type blockType);

        void Update(float deltaTime, glm::vec3 position);

        void OnImGuiRender();

        const std::vector<ChunkPos> &GetChunksToDraw() const { return m_chunksToDraw; };

        std::vector<std::unique_ptr<ChunkMeshResult> > SyncAndGetReadyMeshes();

    private:
        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};

        boost::asio::thread_pool m_backgroundPool{1};
        boost::asio::thread_pool m_urgentPool{2};
        AsyncQueue<std::unique_ptr<ChunkMeshResult> > m_meshResults;
        AsyncQueue<std::unique_ptr<ChunkData> > m_generatedChunks;

        using ChunkMap = boost::unordered_flat_map<ChunkPos, std::shared_ptr<ChunkData> >;
        using DirtyChunkSet = boost::unordered_flat_set<DirtyChunk>;
        using ChunkSet = boost::unordered_flat_set<ChunkPos>;
        ChunkMap m_chunkData;
        ChunkSet m_chunkGenerated;
        DirtyChunkSet m_dirtyChunks;

        int m_renderDistance{INITIAL_RENDER_DISTANCE};
        ChunkOffsetIt m_chunkOffsetIt{m_renderDistance};

        std::vector<ChunkPos> m_chunksToDraw{};
    };
}
