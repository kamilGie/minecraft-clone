#pragma once
#include "BlockChange.h"


namespace Mc {
    constexpr int16_t LOCAL_PLAYER_ID = 0;
    constexpr int16_t SERVER_ID = 255;

    struct ChunkPos;
    class World;

    class WorldListener {
    public:
        virtual ~WorldListener() = default;

        virtual void OnBlockChanged(BlockChange blockChange, uint8_t playerId=LOCAL_PLAYER_ID) {
        }

        virtual void OnChunkLoaded(const ChunkPos &chunkPos, uint8_t playerId=LOCAL_PLAYER_ID) {
        }

        virtual void OnChunkUnloaded(const ChunkPos &chunkPos, uint8_t playerId=LOCAL_PLAYER_ID) {
        }

        void SetWorld(World *world) { m_world = world; };

    protected:
        World *m_world{};
    };
}
