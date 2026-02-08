#pragma once
#include "glm/vec3.hpp"
#include "Common/World/World.h"

namespace Mc {
    inline const ChunkPos PositionToChunkPos(glm::vec3 pos) {
        return {
            int(std::floor(pos.x / CHUNK_WIDTH)),
            int(std::floor(pos.z / CHUNK_WIDTH))
        };
    }
}
