#pragma once
#include <glm/vec3.hpp>
#include <optional>

namespace Mc {
    class ClientWorld;
}

namespace Mc::Physics {
    struct RaycastHit {
        glm::ivec3 blockPos;
        glm::ivec3 faceNormal;

        RaycastHit(glm::ivec3 pos, glm::ivec3 normal)
            : blockPos(pos), faceNormal(normal) {
        }

        bool operator==(const RaycastHit &) const = default;
    };

    std::optional<RaycastHit> Raycast(const glm::vec3 &start, const glm::vec3 &dir, ClientWorld &world, float maxDist = 10);
}
