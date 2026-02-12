#pragma once
#include "Common/Type.h"


namespace Mc {
    struct ChunkPos;
    class World;

    class WorldListener {
    public:
        virtual ~WorldListener() = default;

        virtual void OnBlockChanged(int x, int y, int z, Mc::Block::Type, bool localPlayerChange = false) {
        }

        virtual void OnChunkLoaded(const ChunkPos &chunkPos, uint8_t playerId=0) {
        }

        virtual void OnChunkUnloaded(const ChunkPos &chunkPos, uint8_t playerId=0) {
        }

        void SetWorld(World *world) { m_world = world; };

    protected:
        World *m_world{};
    };
}
