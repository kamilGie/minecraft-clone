#include "GameLayer.h"
#define GLM_ENABLE_EXPERIMENTAL
#include <filesystem>
#include "imgui.h"
#include "GameDefines.h"

#include "Utils/PositionTo.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/vector_angle.hpp>

#include "Core/Application.h"
#include "Core/InputEvents.h"
#include "Core/Renderer/ChunkVertexArray.h"

namespace Mc {
    std::vector<float> verticesCloud = {
        1, 0, 0, 1, 1,
        0, 0, 0, 0, 1,
        0, 0, 1, 0, 0,
        1, 0, 1, 1, 0
    };


    std::vector<unsigned int> indicesClouds = {
        0, 2, 1, 0, 3, 2
    };


    Clouds::Clouds() {
        VertexBufferLayout layout;
        layout.Push<float>(3);
        layout.Push<float>(2);
        vao = std::make_unique<VertexArray>();
        vb = std::make_unique<VertexBuffer>(verticesCloud.size());
        ib = std::make_unique<IndexBuffer>(indicesClouds.data(), 6);
        vb->subData(verticesCloud.data(), 0, verticesCloud.size());
        vao->addLayout(*vb, layout);
    }

    GameLayer::GameLayer() {
        InitAudioDevice();

        shaderOutline.loadShaderProgramFromFile(SHADERS_PATH "outline.vert", SHADERS_PATH"outline.frag");

        shaderClouds.loadShaderProgramFromFile(SHADERS_PATH "clouds.vert", SHADERS_PATH"clouds.frag");
        shaderClouds.Bind();
        textureClouds.Bind(1);
        shaderClouds.SetUniformLocationi("u_texture", 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        shader.loadShaderProgramFromFile(SHADERS_PATH "myshader.vert", SHADERS_PATH"myshader.frag");
        shader.Bind();
        texture.Bind();
        shader.SetUniformLocationi("u_texture", 0);

        UpdateChunkWorker = std::thread([&] {
            while (running) {
                m_world.updateChunks();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });

        renderChunkWorker = std::thread([&] {
            while (running) {
                m_world.ChunkGeneratingAndRendering();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });
    }

    GameLayer::~GameLayer() {
        running = false;
        if (renderChunkWorker.joinable())
            renderChunkWorker.join();

        updateRunning = false;
        if (UpdateChunkWorker.joinable())
            UpdateChunkWorker.join();
    }

    void GameLayer::OnUpdate(float deltaTime) {
        if (m_windowActive) {
            m_player.update(deltaTime, m_world);
        }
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
            glm::radians(55.0f), // kąt widzenia
            static_cast<float>(WINDOW_WIDTH) / WINDOW_HEIGHT, // aspect ratio
            0.01f, // near plane
            960.0f // far plane
        );

        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3{0, 0, 0});
        glm::mat4 mvp = proj * view * model;
        shader.Bind();
        texture.Bind();
        shader.SetUniformLocationMat4("u_MVP", mvp);

        m_world.renderChunks(m_player.position());
        for (const auto &chunksToRender: m_world.ChunksToDraw()) {
            if (chunksToRender->state == static_cast<int>(chunkState::toBind)) {
                m_chunksVao.emplace(chunksToRender->m_pos, std::make_unique<ChunkVertexArray>());
                m_chunksVao.at(chunksToRender->m_pos)->UpdateMesh(chunksToRender->trangles, chunksToRender->indices);
                chunksToRender->state = static_cast<int>(chunkState::toDraw);
            }
            if (chunksToRender->state == static_cast<int>(chunkState::toDraw) || chunksToRender->state == static_cast<
                    int>(chunkState::toUpdate)) {
                shader.Bind();
                m_chunksVao.at(chunksToRender->m_pos)->Bind();
                glDrawElements(GL_TRIANGLES, m_chunksVao.at(chunksToRender->m_pos)->GetIndexBuffer().GetCount(), GL_UNSIGNED_INT, nullptr);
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


        glm::mat4 modelClouds = glm::translate(glm::mat4(1.0f),
                                               glm::vec3(m_player.position().x - 1000.0f, ChunkSizeY,
                                                         m_player.position().z - 1000.0f));
        modelClouds = glm::scale(modelClouds, glm::vec3(2000.0f, 1.0f, 2000.0f));

        glm::mat4 mvpClouds = proj * view * modelClouds;

        shaderClouds.Bind();

        shaderClouds.SetUniformLocationMat4("u_MVP", mvpClouds);
        shaderClouds.SetUniformLocation("u_Time", Core::Application::Get().GetTime());

        const glm::vec3 pos = m_player.position();
        shaderClouds.SetUniformLocationFloat3("u_Offset", pos.x, pos.y, pos.z);

        clouds.vao->Bind();
        clouds.ib->Bind();
        glDrawElements(GL_TRIANGLES, clouds.ib->GetCount(), GL_UNSIGNED_INT, nullptr);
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
        m_player.OnImGuiRender();
        ImGui::SliderInt("render distance", &m_world.m_renderDistance, 1, 64);
    }
}
