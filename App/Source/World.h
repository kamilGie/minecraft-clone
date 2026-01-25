#pragma once
#include <array>
#include <memory>
#include <mutex>
#include <queue>

#include <shared_mutex>

#include "TerrainGenerator.h"
#include "Core/Renderer/IndexBuffer.h"
#include "Type.h"
#include "Core/Renderer/VertexArray.h"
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
        std::array<std::array<std::array<Block::Type, ChunkSizeZ>, ChunkSizeY>, CHUNK_WIDTH> blocks{};
        bool isDirty = false;
        bool hasMesh = false;

        std::vector<float> pendingVertices;
        std::vector<unsigned int> pendingIndices;

        std::atomic<bool> meshReadyToUpload = false;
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

    struct Chunk {
        void updateChunk();

        Chunk(ChunkPos chunk_pos, std::array<Chunk *, 4> neighbours);

        std::vector<unsigned int> indices;
        std::vector<float> trangles;
        std::array<Chunk *, 4> m_neighbours;

        ChunkPos m_pos;
        std::array<std::array<std::array<Block::Type, ChunkSizeZ>, ChunkSizeY>, CHUNK_WIDTH> blocks{};

        std::atomic<int> state{static_cast<int>(chunkState::toInit)};

        Block::Type getBlockType(const glm::vec3 &blockPos, Block::FaceDirection faceDirection) const;

        void reloadChunk(bool main = 0);
    };


    class World {
    public:
        Block::Type *blockAt(glm::vec3 position);

        std::vector<std::shared_ptr<Chunk> > ChunksToDraw() const;

        void renderChunks(glm::vec3 position);

        void updateChunks();

        void BreakBlock(const glm::vec3 &pos, float m_damaging_time);


        void PlaceBlock(glm::vec3 blockPos, Block::Type blockType);

        std::atomic<glm::vec3> m_position{glm::vec3(0.0f, 0.0f, 0.0f)};
        int m_renderDistance{10};

        void ChunkGeneratingAndRendering();


        void addChunk(ChunkPos chunkPos, std::shared_ptr<Chunk> chunk);

        std::shared_ptr<Chunk> getChunk(ChunkPos chunkPos);

    private:
        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};
        std::shared_mutex chunksMutex;
        std::unordered_map<ChunkPos, std::shared_ptr<Chunk>, ChunkPosHash> chunks;
        std::vector<std::shared_ptr<Chunk> > chunksToDraw{};
    };
}
