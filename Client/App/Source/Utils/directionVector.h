#pragma once
#include "glm/vec3.hpp"
#include "../../../../Common/Type.h"

namespace Mc {
    constexpr glm::ivec3 directionVector(const Block::FaceDirection dir) {
        switch (dir) {
            case Block::FaceDirection::FRONT: return {0, 0, -1};
            case Block::FaceDirection::BACK: return {0, 0, 1};
            case Block::FaceDirection::LEFT: return {-1, 0, 0};
            case Block::FaceDirection::RIGHT: return {1, 0, 0};
            case Block::FaceDirection::TOP: return {0, 1, 0};
            case Block::FaceDirection::BOTTOM: return {0, -1, 0};
            default: return {0, 0, 0};
        }
    }
}
