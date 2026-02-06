#pragma once
#include <variant>

#include "Common/World.h"
#include "glm/vec3.hpp"

namespace Mc::Network {
    struct Player {
        glm::vec3 position;
    };

    using Packet = std::variant<int,Player,std::shared_ptr<ChunkData>>;
}

