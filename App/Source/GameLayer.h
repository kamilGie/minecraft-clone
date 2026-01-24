#pragma once

#include "Core/Layer.h"
#include "Player.h"
#include "Core/Renderer/Shader.h"
#include "Core/Renderer/Texture.h"
#include "World.h"
#include "Core/InputEvents.h"

#include "Core/Renderer/IndexBuffer.h"
#include "Core/Renderer/VertexArray.h"
#include "Core/Renderer/Primitives/SelectionBoxMesh.h"
#include "glm/vec3.hpp"

class ChunkVertexArray;

namespace Mc {

    class Clouds {
    public:
        Clouds();

        glm::vec3 m_position{0.f, 0.0f, 0.f};
        std::shared_ptr<VertexArray> vao;
        std::shared_ptr<VertexBuffer> vb;
        std::shared_ptr<IndexBuffer> ib;
    };

    class GameLayer : public Core::Layer {
    public:
        GameLayer();

        ~GameLayer() override;


        void OnUpdate(float deltaTime) override;

        bool OnMouseScrolledEvent(const Core::MouseScrolledEvent & mouse_scrolled_event);

        static std::vector<ChunkPos> ChunkPosToReload(glm::vec3 vec);

        glm::ivec3 getNeighbourPos(const glm::vec3 &blockPos, const glm::vec3 &reyPos);

        void OnRender() override;
        void OnEvent(Core::Event &event) override;

        bool OnMouseMovedEvent(Core::MouseMovedEvent &event);

        bool OnMouseButtonPressedEvent(Core::MouseButtonPressedEvent &event);

        bool OnKeyPressedEvent(Core::KeyPressedEvent &event);


        void OnImGuiRender() override;

        bool m_windowActive{false};

        float spaceReleased = 0.0f;
        float m_LastSpaceTime = 0.0f;

        std::unordered_map<ChunkPos,std::unique_ptr<ChunkVertexArray>,ChunkPosHash> m_chunksVao;

        Clouds clouds;

        std::thread renderChunkWorker;
        std::atomic_bool running = true;

        Core::SelectionBoxMesh m_selectionBox;
        std::thread UpdateChunkWorker;
        std::atomic_bool updateRunning = true;
        World m_world;
        Shader shader;
        Shader shaderOutline;
        Player m_player;
        Shader shaderClouds;
        Texture texture{RESOURCES_PATH "textureAtlas.png"};
        Texture textureClouds{RESOURCES_PATH "minecraft/assets/minecraft/textures/environment/clouds.png"};
    };
}
