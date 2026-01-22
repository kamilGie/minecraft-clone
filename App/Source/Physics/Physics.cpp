#include "Physics.h"

#include "Type.h"
#include "World.h"

#define GLM_ENABLE_EXPERIMENTAL
#include "glm/common.hpp"
#include "glm/gtx/dual_quaternion.hpp"

namespace Mc::Physics {
    std::optional<RaycastHit> Physics::Raycast(const glm::vec3 &start, const glm::vec3 &dir,  World &world, float maxDist) {
        glm::ivec3 mapPos = glm::floor(start);
        glm::vec3 rayDir = glm::normalize(dir);

        glm::vec3 deltaDist;
        deltaDist.x = (std::abs(rayDir.x) < 1e-5) ? 1e30 : std::abs(1.0f / rayDir.x);
        deltaDist.y = (std::abs(rayDir.y) < 1e-5) ? 1e30 : std::abs(1.0f / rayDir.y);
        deltaDist.z = (std::abs(rayDir.z) < 1e-5) ? 1e30 : std::abs(1.0f / rayDir.z);

        glm::ivec3 step;
        glm::vec3 sideDist;

        if (rayDir.x < 0) {
            step.x = -1;
            sideDist.x = (start.x - mapPos.x) * deltaDist.x;
        } else {
            step.x = 1;
            sideDist.x = (mapPos.x + 1.0f - start.x) * deltaDist.x;
        }

        if (rayDir.y < 0) {
            step.y = -1;
            sideDist.y = (start.y - mapPos.y) * deltaDist.y;
        } else {
            step.y = 1;
            sideDist.y = (mapPos.y + 1.0f - start.y) * deltaDist.y;
        }

        if (rayDir.z < 0) {
            step.z = -1;
            sideDist.z = (start.z - mapPos.z) * deltaDist.z;
        } else {
            step.z = 1;
            sideDist.z = (mapPos.z + 1.0f - start.z) * deltaDist.z;
        }

        glm::ivec3 faceNormal = {0, 0, 0};
        int maxSteps = static_cast<int>(maxDist * 1.5f) + 2; // Zapas bezpieczeństwa

        for (int i = 0; i < maxSteps; i++) {
            if (glm::length(glm::vec3(mapPos) - start) > maxDist) {
                break;
            }

            if (sideDist.x < sideDist.y) {
                if (sideDist.x < sideDist.z) {
                    sideDist.x += deltaDist.x;
                    mapPos.x += step.x;
                    faceNormal = glm::ivec3(-step.x, 0, 0);
                } else {
                    sideDist.z += deltaDist.z;
                    mapPos.z += step.z;
                    faceNormal = glm::ivec3(0, 0, -step.z);
                }
            } else {
                if (sideDist.y < sideDist.z) {
                    sideDist.y += deltaDist.y;
                    mapPos.y += step.y;
                    faceNormal = glm::ivec3(0, -step.y, 0);
                } else {
                    sideDist.z += deltaDist.z;
                    mapPos.z += step.z;
                    faceNormal = glm::ivec3(0, 0, -step.z);
                }
            }

            if (auto block = world.blockAt(mapPos)) {
                if (*block != Block::Type::AIR) {
                    return RaycastHit(mapPos, faceNormal);
                }
            }
        }
        return std::nullopt;
    }
}
