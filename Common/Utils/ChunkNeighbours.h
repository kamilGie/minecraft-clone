#pragma once
#include "../World/World.h"

namespace Mc {
    inline ChunkPos LeftNeighbour(ChunkPos pos) {
        return ChunkPos{pos.x - 1, pos.z};
    }

    inline ChunkPos RightNeighbour(ChunkPos pos) {
        return ChunkPos{pos.x + 1, pos.z};
    }

    inline ChunkPos FrontNeighbour(ChunkPos pos) {
        return ChunkPos{pos.x, pos.z - 1};
    }

    inline ChunkPos BackNeighbour(ChunkPos pos) {
        return ChunkPos{pos.x, pos.z + 1};
    }
}
