#include "GameLayer.h"
#define GLM_ENABLE_EXPERIMENTAL
#include <filesystem>
#include "imgui.h"
#include "GameDefines.h"

#include "Common/Utils/PositionTo.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/vector_angle.hpp>

#include "raudio.h"
#include "ServerSpecification.h"
#include "StartServer.h"
#include "Common/Log/Log.h"
#include "Core/Application.h"
#include "Core/InputEvents.h"
#include "Core/Renderer/ChunkVertexArray.h"
#include "NetworkClientWorldListener.h"

namespace Mc {
    GameLayer::GameLayer() {
        InitAudioDevice();
        if (enet_initialize()) {
            LOG_ERROR("Failed to initialize");
            exit(EXIT_FAILURE);
        }

        auto serverSpec = std::make_unique<Server::LocalServerSpecification>();
        serverSpec->seed = 2;
        m_networkChannel = serverSpec->CreateClientChannel();
        m_world.AddListener<NetworkClientWorldListener>(m_networkChannel.get());
        m_serverThread = std::jthread([spec = std::move(serverSpec)](std::stop_token st) mutable {
            StartServer(std::move(spec), st);
        });

        shaderOutline.loadShaderProgramFromFile(SHADERS_PATH "outline.vert", SHADERS_PATH"outline.frag");

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        shader.loadShaderProgramFromFile(SHADERS_PATH "myshader.vert", SHADERS_PATH"myshader.frag");
        shader.Bind();
        texture.Bind();
        shader.SetUniformLocationi("u_texture", 0);
        m_host = enet_host_create(NULL, 1, 2, 0, 0);
        if (!m_host) {
            LOG_ERROR("Nie udało się zainicjować hosta klienta");
            return;
        }

        enet_address_set_host(&m_address, "127.0.0.1");
        m_address.port = 6767;

        ENetPeer *peer = enet_host_connect(m_host, &m_address, 2, 0);
        if (peer == nullptr) {
            LOG_ERROR("Brak wolnych slotów na połączenie");
            return;
        }

        LOG_INFO("Czekam na serwer...");

        bool connected = false;
        while (!connected) {
            if (enet_host_service(m_host, &m_event, 500) > 0) {
                if (m_event.type == ENET_EVENT_TYPE_CONNECT) {
                    LOG_INFO("Sukces! Połączono z serwerem.");
                    connected = true;
                } else if (m_event.type == ENET_EVENT_TYPE_DISCONNECT) {
                    LOG_ERROR("Serwer odrzucił połączenie. Próbuję ponowić...");
                    peer = enet_host_connect(m_host, &m_address, 2, 0);
                }
            } else {
                LOG_INFO("Wciąż czekam...");
            }
        }
    }

    void GameLayer::OnUpdate(float deltaTime) {
        if (m_windowActive) {
            m_player.Update(deltaTime, m_world);
        }
        m_networkChannel->ReceivePackets(m_packets);
        for (auto &packet: m_packets) {
            LOG_INFO("client: recived packet ");
            if (auto chunkData = std::get_if<ChunkData>(&packet)) {
                m_world.chunksData()[chunkData->pos] = std::make_shared<ChunkData>(*chunkData);
            } else if (auto blockChage = std::get_if<BlockChange>(&packet)) {
                m_world.SetBlockType(blockChage->pos, blockChage->newType);
            }
        }
        m_networkChannel->SendPacket(Network::Player{m_player.position()});

        m_world.Update(deltaTime, m_player.position());
    }

    bool GameLayer::OnMouseScrolledEvent(const Core::MouseScrolledEvent &e) {
        m_player.scroll(e.GetYOffset());
        return false;
    }


    std::vector<ChunkPos> GameLayer::ChunkPosToReload(glm::vec3 vec) {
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

    glm::ivec3 GameLayer::getNeighbourPos(const glm::vec3 &hitPos, const glm::vec3 &rayDir) {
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


    void GameLayer::OnRender() {
        glClearColor(0.53f, 0.81f, 0.92f, 1.0f); // sky blue
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glm::mat4 view = glm::lookAt(
            m_player.position() + m_player.width(),
            m_player.position() + m_player.width() + m_player.cameraOrientation(),
            m_player.upVector()
        );

        glm::mat4 proj = glm::perspective(
            glm::radians(55.0f),
            static_cast<float>(WINDOW_WIDTH) / WINDOW_HEIGHT,
            0.01f,
            960.0f
        );
        m_viewFrustum.Update(proj * view);

        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3{0, 0, 0});
        glm::mat4 mvp = proj * view * model;
        shader.Bind();
        texture.Bind();
        shader.SetUniformLocationMat4("u_MVP", mvp);
        for (const auto &meshResult: m_world.SyncAndGetReadyMeshes()) {
            auto [it, inserted] = m_chunksVao.try_emplace(meshResult->pos, nullptr);
            if (inserted) it->second = std::make_unique<ChunkVertexArray>();
            it->second->UpdateMesh(meshResult->vertices, meshResult->indices);
        }

        for (const auto chunkPos: m_world.GetChunksToDraw()) {
            glm::vec3 minBound(chunkPos.x * CHUNK_WIDTH, 0, chunkPos.z * CHUNK_WIDTH);
            glm::vec3 maxBound(minBound.x + CHUNK_WIDTH, CHUNK_HEIGHT, minBound.z + CHUNK_WIDTH);
            if (!m_viewFrustum.IsBoxVisible(minBound, maxBound)) continue;
            if (auto it = m_chunksVao.find(chunkPos); it != m_chunksVao.end()) {
                if (auto &vao = it->second; vao->GetIndexBuffer().GetCount() > 0) {
                    vao->Bind();
                    glDrawElements(GL_TRIANGLES, vao->GetIndexBuffer().GetCount(), GL_UNSIGNED_INT, nullptr);
                }
            }
        }

        if (m_player.raycastHit()) {
            shaderOutline.Bind();
            glm::mat4 modelOutline = glm::translate(glm::mat4(1.0f),
                                                    static_cast<glm::vec3>(m_player.raycastHit().value().blockPos));
            model = glm::scale(modelOutline, glm::vec3(1.002f));
            glm::mat4 mvp2 = proj * view * model;
            shaderOutline.SetUniformLocationMat4("u_MVP", mvp2);
            m_selectionBox.Bind();
            glDrawElements(GL_LINES, m_selectionBox.GetCount() * sizeof(unsigned), GL_UNSIGNED_INT, nullptr);
        }
    }

    void GameLayer::OnEvent(Core::Event &event) {
        Core::EventDispatcher dispatcher(event);
        dispatcher.Dispatch<Core::MouseMovedEvent>([this](Core::MouseMovedEvent &e) { return OnMouseMovedEvent(e); });
        dispatcher.Dispatch<Core::KeyPressedEvent>([this](Core::KeyPressedEvent &e) { return OnKeyPressedEvent(e); });
        dispatcher.Dispatch<Core::MouseScrolledEvent>([this](Core::MouseScrolledEvent &e) {
            return OnMouseScrolledEvent(e);
        });
        dispatcher.Dispatch<Core::MouseButtonPressedEvent>([this](Core::MouseButtonPressedEvent &e) {
            return OnMouseButtonPressedEvent(e);
        });
    }

    bool GameLayer::OnMouseMovedEvent(Core::MouseMovedEvent &event) {
        return false;
    }

    bool GameLayer::OnMouseButtonPressedEvent(Core::MouseButtonPressedEvent &event) {
        if (event.GetMouseButton() == GLFW_MOUSE_BUTTON_LEFT) {
            if (!m_windowActive) {
                m_player.OnWindowActive();
                m_windowActive = true;
                glfwSetInputMode(Core::Application::Get().GetWindow()->GetHandle(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                return true;
            }
        }
        return false;
    }

    bool GameLayer::OnKeyPressedEvent(Core::KeyPressedEvent &event) {
        if (event.GetKeyCode() == GLFW_KEY_ESCAPE && m_windowActive) {
            m_windowActive = false;
            glfwSetInputMode(Core::Application::Get().GetWindow()->GetHandle(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            return true;
        }
        if (event.GetKeyCode() >= GLFW_KEY_1 && event.GetKeyCode() <= GLFW_KEY_9) {
            m_player.setActiveBlock(event.GetKeyCode() - GLFW_KEY_1);
            return true;
        }

        if (event.GetKeyCode() == GLFW_KEY_SPACE && !event.IsRepeat()) {
            const float currentTime = static_cast<float>(glfwGetTime());
            if (const float timeDiff = currentTime - m_LastSpaceTime; timeDiff < 0.25f) {
                m_player.toggleFly();
                m_LastSpaceTime = 0.0f;
            } else {
                m_LastSpaceTime = currentTime;
            }
            return false;
        }


        return false;
    }

    void GameLayer::OnImGuiRender() {
        ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
        m_player.OnImGuiRender();
        m_world.OnImGuiRender();
    }
}
