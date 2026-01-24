#include "Player.h"
#include "imgui.h"
#include "Type.h"
#include "Core/Application.h"
#include "World.h"
#include "Physics/Physics.h"
#include "../../Core/Source/Core/Log/Log.h"

namespace Mc {
    Player::Player() : blocksEq({
                           Block::Type::GRASS,
                           Block::Type::DIRT,
                           Block::Type::STONE,
                           Block::Type::SAND,
                           Block::Type::DIAMOND_ORE,
                           Block::Type::OAK_LOG,
                           Block::Type::OAK_LEAVES,
                           Block::Type::GLASS,
                           Block::Type::PINK_WOOL,
                       }), m_gameMode(GameModes::creative) {
    }

    void Player::update(float deltaTime, World &world) {
        auto window = Core::Application::Get().GetWindow()->GetHandle();
        auto aabbIntersectsBlock = [&](const glm::vec3 &pos, float halfWidth, float height) -> bool {
            float minXf = pos.x - halfWidth;
            float maxXf = pos.x + halfWidth;
            float minYf = pos.y;
            float maxYf = pos.y + height;
            float minZf = pos.z - halfWidth;
            float maxZf = pos.z + halfWidth;

            int minX = static_cast<int>(std::floor(minXf));
            int maxX = static_cast<int>(std::floor(maxXf));
            int minY = static_cast<int>(std::floor(minYf));
            int maxY = static_cast<int>(std::floor(maxYf + 1e-2f)); // -eps by nie wyskoczyć na nast. block
            int minZ = static_cast<int>(std::floor(minZf));
            int maxZ = static_cast<int>(std::floor(maxZf));

            for (int ix = minX; ix <= maxX; ++ix) {
                for (int iy = minY; iy <= maxY; ++iy) {
                    for (int iz = minZ; iz <= maxZ; ++iz) {
                        if (auto b = world.blockAt(glm::vec3(ix, iy, iz))) {
                            if (*b != Block::Type::AIR) return true;
                        }
                    }
                }
            }
            return false;
        };


        auto abbIntersectsBlockPos = [&](const glm::vec3 &playerPos, float halfWidth, float height,
                                         const glm::ivec3 &blockPos)-> bool {
            glm::vec3 playerMin = {
                playerPos.x - halfWidth,
                playerPos.y,
                playerPos.z - halfWidth
            };
            glm::vec3 playerMax = {
                playerPos.x + halfWidth,
                playerPos.y + height,
                playerPos.z + halfWidth
            };

            const auto blockMin = glm::vec3(blockPos);
            const glm::vec3 blockMax = blockMin + glm::vec3(1.0f);

            return playerMin.x < blockMax.x && playerMax.x > blockMin.x && playerMin.y < blockMax.y && playerMax.y >
                   blockMin.y && playerMin.z < blockMax.z && playerMax.z > blockMin.z;
        };


        constexpr float playerHalfWidth = 0.1f;
        const float playerHeight = playerWidth.y;


        glm::vec3 forward = m_cameraOrientation;
        forward.y = 0.0f;
        if (glm::length(forward) > 0.0f) forward = glm::normalize(forward);

        glm::vec3 right = glm::normalize(glm::cross(forward, m_up));

        glm::vec3 moveDir(0.0f);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveDir += forward;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveDir -= forward;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveDir += right;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveDir -= right;

        if (glm::length(moveDir) > 0.0f) moveDir = glm::normalize(moveDir);

        float speed = m_speed * (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ? 2.0f : 1.0f);
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS && !m_IsFlying) {
            playerWidth = {0, 1.6, 0};
            speed *= 0.5;
        } else {
            playerWidth = {0, 1.8, 0};
        }

        glm::vec3 horizontalMove = moveDir * speed * deltaTime;
        // grawitacja + skok
        if (!m_IsFlying) {
            m_velocity.y -= m_gravity * deltaTime;
        } else {
            m_velocity.y = 0;
        }

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && isOnGround && !m_IsFlying) {
            m_velocity.y = m_jumpStrength;
            isOnGround = false;
        } else if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && m_IsFlying) {
            m_velocity.y = m_jumpStrength;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS && m_IsFlying) {
            m_velocity.y = -m_jumpStrength;
        }

        glm::vec3 pos = m_position;
        if (aabbIntersectsBlock(pos, playerHalfWidth, playerHeight) || pos.y < 0) {
            m_position.y++;
            LOG_WARN("invalid player position {0}", m_position);
            return;
        }


        bool isSneaking = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS);

        if (horizontalMove.x != 0.0f) {
            glm::vec3 testPos = pos;
            testPos.x += horizontalMove.x;

            bool collisionWall = aabbIntersectsBlock(testPos, playerHalfWidth, playerHeight);

            bool wouldFall = false;
            if (isSneaking && isOnGround && !m_IsFlying && !collisionWall) {
                if (!aabbIntersectsBlock(testPos - glm::vec3(0.0f, 0.5f, 0.0f), playerHalfWidth, playerHeight)) {
                    wouldFall = true;
                }
            }

            if (!collisionWall && !wouldFall) {
                pos.x = testPos.x;
            }
        }

        if (horizontalMove.z != 0.0f) {
            glm::vec3 testPos = pos;
            testPos.z += horizontalMove.z;

            bool collisionWall = aabbIntersectsBlock(testPos, playerHalfWidth, playerHeight);

            bool wouldFall = false;
            if (isSneaking && isOnGround && !m_IsFlying && !collisionWall) {
                if (!aabbIntersectsBlock(testPos - glm::vec3(0.0f, 0.5f, 0.0f), playerHalfWidth, playerHeight)) {
                    wouldFall = true;
                }
            }

            if (!collisionWall && !wouldFall) {
                pos.z = testPos.z;
            }
        }

        float verticalMove = m_velocity.y * deltaTime;
        if (verticalMove != 0.0f) {
            glm::vec3 testPos = pos;
            testPos.y += verticalMove;

            if (!aabbIntersectsBlock(testPos, playerHalfWidth, playerHeight)) {
                pos.y = testPos.y;
                isOnGround = false;
            } else {
                if (verticalMove < 0.0f) {
                    pos.y = std::floor(pos.y + verticalMove) + 1.0f;;
                    isOnGround = true;
                }
                m_velocity.y = 0.0f;
            }
        }


        if (isOnGround) {
            const glm::vec2 s(m_position.x - pos.x, m_position.z - pos.z);
            m_stepDistanceCounter += glm::length(s);;

            float stepThreshold = 3.0f;

            if (m_stepDistanceCounter > stepThreshold) {
                const auto block = world.blockAt(m_position - glm::vec3{0, 0.1f, 0});

                if (block && *block != Block::Type::AIR) {
                    // soundManager.play(Block::BlockStepSound.at(*block));

                    m_stepDistanceCounter = 0.0f;
                }
            }
        } else {
            m_stepDistanceCounter = 3.0f;
        }

        m_position = pos;


        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        float dx = (float) (mouseX - lastX);
        float dy = (float) (lastY - mouseY);

        lastX = mouseX;
        lastY = mouseY;

        dx *= m_creativeSensitivity;
        dy *= m_creativeSensitivity;

        yaw += dx;
        pitch += dy;

        pitch = glm::clamp(pitch, -89.0f, 89.0f);

        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        m_cameraOrientation = glm::normalize(direction);

        const auto currRayCastHit = Physics::Raycast(m_position + playerWidth, glm::normalize(m_cameraOrientation),
                                                     world);
        bool isNewPointedBlock = currRayCastHit != m_raycastHit;
        m_raycastHit = currRayCastHit;


        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && m_raycastHit) {
            m_damagingTime = isNewPointedBlock ? deltaTime : m_damagingTime + deltaTime;
            world.BreakBlock(m_raycastHit.value().blockPos, m_damagingTime);
        } else {
            m_damagingTime = 0;
        }

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS && m_raycastHit && m_placingBlookCooldown
            <= 0.0f) {
            const auto &placeBlockPos = m_raycastHit.value().blockPos + m_raycastHit.value().faceNormal;
            if (!abbIntersectsBlockPos(m_position, playerHalfWidth, playerHeight, placeBlockPos)) {
                world.PlaceBlock(placeBlockPos, blocksEq[m_activeBlock]);
                m_placingBlookCooldown = 0.2f;
            }
        } else if (m_placingBlookCooldown > 0) {
            m_placingBlookCooldown -= deltaTime;
        }
    }

    void Player::scroll(double yOffset) {
        m_activeBlock = (m_activeBlock - static_cast<int>(yOffset) + 9) % 9;
    }

    glm::vec3 Player::position() const {
        return m_position;
    }

    glm::vec3 Player::width() const {
        return playerWidth;
    }

    glm::vec3 Player::cameraOrientation() const {
        return m_cameraOrientation;
    }

    glm::vec3 Player::upVector() const {
        return m_up;
    }

    std::optional<Physics::RaycastHit> Player::raycastHit() const {
        return m_raycastHit;
    }

    void Player::setActiveBlock(int newActiveBlock) {
        m_activeBlock = newActiveBlock;
    }

    void Player::toggleFly() {
        m_IsFlying = !m_IsFlying;
        m_velocity.y = 0.0f;
    }

    void Player::OnWindowActive() {
        glfwGetCursorPos(Core::Application::Get().GetWindow()->GetHandle(), &lastX, &lastY);
    }

    void Player::OnImGuiRender() {
        ImGui::SliderFloat3("player position", &m_position.x, -960.0f, 960.0f);
        ImGui::SliderFloat("speed", &m_speed, 0.0f, 50.0f);
        ImGui::SliderFloat("jump strength", &m_jumpStrength, 0.0f, 50.0f);
        if (ImGui::BeginCombo("gamemode", magic_enum::enum_name(m_gameMode).data())) {
            for (const auto mode: magic_enum::enum_values<GameModes>()) {
                const bool isSelected = (m_gameMode == mode);
                auto modeName = magic_enum::enum_name(mode);

                if (ImGui::Selectable(modeName.data(), isSelected)) {
                    m_gameMode = mode;
                }
                if (isSelected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        if (ImGui::BeginCombo("item", magic_enum::enum_name(blocksEq[m_activeBlock]).data())) {
            for (const auto type: magic_enum::enum_values<Block::Type>()) {
                const bool isSelected = blocksEq[m_activeBlock] == type;
                const auto typeName = magic_enum::enum_name(type);

                if (ImGui::Selectable(typeName.data(), isSelected)) {
                    blocksEq[m_activeBlock] = type;
                }
                if (isSelected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

    }
}
