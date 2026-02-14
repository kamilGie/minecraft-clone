#pragma once
#include <variant>

#include "Common/World/World.h"
#include "glm/vec3.hpp"

namespace Mc::Network {
    struct Player {
        glm::vec3 position;
    };

    enum class NetworkEvents {
        PlayerConnected,
        PlayerDisconnected,
    };

    using Packet = std::variant<NetworkEvents ,Player,ChunkColumn,BlockChange>;

    struct IncomingPacket {
        Packet packet;
        uint8_t targetId;
    };
}

