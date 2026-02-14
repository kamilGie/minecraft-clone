#pragma once

#include <thread>

#include "Core/Layer.h"
#include "Player.h"
#include "ViewFrustum.h"
#include "Core/Renderer/Shader.h"
#include "Core/Renderer/Texture.h"
#include "ClientWorld.h"
#include "Common/Network/NetworkChannel.h"
#include "Common/Network/NetworkTypes.h"
#include "Core/InputEvents.h"
#include <enet.h>

#include "Core/Renderer/Primitives/SelectionBoxMesh.h"
#include "glm/vec3.hpp"
#include "Core/Renderer/ChunkVertexArray.h"

namespace Mc {
    enum class SessionType : uint8_t {
        Singleplayer,
        Multiplayer,
    };
    struct GameSpecification {
        SessionType sessionType;
    };

    class GameLayer : public Core::Layer {
    public:
        explicit GameLayer(GameSpecification spec);
        ~GameLayer() override;

        void OnUpdate(float deltaTime) override;

        bool OnMouseScrolledEvent(const Core::MouseScrolledEvent &mouse_scrolled_event);

        static std::vector<ChunkPos> ChunkPosToReload(glm::vec3 vec);

        glm::ivec3 getNeighbourPos(const glm::vec3 &blockPos, const glm::vec3 &reyPos);

        void OnRender() override;

        void OnEvent(Core::Event &event) override;

        bool OnMouseMovedEvent(Core::MouseMovedEvent &event);

        bool OnMouseButtonPressedEvent(Core::MouseButtonPressedEvent &event);

        bool OnKeyPressedEvent(Core::KeyPressedEvent &event);


        std::jthread m_serverThread;

        std::unique_ptr<Network::NetworkChannel> m_networkChannel;


        void OnImGuiRender() override;

        bool m_windowActive{false};

        float m_LastSpaceTime = 0.0f;

        boost::unordered_flat_map<ChunkPos, std::unique_ptr<ChunkVertexArray> > m_chunksVao;

        ViewFrustum m_viewFrustum{};
        Core::SelectionBoxMesh m_selectionBox;
        ClientWorld m_world;
        Shader shader;
        Shader shaderOutline;
        Player m_player;
        float m_packetTimer = 0.0f;
        std::vector<Network::Packet> m_packets;

        Texture texture{RESOURCES_PATH "textureAtlas.png"};
    };
}
