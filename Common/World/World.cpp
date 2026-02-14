#include "World.h"

#include "Common/Ligth.h"
#include "Common/Utils/PositionTo.h"
#include "WorldListener.h"
#include "Common/Network/NetworkTypes.h"

namespace {
    int fast_mod(const int x) {
        return x & (Mc::CHUNK_WIDTH - 1);
    }
}

namespace Mc {
    Block::Type World::GetBlockAt(glm::vec3 position) const {
        ChunkPos chunkPos = PositionToChunkPos(position);

        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        if (auto it = m_chunksData.find(chunkPos); it != m_chunksData.end()) {
            return it->second->GetBlockType(x, y, z);
        }
        return Block::Type::AIR;
    }


    void World::SetBlockType(const glm::vec3 position, const Block::Type newType, bool localPlayerSet) {
        ChunkPos chunkPos = PositionToChunkPos(position); {
            int x = fast_mod(static_cast<int>(std::floor(position.x)));
            int z = fast_mod(static_cast<int>(std::floor(position.z)));
            int y = static_cast<int>(position.y);

            auto it = m_chunksData.find(chunkPos);
            if (it != m_chunksData.end()) {
                if (it->second->GetBlockType(x, y, z) == newType) { return; }
                it->second->SetBlockType(x, y, z, newType);
            }
        }
        BlockChange blockChange{position, newType};
        auto dirtyChunksPos = LightUpdateAfterBlockChange(m_chunksData, blockChange);

        for (auto dirtyChunkPos: dirtyChunksPos) {
            m_dirtyChunks.insert(dirtyChunkPos);
        }

        for (auto &listener: m_listeners) {
            listener->OnBlockChanged(blockChange, localPlayerSet ? LOCAL_PLAYER_ID : SERVER_ID);
        }
    }

    uint8_t World::GetLightAt(glm::vec3 position) const {
        ChunkPos chunkPos = PositionToChunkPos(position);

        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        if (auto it = m_chunksData.find(chunkPos); it != m_chunksData.end()) {
            return it->second->GetLight(x, y, z);
        }
        assert(false);
        return 0;
    }

    void World::SetLight(glm::vec3 position, uint8_t newLight) {
        ChunkPos chunkPos = PositionToChunkPos(position);
        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        auto it = m_chunksData.find(chunkPos);
        if (it != m_chunksData.end()) {
            it->second->SetLight(x, y, z, newLight);
        } else {
            assert(false);
        }
    }

    void World::SetChunkData(const ChunkPos chunkPos, const std::shared_ptr<ChunkColumn> &chunkData) {
        m_chunksData[chunkPos] = std::move(chunkData);
        for (auto &listener: m_listeners) {
            listener->OnChunkLoaded(chunkPos);
        }
    }

    void World::UnloadChunkData(ChunkPos chunkPos) {
        m_chunksData[chunkPos] = nullptr;
        for (auto &listener: m_listeners) {
            listener->OnChunkUnloaded(chunkPos);
        }
    }
}
