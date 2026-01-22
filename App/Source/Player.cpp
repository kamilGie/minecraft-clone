//
// Created by kgieras on 22.01.2026.
//

#include "Player.h"

#include <iostream>

#include "imgui.h"
#include "World.h"
#include "Type.h"
#include "Core/Application.h"
#include "Utils/PositionTo.h"

namespace Mc {
    std::vector vertices = {
        0.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 1.0f,
        0.0f, 1.0f, 1.0f
    };
    std::vector<unsigned int> indices = {
        0, 1, // Tył
        1, 2, // Prawa
        2, 3, // Przód
        3, 0, // Lewa

        4, 5, // Tył
        5, 6, // Prawa
        6, 7, // Przód
        7, 4, // Lewa

        0, 4, // Lewy-Tył
        1, 5, // Prawy-Tył
        2, 6, // Prawy-Przód
        3, 7 // Lewy-Przód
    };


    std::vector<ChunkPos> Player::ChunkPosToReload(glm::vec3 vec) {
        ChunkPos mainChunkPos = PositionToChunkPos(vec);
        std::vector result{mainChunkPos};
        glm::vec3 values = glm::floor(vec);

        if (static_cast<int>(values.x) % CHUNK_WIDTH == 0) {
            result.emplace_back(ChunkPos{mainChunkPos.x - 1, mainChunkPos.z});
        } else if (static_cast<unsigned>(values.x) % CHUNK_WIDTH == CHUNK_WIDTH - 1) {
            result.emplace_back(ChunkPos{mainChunkPos.x + 1, mainChunkPos.z});
        }

        if (static_cast<int>(values.z) % CHUNK_WIDTH == 0) {
            result.emplace_back(ChunkPos{mainChunkPos.x, mainChunkPos.z - 1});
        } else if (static_cast<unsigned>(values.z) % CHUNK_WIDTH == CHUNK_WIDTH - 1) {
            result.emplace_back(ChunkPos{mainChunkPos.x, mainChunkPos.z + 1});
        }

        return result;
    }


    glm::ivec3 Player::getNeighbourPos(const glm::vec3 &hitPos, const glm::vec3 &rayDir) {
        glm::ivec3 block = glm::floor(hitPos);

        // pozycja lokalna w bloku [0..1)
        glm::vec3 local = hitPos - glm::vec3(block);

        // dystans do każdej ściany
        float dx = std::min(local.x, 1.0f - local.x);
        float dy = std::min(local.y, 1.0f - local.y);
        float dz = std::min(local.z, 1.0f - local.z);

        // wybieramy oś najbardziej "uderzoną"
        if (dx < dy && dx < dz) {
            return block + glm::ivec3(rayDir.x > 0 ? -1 : 1, 0, 0);
        }
        if (dy < dx && dy < dz) {
            return block + glm::ivec3(0, rayDir.y > 0 ? -1 : 1, 0);
        }
        return block + glm::ivec3(0, 0, rayDir.z > 0 ? -1 : 1);
    }


    PointedBlock::PointedBlock() {
        VertexBufferLayout layout;
        layout.push<float>(3);

        vao = std::make_unique<VertexArray>();
        vb = std::make_unique<VertexBuffer>(vertices.size());
        ib = std::make_unique<indexBuffer>(Block::Face::indices.data(), Block::Face::indices.size());
        vb->subData(vertices.data(), 0, vertices.size());
        vao->addLayout(*vb, layout);
    }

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
                            if (*b != Mc::Block::Type::AIR) return true;
                        }
                    }
                }
            }
            return false;
        };


        const float playerHalfWidth = 0.1f;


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


        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE) {
            space = false;
        }

        glm::vec3 pos = m_position;
        if (aabbIntersectsBlock(pos, playerHalfWidth, playerHeight) || pos.y < 0) {
            m_position.y++;
            std::cout << "erorr  bad position\n";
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

        constexpr int range = 10;
        glm::vec3 rayPos = m_position + playerWidth;
        glm::vec3 dir = glm::normalize(m_cameraOrientation);
        pointedBlockPos = std::nullopt;
        float step = 0.1f;
        for (float t = 0; t < range; t += step) {
            glm::ivec3 blockPos = glm::floor(rayPos + dir * t);
            if (auto block = world.blockAt(blockPos)) {
                if (*block != Block::Type::AIR) {
                    pointedBlockPos = blockPos;
                    break;
                }
            }
        }


        if (m_brakingBlookCooldown == 0 && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            constexpr int range = 10;
            glm::vec3 rayPos = m_position + playerWidth;
            glm::vec3 dir = glm::normalize(m_cameraOrientation);
            float step = 0.1f;
            for (float t = 0; t < range; t += step) {
                glm::ivec3 blockPos = glm::floor(rayPos + dir * t);
                if (auto block = world.blockAt(blockPos)) {
                    if (*block != Block::Type::AIR) {
                        // soundManager.play(Block::BlockBreakSound.at(*block));
                        *block = Block::Type::AIR;
                        for (const auto &chunkPos: ChunkPosToReload(blockPos)) {
                            world.getChunk(chunkPos)->state = static_cast<int>(chunkState::toUpdate);
                        }
                        m_brakingBlookCooldown = m_brakingBlookTime;
                        break;
                    }
                }
            }
        } else if (m_brakingBlookCooldown > 0) {
            m_brakingBlookCooldown -= deltaTime;
            if (m_brakingBlookCooldown <= 0) {
                m_brakingBlookCooldown = 0.0f;
            }
        }


        if (m_brakingBlookCooldown == 0 && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            constexpr int range = 10;
            glm::vec3 rayPos = m_position + playerWidth;
            glm::vec3 dir = glm::normalize(m_cameraOrientation);
            float step = 0.1f;
            for (float t = 0; t < range; t += step) {
                glm::ivec3 blockPos = glm::floor(rayPos + dir * t);
                if (auto block = world.blockAt(blockPos)) {
                    if (*block != Block::Type::AIR) {
                        // soundManager.play(Block::BlockBreakSound.at(*block));
                        *block = Block::Type::AIR;
                        for (const auto &chunkPos: ChunkPosToReload(blockPos)) {
                            world.getChunk(chunkPos)->state = static_cast<int>(chunkState::toUpdate);
                        }
                        m_brakingBlookCooldown = m_brakingBlookTime;
                        break;
                    }
                }
            }
        } else if (m_brakingBlookCooldown > 0) {
            m_brakingBlookCooldown -= deltaTime;
            if (m_brakingBlookCooldown <= 0) {
                m_brakingBlookCooldown = 0.0f;
            }
        }


        auto abbIntersectsBlockPos = [&](
            const glm::vec3 &playerPos,
            float halfWidth,
            float height,
            const glm::ivec3 &blockPos
        )-> bool {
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

        if (m_placingBlookCooldown <= 0.0f && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
            constexpr int range = 10;
            glm::vec3 rayPos = m_position + playerWidth;
            glm::vec3 dir = glm::normalize(m_cameraOrientation);
            float step = 0.01f;
            for (float t = 0; t < range; t += step) {
                glm::vec3 blockPos = glm::vec3(rayPos + dir * t);
                if (auto block = world.blockAt(glm::floor(blockPos))) {
                    if (*block != Block::Type::AIR) {
                        m_placingBlookCooldown = m_placingBlookTime;
                        glm::ivec3 neighbourBlockPos = getNeighbourPos(blockPos, dir);
                        if (abbIntersectsBlockPos(m_position, playerHalfWidth, playerHeight, neighbourBlockPos)) {
                            std::cout << "block intersects" << std::endl;
                            break;
                        }
                        if (neighbourBlockPos.y == ChunkSizeY - 1) {
                            std::cout << "reach height limit" << std::endl;
                            break;
                        }
                        Block::Type *neighbourBlock = world.blockAt(neighbourBlockPos);
                        if (*neighbourBlock != Block::Type::AIR) {
                            std::cout << "bad placing block math" << std::endl;
                            break;
                        }
                        *neighbourBlock = blocksEq[m_activeBlock];
                        // soundManager.play(Block::BlockPlaceSound.at(blocksEq[activeBlock]));
                        for (const auto &chunkPos: ChunkPosToReload(neighbourBlockPos)) {
                            world.getChunk(chunkPos)->state = static_cast<int>(chunkState::toUpdate);
                        }
                        break;
                    }
                }
            }
        } else if (m_placingBlookCooldown > 0) {
            m_placingBlookCooldown -= deltaTime;
            if (m_placingBlookCooldown <= 0) {
                m_placingBlookCooldown = 0.0f;
            }
        }
    }

    void Player::scrol(double y_offset) {
        m_activeBlock -= y_offset;
        m_activeBlock = (m_activeBlock + 9) % 9;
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

    void Player::setActiveBlock(int newActiveBlock) {
        m_activeBlock = newActiveBlock;
    }

    void Player::togleFly() {
        m_IsFlying = !m_IsFlying;
        m_velocity.y = 0.0f;
    }

    void Player::OnImGuiRender() {
        ImGui::SliderFloat3("player position", &m_position.x, -960.0f, 960.0f);
        ImGui::SliderFloat("speed", &m_speed, 0.0f, 50.0f);
        ImGui::SliderFloat("jump strength", &m_jumpStrength, 0.0f, 50.0f);
        for (int i = 0; i < static_cast<int>(GameModes::COUNT); ++i) {
            ImGui::RadioButton(("gamemode " + std::to_string(i)).c_str(), reinterpret_cast<int *>(&m_gameMode), i);
        }
    }

    void Player::OnWindowActive() {
        glfwGetCursorPos(Core::Application::Get().GetWindow()->GetHandle(), &lastX, &lastY);
    }
}
