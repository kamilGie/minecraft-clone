#pragma once

#include <optional>

#include "Core/Layer.h"
#include "GameDefines.h"
#include "Core/Renderer/Shader.h"
#include "SoundManager.h"
#include "Core/Renderer/Texture.h"
#include "world.h"
#include "Core/InputEvents.h"

#include "Core/Renderer/indexBuffer.h"
#include "Core/Renderer/VertexArray.h"
#include "glm/vec3.hpp"

namespace Mc {
    class PointedBlock {
    public:
        PointedBlock();

        void update(glm::vec3 vec);

        glm::vec3 m_position{0.f, 0.0f, 0.f};
        std::shared_ptr<VertexArray> vao;
        std::shared_ptr<VertexBuffer> vb;
        std::shared_ptr<indexBuffer> ib;
    };

    class Clouds {
    public:
        Clouds();

        glm::vec3 m_position{0.f, 0.0f, 0.f};
        std::shared_ptr<VertexArray> vao;
        std::shared_ptr<VertexBuffer> vb;
        std::shared_ptr<indexBuffer> ib;
    };


    enum class GameModes {
        survival,
        creative,
        spectator,
        COUNT,
    };

    class old3d : public Core::Layer {
    public:
        old3d();

        ~old3d() override;

        void OnUpdate(float deltaTime) override;

        static std::vector<ChunkPos> ChunkPosToReload(glm::vec3 vec);

        glm::ivec3 getNeighbourPos(const glm::vec3 &blockPos, const glm::vec3 &reyPos);

        void OnRender() override;
        void OnEvent(Core::Event &event) override;

        void OnEventSurvival(Core::Event &event);
        void OnEventSpectator(Core::Event &event);
        void OnEventCreative(Core::Event &event);
        bool OnMouseMovedEvent(Core::MouseMovedEvent &event);

        bool OnMouseButtonPressedEvent(Core::MouseButtonPressedEvent &event);

        bool OnKeyPressedEvent(Core::KeyPressedEvent &event);


        void OnImGuiRender() override;

        float yaw = -90.0f;
        float pitch = 0.0f;
        float m_creativeSensitivity = 0.1f;

        double lastX = WINDOW_WIDTH / 2;
        double lastY = WINDOW_HEIGHT / 2;


        glm::vec3 m_position{0.f, WORLD_TERAIN_Y + 2, 0.f};
        glm::vec3 m_velocity{0.f, 0.0f, 0.f};
        bool isOnGround{false};

        glm::vec3 m_cameraOrientation{0.f, 0.f, 1.f};
        glm::vec3 m_up{0.f, 1.0f, 0.f};
        glm::vec3 playerWidth{0.f, 1.8f, 0.f};
        float m_speed{5};
        bool m_windowActive{false};

        float m_brakingBlookCooldown = 0.0f;
        float m_brakingBlookTime = 0.250f;
        float sensitivity = 100.0f;
        SoundManager soundManager;

        float m_placingBlookCooldown = 0.0f;
        float m_placingBlookTime = 0.150f;

        bool flying = false;
        float spaceReleased = 0.0f;
        float lastSpace = 0.0f;
        bool space = false;

        std::array<Block::Type, 9> blocksEq;
        int activeBlock = 0;
        float lastClickTime = 0.0f;

        Clouds clouds;

        float m_gravity = 40.0f;
        float m_jumpStrength = 11.3f;
        GameModes m_gameMode = GameModes::creative;
        std::thread renderChunkWorker;
        std::atomic_bool running = true;
        std::optional<glm::vec3> pointedBlockPos;
        PointedBlock pointedBlock;

        std::thread UpdateChunkWorker;
        std::atomic_bool updateRunning = true;
        World m_world;
        Shader shader;
        Shader shaderOutline;
        Shader shaderClouds;
        Texture texture{RESOURCES_PATH "textureAtlas.png"};
        Texture textureClouds{RESOURCES_PATH "minecraft/assets/minecraft/textures/environment/clouds.png"};
        bool firstClick = true;
        float m_lastStepSoundPlayed = 0;
        float m_stepDistanceCounter = 0.f;
    };
}
