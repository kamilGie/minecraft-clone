#pragma once
#include "BlockChange.h"


namespace Mc {
    constexpr int16_t SERVER_ID = 255;

    struct ChunkPos;
    class World;

    class WorldListener {
    public:
        virtual ~WorldListener() = default;

        virtual void OnBlockChanged(BlockChange blockChange, std::optional<uint8_t> playerId = std::nullopt) {
        }

        virtual void OnChunkLoaded(const ChunkPos &chunkPos, std::optional<uint8_t> playerId = std::nullopt) {
        }

        virtual void OnChunkUnloaded(const ChunkPos &chunkPos, std::optional<uint8_t> playerId = std::nullopt) {
        }

        void SetWorld(World *world) { m_world = world; };

    protected:
        World *m_world{};
    };
}
