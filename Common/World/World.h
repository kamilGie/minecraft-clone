#pragma once
#include <boost/heap/pairing_heap.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>
#include "Common/Type.h"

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
        glm::vec3 pos;
        Block::Type newType;
    };

    struct ChunkUpdateTask {
        ChunkPos pos;
        int distanceToPlayer;

        bool operator<(const ChunkUpdateTask &other) const {
            return distanceToPlayer > other.distanceToPlayer;
        }
    };

    class UniquePriorityQueue {
        using HeapType = boost::heap::pairing_heap<ChunkUpdateTask>;
        HeapType m_queue;

        boost::unordered_flat_map<ChunkPos, HeapType::handle_type> m_lookup;

    public:
        void Push(ChunkPos pos, int dist, std::optional<BlockChange> block = std::nullopt) {
            auto it = m_lookup.find(pos);

            if (it != m_lookup.end()) {
                HeapType::handle_type handle = it->second;

                ChunkUpdateTask &task = const_cast<ChunkUpdateTask &>(*handle);

                bool priorityChanged = false;

                if (dist < task.distanceToPlayer) {
                    task.distanceToPlayer = dist;
                    priorityChanged = true;
                }

                if (priorityChanged) {
                    m_queue.increase(handle);
                }
            } else {
                ChunkUpdateTask newTask{pos, dist };

                auto handle = m_queue.push(newTask);
                m_lookup.emplace(pos, handle);
            }
        }

        ChunkUpdateTask Pop() {
            if (m_queue.empty()) return {{0, 0}, 0 };

            ChunkUpdateTask task = m_queue.top();
            m_queue.pop();

            m_lookup.erase(task.pos);

            return task;
        }

        bool Empty() const { return m_queue.empty(); }

        // Opcjonalnie: sprawdzenie czy chunk już czeka
        bool Contains(ChunkPos pos) const { return m_lookup.contains(pos); }
    };
    using ChunkMap = boost::unordered_flat_map<ChunkPos, std::shared_ptr<ChunkData> >;
    using ChunkSet = boost::unordered_flat_set<ChunkPos>;

    class World {
    public:
        Block::Type GetBlockAt(glm::vec3 position) const;

        void SetBlockType(glm::vec3 position, Block::Type newType);

        uint8_t GetLightAt(glm::vec3 position) const;

        void SetLight(glm::vec3 position, uint8_t newType);

    protected:
        ChunkMap m_chunksData;
        ChunkSet m_dirtyChunks;
    };
}
