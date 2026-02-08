#pragma once
#include <variant>

#include "Common/World/World.h"
#include "glm/vec3.hpp"

namespace Mc::Network {
    struct Player {
        glm::vec3 position;
    };

    using Packet = std::variant<int,Player,ChunkData,BlockChange>;
}

