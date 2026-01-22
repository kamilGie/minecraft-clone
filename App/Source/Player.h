#pragma once
#include <array>
#include <optional>

#include <vector>
#include "GameDefines.h"
#include "World.h"
#include "Core/InputEvents.h"
#include "glm/vec3.hpp"

namespace Mc {
    namespace Block {
        enum class Type;
    }

    enum class GameModes {
        survival,
        creative,
        spectator,
        COUNT,
    };


    class PointedBlock {
    public:
        PointedBlock();

        // void update(glm::vec3 vec);

        glm::vec3 m_position{0.f, 0.0f, 0.f};
        std::shared_ptr<VertexArray> vao;
        std::shared_ptr<VertexBuffer> vb;
        std::shared_ptr<indexBuffer> ib;
    };

    class Player {
    public:
        Player();
        void update(float deltatime, World &world);

        void scrol(double get_y_offset);

        glm::vec3 position() const;

        glm::vec3 width() const;

        glm::vec3 cameraOrientation() const;

        glm::vec3 upVector() const;

        void setActiveBlock(int i);

        void togleFly();

        void OnImGuiRender();

        void OnWindowActive();

    private:
        std::vector<ChunkPos> ChunkPosToReload(glm::vec3 vec);

        glm::ivec3 getNeighbourPos(const glm::vec3 &hitPos, const glm::vec3 &rayDir);

        float yaw = -90.0f;
        float pitch = 0.0f;
        float m_creativeSensitivity = 0.1f;

        double lastX = WINDOW_WIDTH / 2;
        double lastY = WINDOW_HEIGHT / 2;


        glm::vec3 m_position{0.f, 200.f, 0.f};
        glm::vec3 m_velocity{0.f, 0.0f, 0.f};
        bool isOnGround{false};

        glm::vec3 m_cameraOrientation{0.f, 0.f, 1.f};
        const glm::vec3 m_up{0.f, 1.0f, 0.f};
        glm::vec3 playerWidth{0.f, 1.8f, 0.f};
        float m_speed{5};

        float m_brakingBlookCooldown = 0.0f;
        float m_brakingBlookTime = 0.250f;
        float sensitivity = 100.0f;

        float m_placingBlookCooldown = 0.0f;
        float m_placingBlookTime = 0.150f;

        bool m_IsFlying = false;
        float spaceReleased = 0.0f;
        float m_LastSpaceTime = 0.0f;
        bool space = false;

        std::array<Block::Type, 9> blocksEq;
        int m_activeBlock = 0;
        float lastClickTime = 0.0f;

        float m_gravity = 40.0f;
        float m_jumpStrength = 11.3f;
        GameModes m_gameMode ;
        std::optional<glm::vec3> pointedBlockPos;
        PointedBlock pointedBlock;

        bool firstClick = true;
        float m_lastStepSoundPlayed = 0;
        float m_stepDistanceCounter = 0.f;
    };
}
