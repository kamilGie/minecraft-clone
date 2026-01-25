#include "HudLayer.h"

#include "Core/Application.h"

#include "Core/Renderer/Renderer.h"
#include "Core/Renderer/Shader.h"

#include <glm/glm.hpp>

#include "GameDefines.h"
#include "imgui.h"
#include "glm/ext/matrix_clip_space.hpp"

namespace Mc {
    constexpr float TextureWidth = 256.0f;
    constexpr float TextureHeight = 256.0f;

    std::vector<float> GuiItem::getVertices() const {
        float w = (width / 2.f) * scale;
        float h = (height / 2.f) * scale;

        return {
            w + translation.x, h + translation.y,
            (uv.x + width) / TextureWidth, (uv.y + height) / TextureHeight,

            -w + translation.x, h + translation.y,
            uv.x / TextureWidth, (uv.y + height) / TextureHeight,

            -w + translation.x, -h + translation.y,
            uv.x / TextureWidth, uv.y / TextureHeight,

            w + translation.x, -h + translation.y,
            (uv.x + width) / TextureWidth, uv.y / TextureHeight,
        };
    }


    HudLayer::HudLayer() {
        m_shader.loadShaderProgramFromFile(SHADERS_PATH "hud.vert", SHADERS_PATH"hud.frag");
        m_shader.Bind();
        texture.Bind(2);

        m_shader.SetUniformLocationi("u_texture", 2);

        const float centerX = WINDOW_WIDTH / 2.f;
        const float centerY = WINDOW_HEIGHT / 2.f;

        VertexBufferLayout layout;
        layout.Push<float>(2);
        layout.Push<float>(2);
        vao = std::make_unique<VertexArray>();

        GuiItem toolbar{
            182.f, 22.f,
            {0.f, TextureWidth - 22.f},
            {centerX, 22.f / 2 * 3.0},
            3.0f
        };

        GuiItem crosshair{
            16.f, 16.f,
            {TextureWidth - 16.f, TextureWidth - 16.f},
            {centerX, centerY + 8.f * 2},
            2
        };

        std::vector<float> allVertices;
        std::vector<unsigned int> allIndices;
        unsigned int offset = 0;
        for (const auto &item: {toolbar, crosshair}) {
            std::vector<float> itemVertices = item.getVertices();
            allVertices.insert(allVertices.end(), itemVertices.begin(), itemVertices.end());
            allIndices.push_back(offset + 0);
            allIndices.push_back(offset + 1);
            allIndices.push_back(offset + 2);
            allIndices.push_back(offset + 2);
            allIndices.push_back(offset + 3);
            allIndices.push_back(offset + 0);
            offset += 4;
        }
        dynamicItemOffset = allVertices.size() * sizeof(float);

        // dynamic items
        GuiItem selectedItem{
            24.f, 24.f,
            {0.f, TextureWidth - 22.f - 24.f},
            {centerX, 24.f / 2 * 3.0},
            3.0f
        };


        for (const auto &item: {selectedItem}) {
            std::vector<float> itemVertices = item.getVertices();
            allVertices.insert(allVertices.end(), itemVertices.begin(), itemVertices.end());
            allIndices.push_back(offset + 0);
            allIndices.push_back(offset + 1);
            allIndices.push_back(offset + 2);
            allIndices.push_back(offset + 2);
            allIndices.push_back(offset + 3);
            allIndices.push_back(offset + 0);
            offset += 4;
        }

        vb = std::make_unique<VertexBuffer>(allVertices.data(), static_cast<unsigned>(allVertices.size()));
        ib = std::make_unique<IndexBuffer>(allIndices.data(), static_cast<unsigned>(allIndices.size()));
        vao->addLayout(*vb, layout);

        glm::mat4 model = glm::mat4(1.0f);
        glm::mat4 ortho = glm::ortho(0.0f, static_cast<float>(WINDOW_WIDTH), 0.0f, static_cast<float>(WINDOW_HEIGHT));
        mvp = ortho * model;
    }

    void HudLayer::OnEvent(Core::Event &event) {
        Core::EventDispatcher dispatcher(event);
        dispatcher.Dispatch<Core::KeyPressedEvent>([this](Core::KeyPressedEvent &e) { return OnKeyPressed(e); });
        dispatcher.Dispatch<Core::MouseScrolledEvent>([this](Core::MouseScrolledEvent &e) { return OnMouseScrolledEvent(e); });
    }


    bool HudLayer::OnMouseScrolledEvent(const Core::MouseScrolledEvent &e) {
        m_pickedItem -= e.GetYOffset();
        m_pickedItem = (m_pickedItem + 9) % 9;
        return false;
    }

    void HudLayer::OnUpdate(float ts) {

    }

    void HudLayer::OnRender() {
        glDisable(GL_DEPTH_TEST);

        const float centerX = WINDOW_WIDTH / 2.f;
        const float offset = (static_cast<float>(m_pickedItem) - 4) * 20.f * 3.f;
        GuiItem selectedItem{
            24.f, 24.f,
            {0.f, TextureWidth - 22.f - 24.f},
            {centerX + offset, 24.f / 2 * 3.0},
            3.0f
        };

        std::vector<float> allVertices;
        for (const auto &item: {selectedItem}) {
            std::vector<float> itemVertices = item.getVertices();
            allVertices.insert(allVertices.end(), itemVertices.begin(), itemVertices.end());
        }
        vb->subData(allVertices.data(), dynamicItemOffset, allVertices.size());

        m_shader.Bind();
        m_shader.SetUniformLocationMat4("u_MVP", mvp);
        vao->Bind();
        ib->Bind();

        glDrawElements(GL_TRIANGLES, ib->GetCount(), GL_UNSIGNED_INT, nullptr);
        glEnable(GL_DEPTH_TEST);
    }

    bool HudLayer::OnKeyPressed(Core::KeyPressedEvent &event) {
        int key = event.GetKeyCode();

        if (key >= GLFW_KEY_1 && key <= GLFW_KEY_9) {
            m_pickedItem = key - GLFW_KEY_1;
        }
        return false;
    }
}
