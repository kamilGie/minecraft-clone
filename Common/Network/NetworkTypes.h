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

    constexpr uint8_t TARGET_BROADCAST = -1;
    constexpr uint8_t TARGET_DEFAULT = 0;
    constexpr uint8_t SINGLE_PLAYER_ID = 0;
    struct IncomingPacket {
        Packet packet;
        uint8_t targetId=TARGET_DEFAULT;
    };
}

