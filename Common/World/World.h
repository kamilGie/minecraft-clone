#pragma once
#include <boost/heap/pairing_heap.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>

#include "Common/Type.h"
#include "Common/World/ChunkData.h"
#include "Common/World/WorldListener.h"

namespace Mc {
    constexpr int INITIAL_RENDER_DISTANCE = 10;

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
                ChunkUpdateTask newTask{pos, dist};

                auto handle = m_queue.push(newTask);
                m_lookup.emplace(pos, handle);
            }
        }

        ChunkUpdateTask Pop() {
            if (m_queue.empty()) return {{0, 0}, 0};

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
        ~World()=default;
        Block::Type GetBlockAt(glm::vec3 position) const;

        void SetBlockType(glm::vec3 position, Block::Type newType);

        uint8_t GetLightAt(glm::vec3 position) const;

        void SetLight(glm::vec3 position, uint8_t newType);

        void SetChunkData(ChunkPos chunkPos, const std::shared_ptr<ChunkData> &chunkData);
        void UnloadChunkData(ChunkPos chunkPos);

        template<typename T, typename... Args>
        void AddListener(Args... args) {
            auto list = std::make_unique<T>(std::forward<Args>(args)...);
            list->SetWorld(this);
            m_listeners.emplace_back(std::move(list));
        }

        const ChunkData* GetChunkData(ChunkPos chunkPos){return m_chunksData[chunkPos].get();};

    protected:
        ChunkMap m_chunksData;
        ChunkSet m_dirtyChunks;

        std::vector<std::unique_ptr<WorldListener> > m_listeners;
    };
}
