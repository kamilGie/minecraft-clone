#pragma once
#include <glm/vec3.hpp>
#include "Common/Type.h"


namespace Mc {
    struct BlockChange {
        glm::vec3 pos;
        Block::Type newType;
    };
}
