#pragma once
#include <array>
#include <memory>
#include "TerrainGenerator.h"
#include "Type.h"
#include "glm/vec3.hpp"

namespace Mc {
    class World;
    constexpr int CHUNK_WIDTH = 16;
    constexpr int ChunkSizeY = 256;
    constexpr int ChunkSizeZ = 16;
    constexpr int ChunksCountX = 10;
    constexpr int ChunksCountZ = 10;


    struct ChunkPos {
        int x, z;

        bool operator==(const ChunkPos &o) const {
            return x == o.x && z == o.z;
        }

        bool operator!=(const ChunkPos &o) const {
            return x != o.x || z != o.z;
        }
    };

    struct ChunkData {
        std::array<Block::Type, CHUNK_WIDTH * CHUNK_WIDTH * ChunkSizeY> blocks{};
        bool isDirty = false;
        bool isInited = false;

        std::vector<float> pendingVertices{};
        std::vector<unsigned int> pendingIndices{};

        std::atomic<bool> meshReadyToUpload = false;

        void SetBlockType(int x,int y,int z,Block::Type);
        Block::Type GetBlockType(int x, int y, int z) const;
        Block::Type *GetBlockPtr(int x, int y, int z);
    };

    struct ChunkPosHash {
        size_t operator()(const ChunkPos &p) const noexcept {
            return std::hash<int>()(p.x) ^ (std::hash<int>()(p.z) << 1);
        }
    };

    enum class chunkState {
        toInit,
        toReload,
        toBind,
        toDraw,
        toUpdate
    };

    class World {
    public:
        Block::Type *blockAt(glm::vec3 position) const;

        std::vector<std::pair< ChunkData*,ChunkPos>> ChunksToDraw();

        void renderChunks(glm::vec3 position);

        void SetChunkMesh(ChunkData* chunkData, ChunkPos chunkPos);

        void BreakBlock(const glm::vec3 &pos, float m_damaging_time);


        void PlaceBlock(glm::vec3 blockPos, Block::Type blockType) const;

        std::atomic<glm::vec3> m_position{glm::vec3(0.0f, 0.0f, 0.0f)};
        int m_renderDistance{10};

        void ChunkGeneratingAndRendering();

    private:
        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};
        std::unordered_map<ChunkPos, std::unique_ptr<ChunkData>, ChunkPosHash> m_chunkDate;
        std::vector<std::pair<ChunkData*, ChunkPos>> m_chunksToDraw{};
    };
}
