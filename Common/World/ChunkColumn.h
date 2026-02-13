#pragma once
#include <boost/container_hash/hash.hpp>
#include "Common/Type.h"

namespace Mc {
    constexpr int CHUNK_WIDTH = 16;
    constexpr int CHUNK_HEIGHT = 256;
    constexpr int CHUNK_VOLUME = CHUNK_WIDTH * CHUNK_WIDTH * CHUNK_WIDTH;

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
        std::array<Block::Type, CHUNK_VOLUME> blocks{};
        std::array<uint8_t, CHUNK_VOLUME> light{};

        void SetBlockType(int x, int y, int z, Block::Type);

        Block::Type GetBlockType(int x, int y, int z) const;

        void SetLight(int x, int y, int z, uint8_t light);

        uint8_t GetLight(int x, int y, int z) const;
    };

    struct ChunkColumn {
        ChunkPos pos;

        explicit ChunkColumn(ChunkPos pos) : pos(pos) {
        };

        //deep copy
        ChunkColumn(const ChunkColumn &other);

        ChunkColumn &operator=(const ChunkColumn &other);

        ChunkColumn(ChunkColumn &&other) = default;

        ChunkColumn &operator=(ChunkColumn &&other) = default;

        void SetBlockType(int x, int y, int z, Block::Type);

        Block::Type GetBlockType(int x, int y, int z) const;

        void SetLight(int x, int y, int z, uint8_t light);

        uint8_t GetLight(int x, int y, int z) const;

        std::array<std::shared_ptr<ChunkData>, CHUNK_HEIGHT / CHUNK_WIDTH> chunkData{};
    };
}
