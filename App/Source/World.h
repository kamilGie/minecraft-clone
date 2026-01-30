#pragma once
#include <array>
#include <memory>
#include <shared_mutex>

#include "TerrainGenerator.h"
#include "Type.h"
#include "glm/vec3.hpp"
#include <boost/asio/thread_pool.hpp>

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

    struct ChunkMeshTask {
        ChunkPos pos;

        std::array<Block::Type, CHUNK_VOLUME> centerBlocks;

        std::array<Block::Type, CHUNK_VOLUME> left;
        std::array<Block::Type, CHUNK_VOLUME> right;
        std::array<Block::Type, CHUNK_VOLUME> front;
        std::array<Block::Type, CHUNK_VOLUME> back;

        // Wynik działania workera (tu zapisze wierzchołki)
        std::shared_ptr<ChunkMeshResult> result;
    };

    struct ChunkPosHash {
        size_t operator()(const ChunkPos &p) const noexcept {
            auto h1 = std::hash<int>{}(p.x);
            auto h2 = std::hash<int>{}(p.z);
            return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
        }
    };

    struct ChunkData {
        ChunkData() {
            pendingVertices.reserve(2000);
            pendingIndices.reserve(1000);
        }


        std::atomic<bool> isDirty = false;
        std::atomic<bool> meshReadyToUpload = false;

        std::vector<float> pendingVertices{};
        std::vector<unsigned int> pendingIndices{};

        void SetBlockType(int x, int y, int z, Block::Type);

        Block::Type GetBlockType(int x, int y, int z) const;

    private:
        std::array<Block::Type, CHUNK_VOLUME> blocks{};
    };

    class World {
    public:
        Block::Type GetBlockType(glm::vec3 position) const;

        void SetBlockType(glm::vec3 position, Block::Type newType);

        void GetChunksToDraw(std::vector<std::pair<ChunkData *, ChunkPos> > &outChunks);

        void RenderChunksLogic(glm::vec3 position);

        void BreakBlock(const glm::vec3 &pos, float damaging_time);

        void PlaceBlock(const glm::vec3 &pos, Block::Type blockType);

        void ChunkGeneratingLoop();

        std::atomic<glm::ivec2> m_mainChunkPos{glm::ivec2(0, 0)};
        std::atomic<int> m_renderDistance{10};

        void OnImGuiRender();

    private:
        bool SetChunkMesh(ChunkData *chunkData, ChunkPos chunkPos);

        void ProcessFinishedMeshes();

        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};
        boost::asio::thread_pool m_threadPool;
        std::mutex m_resultsMutex;
        std::vector<std::shared_ptr<ChunkMeshResult>> m_meshResults;

        mutable std::shared_mutex m_worldMutex;
        std::unordered_map<ChunkPos, std::unique_ptr<ChunkData>, ChunkPosHash> m_chunkData;

        struct ChunkOffset {
            int x, z;
            float distSq;
        };
        std::vector<ChunkOffset> m_offsets;
        void fillOffset();
        std::atomic<bool> m_renderDistanceChange=true;

        std::mutex m_drawListMutex;
        std::vector<std::pair<ChunkData *, ChunkPos> > m_chunksToDraw;
    };
}
