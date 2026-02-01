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
#include <boost/heap/pairing_heap.hpp>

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

    struct BlockChange {
        glm::ivec3 pos;
        Block::Type type;
    };

    struct ChunkUpdateTask {
        ChunkPos pos;
        int distanceToPlayer;
        std::bitset<4> trigeredChunk;
        std::optional<BlockChange> placedBlock=std::nullopt;

        bool operator<(const ChunkUpdateTask &other) const {
            return distanceToPlayer > other.distanceToPlayer;
        }
    };

    class UniquePriorityQueue {
        using HeapType = boost::heap::pairing_heap<ChunkUpdateTask>;
        HeapType m_queue;

        boost::unordered_flat_map<ChunkPos, HeapType::handle_type> m_lookup;

    public:
        void Push(ChunkPos pos, int dist, std::optional<BlockChange> block) {
            Push(pos,dist,0b0000,block);
        }

        void Push(ChunkPos pos, int dist, std::bitset<4> trigeredChunk = 0b1111,std::optional<BlockChange> block=std::nullopt) {
            auto it = m_lookup.find(pos);

            if (it != m_lookup.end()) {
                HeapType::handle_type handle = it->second;

                ChunkUpdateTask &task = const_cast<ChunkUpdateTask &>(*handle);

                bool priorityChanged = false;

                if (dist < task.distanceToPlayer) {
                    task.distanceToPlayer = dist;
                    priorityChanged = true;
                }

                task.trigeredChunk |= trigeredChunk;

                if (priorityChanged) {
                    m_queue.increase(handle);
                }
            } else {
                ChunkUpdateTask newTask{pos, dist, trigeredChunk,block};

                auto handle = m_queue.push(newTask);
                m_lookup.emplace(pos, handle);
            }
        }

        ChunkUpdateTask Pop() {
            if (m_queue.empty()) return {{0, 0}, 0, 0}; // Zwróć pusty/bezpieczny obiekt

            ChunkUpdateTask task = m_queue.top();
            m_queue.pop();

            m_lookup.erase(task.pos);

            return task;
        }

        bool Empty() const { return m_queue.empty(); }

        // Opcjonalnie: sprawdzenie czy chunk już czeka
        bool Contains(ChunkPos pos) const { return m_lookup.contains(pos); }
    };


    class World {
    public:
        Block::Type GetBlockAt(glm::vec3 position) const;

        void SetBlockType(glm::vec3 position, Block::Type newType);

        void BreakBlock(const glm::vec3 &pos, float damaging_time);

        void PlaceBlock(const glm::vec3 &pos, Block::Type blockType);

        int distance(ChunkPos chunkPos);

        void Update(float deltaTime, glm::vec3 position);

        void OnImGuiRender();

        const std::vector<ChunkPos> &GetChunksToDraw() const { return m_chunksToDraw; };

        std::vector<std::unique_ptr<ChunkMeshResult> > SyncAndGetReadyMeshes();

    private:
        TerrainGenerator m_terrainGenerator;
        ChunkPos lastChunkPos{-9999, -9999};

        boost::asio::thread_pool m_backgroundPool{1};
        boost::asio::thread_pool m_urgentPool{3};
        AsyncQueue<std::unique_ptr<ChunkMeshResult> > m_meshResults;
        AsyncQueue<std::unique_ptr<ChunkData> > m_generatedChunks;

        using ChunkMap = boost::unordered_flat_map<ChunkPos, std::shared_ptr<ChunkData> >;
        using ChunkSet = boost::unordered_flat_set<ChunkPos>;
        ChunkMap m_chunkData;
        ChunkSet m_chunkGenerated;

        UniquePriorityQueue m_updateQueue;
        std::atomic<int> m_activeThreadsCount{0};
        const int MAX_WORKER_THREADS = 3;

        int m_renderDistance{INITIAL_RENDER_DISTANCE};
        ChunkOffsetIt m_chunkOffsetIt{m_renderDistance};

        std::vector<ChunkPos> m_chunksToDraw{};
    };
}
