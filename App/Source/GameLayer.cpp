#include "GameLayer.h"
#define GLM_ENABLE_EXPERIMENTAL
#include <filesystem>
#include <iostream>
#include <ostream>
#include "imgui.h"
#include "GameDefines.h"

#include "Utils/PositionTo.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/vector_angle.hpp>

#include "Core/Application.h"
#include "Core/InputEvents.h"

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

    std::vector<float> verticesCloud = {
        1, 0, 0, 1, 1,
        0, 0, 0, 0, 1,
        0, 0, 1, 0, 0,
        1, 0, 1, 1, 0
    };


    std::vector<unsigned int> indicesClouds = {
        0, 2, 1, 0, 3, 2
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

    PointedBlock::PointedBlock() {
        VertexBufferLayout layout;
        layout.push<float>(3);

        vao = std::make_unique<VertexArray>();
        vb = std::make_unique<VertexBuffer>(vertices.size());
        ib = std::make_unique<indexBuffer>(indices.data(), indices.size());
        vb->subData(vertices.data(), 0, vertices.size());
        vao->addLayout(*vb, layout);
    }

    Clouds::Clouds() {
        VertexBufferLayout layout;
        layout.push<float>(3);
        layout.push<float>(2);
        vao = std::make_unique<VertexArray>();
        vb = std::make_unique<VertexBuffer>(verticesCloud.size());
        ib = std::make_unique<indexBuffer>(indicesClouds.data(), 6);
        vb->subData(verticesCloud.data(), 0, verticesCloud.size());
        vao->addLayout(*vb, layout);
    }

    old3d::old3d() {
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

        blocksEq = {
            Block::Type::GRASS,
            Block::Type::DIRT,
            Block::Type::STONE,
            Block::Type::SAND,
            Block::Type::DIAMOND_ORE,
            Block::Type::OAK_LOG,
            Block::Type::OAK_LEAVES,
            Block::Type::GLASS,
            Block::Type::PINK_WOOL,
        };
    }

    old3d::~old3d() {
        running = false;
        if (renderChunkWorker.joinable())
            renderChunkWorker.join();

        updateRunning = false;
        if (UpdateChunkWorker.joinable())
            UpdateChunkWorker.join();
    }

    void old3d::OnUpdate(float deltaTime) {
        Layer::OnUpdate(deltaTime);
    }


    std::vector<ChunkPos> old3d::ChunkPosToReload(glm::vec3 vec) {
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

    glm::ivec3 old3d::getNeighbourPos(const glm::vec3 &hitPos, const glm::vec3 &rayDir) {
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


    void old3d::OnRender() {
        glClearColor(0.53f, 0.81f, 0.92f, 1.0f); // sky blue
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glm::mat4 view = glm::lookAt(
            m_position + playerWidth, // kamera stoi w Z=200
            m_position + playerWidth + m_cameraOrientation, // patrzy na środek świata
            m_up // wektor góry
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

        m_world.renderChunks(m_position);
        for (const auto &chunksToRender: m_world.ChunksToDraw()) {
            if (chunksToRender->state == static_cast<int>(chunkState::toBind)) {
                chunksToRender->Bind();
            }
            if (chunksToRender->state == static_cast<int>(chunkState::toDraw) || chunksToRender->state == static_cast<
                    int>(chunkState::toUpdate)) {
                chunksToRender.get()->vb->Bind();
                shader.Bind();
                chunksToRender.get()->vao->Bind();
                chunksToRender.get()->ib->Bind();
                glDrawElements(GL_TRIANGLES, chunksToRender.get()->ib->getCount(), GL_UNSIGNED_INT, nullptr);
            }
        }

        if (pointedBlockPos) {
            shaderOutline.Bind();
            glm::mat4 modelOutline = glm::translate(glm::mat4(1.0f), pointedBlockPos.value());
            model = glm::scale(modelOutline, glm::vec3(1.002f));
            glm::mat4 mvp2 = proj * view * model;
            shaderOutline.SetUniformLocationMat4("u_MVP", mvp2);
            pointedBlock.vao->Bind();
            pointedBlock.ib->Bind();
            pointedBlock.vb->Bind();
            glDrawElements(GL_LINES, indices.size() * sizeof(unsigned), GL_UNSIGNED_INT, nullptr);
        }


        glm::mat4 modelClouds = glm::translate(glm::mat4(1.0f),
                                               glm::vec3(m_position.x - 1000.0f, ChunkSizeY, m_position.z - 1000.0f));
        modelClouds = glm::scale(modelClouds, glm::vec3(2000.0f, 1.0f, 2000.0f));

        glm::mat4 mvpClouds = proj * view * modelClouds;

        shaderClouds.Bind();

        shaderClouds.SetUniformLocationMat4("u_MVP", mvpClouds);
        shaderClouds.SetUniformLocation("u_Time", Core::Application::Get().GetTime());

        shaderClouds.SetUniformLocationFloat3("u_Offset", m_position.x, m_position.y, m_position.z);

        clouds.vao->Bind();
        clouds.ib->Bind();
        glDrawElements(GL_TRIANGLES, clouds.ib->getCount(), GL_UNSIGNED_INT, nullptr);
    }

    void old3d::OnEvent(Core::Event &event) {
        if (m_gameMode == GameModes::spectator) {
            OnEventSpectator(event);
        } else if (m_gameMode == GameModes::creative) {
            OnEventCreative(event);
        } else if (m_gameMode == GameModes::survival) {
            OnEventCreative(event);
        }
    }

    void old3d::OnEventSurvival(Core::Event &event) {
    }

    void old3d::OnEventSpectator(Core::Event &event) {
    }

    void old3d::OnEventCreative(Core::Event &event) {
        Core::EventDispatcher dispatcher(event);
        dispatcher.Dispatch<Core::MouseMovedEvent>([this](Core::MouseMovedEvent &e) { return OnMouseMovedEvent(e); });
        dispatcher.Dispatch<Core::KeyPressedEvent>([this](Core::KeyPressedEvent &e) { return OnKeyPressedEvent(e); });
        dispatcher.Dispatch<Core::MouseButtonPressedEvent>([this](Core::MouseButtonPressedEvent &e) { return OnMouseButtonPressedEvent(e); });
    }

    bool old3d::OnMouseMovedEvent(Core::MouseMovedEvent &event) {
        if (!m_windowActive) {
            return false;
        }
        float mouseX = event.GetX();
        float mouseY = event.GetY();

        if (firstClick) {
            lastX = mouseX;
            lastY = mouseY;
            firstClick = false;
        }

        float dx = (mouseX - lastX);
        float dy = (lastY - mouseY); // Odwrócone odejmowanie dla osi Y

        lastX = mouseX;
        lastY = mouseY;

        dx *= m_creativeSensitivity;
        dy *= m_creativeSensitivity;

        yaw += dx;
        pitch += dy;

        // Ograniczenie góra/dół żeby nie zrobić fikołka
        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        m_cameraOrientation = glm::normalize(direction);

        return true; // Zdarzenie obsłużone
    }

    bool old3d::OnMouseButtonPressedEvent(Core::MouseButtonPressedEvent &event) {
        if (event.GetMouseButton() == GLFW_MOUSE_BUTTON_LEFT) {
            if (!m_windowActive) {
                // Aktywujemy grę i ukrywamy kursor
                m_windowActive = true;
                glfwSetInputMode(Core::Application::Get().GetWindow()->GetHandle() , GLFW_CURSOR, GLFW_CURSOR_DISABLED);

                firstClick = true;
                return true;
            }
        }
        return false;
    }

    bool old3d::OnKeyPressedEvent(Core::KeyPressedEvent &event) {
        if (event.GetKeyCode() == GLFW_KEY_ESCAPE) {
            if (m_windowActive) {
                m_windowActive = false;
                glfwSetInputMode(Core::Application::Get().GetWindow()->GetHandle() , GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }
            return true;
        }
        return false;
    }

    void old3d::OnImGuiRender() {
        ImGui::SliderFloat3("player position", &m_position.x, -960.0f, 960.0f);
        ImGui::SliderFloat("speed", &m_speed, 0.0f, 50.0f);
        ImGui::SliderFloat("jump strength", &m_jumpStrength, 0.0f, 50.0f);
        ImGui::SliderInt("render distance", &m_world.m_renderDistance, 1, 64);
        for (int i = 0; i < static_cast<int>(GameModes::COUNT); ++i) {
            ImGui::RadioButton(("gamemode " + std::to_string(i)).c_str(), reinterpret_cast<int *>(&m_gameMode), i);
        }
    }
}
