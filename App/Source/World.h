#pragma once
#include <array>
#include <memory>
#include <mutex>
#include <queue>

#include <shared_mutex>

#include "Core/Renderer/IndexBuffer.h"
#include "Type.h"
#include "Core/Renderer/VertexArray.h"
#include "glm/vec3.hpp"

namespace Mc {
    class World;
    constexpr int CHUNK_WIDTH = 16;
    constexpr int ChunkSizeY = 128;
    constexpr int WORLD_TERAIN_Y = ChunkSizeY / 2;
    constexpr int ChunkSizeZ = 16;
    constexpr int ChunksCountX = 10;
    constexpr int ChunksCountZ = 10;

    struct RaycastHit {
        glm::ivec3 blockPos;
        glm::ivec3 faceNormal;
        bool hit;

        bool operator==(const RaycastHit & raycast_hit) const = default;
    };

    struct ChunkPos {
        int x, z;

        bool operator==(const ChunkPos &o) const {
            return x == o.x && z == o.z;
        }

        bool operator!=(const ChunkPos &o) const {
            return x != o.x || z != o.z;
        }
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

    struct Chunk;
    struct LightNode {
        glm::ivec3 pos;
        Chunk *chunk;
    };
    struct Chunk {
        void updateChunk();

        Chunk(ChunkPos chunk_pos, std::array<Chunk *, 4> neighbours);

        void init();

        std::vector<unsigned int> indices;
        std::vector<float> trangles;
        std::array<Chunk *, 4> m_neighbours;

        void Bind();

        ChunkPos m_pos;
        std::array<std::array<std::array<Block::Type, ChunkSizeZ>, ChunkSizeY>, CHUNK_WIDTH> blocks{};
        std::array<uint8_t, CHUNK_WIDTH * CHUNK_WIDTH * CHUNK_WIDTH * ChunkSizeY> lightMap{};

        uint8_t getLight(int x, int y, int z) const;

        void setLight(int x, int y, int z, uint8_t lvl);

        std::unique_ptr<VertexArray> vao;
        std::unique_ptr<VertexBuffer> vb;
        std::unique_ptr<IndexBuffer> ib;

        std::atomic<int> state{static_cast<int>(chunkState::toInit)};

        Block::Type getBlockType(const glm::vec3 &blockPos, Block::FaceDirection faceDirection = Block::FaceDirection::COUNT) const;
        int getBlockLight(const glm::vec3 &blockPos, Block::FaceDirection faceDirection = Block::FaceDirection::COUNT) const;

        void reloadChunk(bool main = 0);
    };




    class World {
    public:
        Block::Type *blockAt(glm::vec3 position);

        std::vector<std::shared_ptr<Chunk> > ChunksToDraw() const;

        void renderChunks(glm::vec3 position);

        void updateChunks();

        void attackingBlock(RaycastHit raycastHit, float m_damaging_time);

        void placingBlock( RaycastHit raycastHit, Block::Type blockType);

        RaycastHit getRaycastHit(const glm::vec3& start, const glm::vec3& dir, float maxDist=10);

        std::atomic<glm::vec3> m_position{glm::vec3(0.0f, 0.0f, 0.0f)};
        int m_renderDistance{10};

        void ChunkGeneratingAndRendering();


        void addChunk(ChunkPos chunkPos, std::shared_ptr<Chunk> chunk);

        void injectLightFromNeighbours(Chunk *currentChunk, std::queue<LightNode> &bfsQueue);

        void calculateSunlight(Chunk *chunk);

        std::shared_ptr<Chunk> getChunk(ChunkPos chunkPos);

    private:
        ChunkPos lastChunkPos{-9999, -9999};
        std::shared_mutex chunksMutex;
        std::unordered_map<ChunkPos, std::shared_ptr<Chunk>, ChunkPosHash> chunks;
        std::vector<std::shared_ptr<Chunk> > chunksToDraw{};
    };
}
