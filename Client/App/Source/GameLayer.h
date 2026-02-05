#pragma once

#include <thread>

#include "GameServer.h"
#include "Core/Layer.h"
#include "Player.h"
#include "ViewFrustum.h"
#include "Core/Renderer/Shader.h"
#include "Core/Renderer/Texture.h"
#include "World.h"
#include "Common/Network/NetworkChannel.h"
#include "Common/Network/NetworkTypes.h"
#include "Core/InputEvents.h"

#include "Core/Renderer/Primitives/SelectionBoxMesh.h"
#include "glm/vec3.hpp"

class ChunkVertexArray;

namespace Mc {
    class GameLayer : public Core::Layer {
    public:
        GameLayer();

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
        AsyncQueue<Packet> m_toServerQueue;
        AsyncQueue<Packet> m_toClientQueue;
        std::unique_ptr<Server::GameServer> m_gameServer;
        std::unique_ptr<LocalNetworkChannel> m_networkChannel;
        std::vector<Packet> m_packets;


        void OnImGuiRender() override;

        bool m_windowActive{false};

        float spaceReleased = 0.0f;
        float m_LastSpaceTime = 0.0f;

        boost::unordered_flat_map<ChunkPos, std::unique_ptr<ChunkVertexArray> > m_chunksVao;

        ViewFrustum m_viewFrustum;
        Core::SelectionBoxMesh m_selectionBox;
        World m_world;
        Shader shader;
        Shader shaderOutline;
        Player m_player;
        Texture texture{RESOURCES_PATH "textureAtlas.png"};
    };
}
