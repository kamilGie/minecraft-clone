#pragma once
#include "Common/Type.h"


namespace Mc {
    struct ChunkPos;
    class World;

    class WorldListener {
    public:
        virtual ~WorldListener() = default;

        virtual void OnBlockChanged(int x, int y, int z, Mc::Block::Type, bool localPlayerChange = true) {
        }

        virtual void OnChunkLoaded(const ChunkPos &chunkPos) {
        }

        virtual void OnChunkUnloaded(const ChunkPos &chunkPos) {
        }

        void SetWorld(World *world) { m_world = world; };

    protected:
        World *m_world{};
    };
}
