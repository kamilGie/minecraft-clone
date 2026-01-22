#pragma once

#include "Core/Layer.h"
#include "Core/InputEvents.h"
#include "Core/WindowEvents.h"
#include "Core/Renderer/Texture.h"
#include "glm/vec2.hpp"
#include <glm/glm.hpp>
#include <vector>

#include "Core/Renderer/VertexArray.h"
#include "Core/Renderer/IndexBuffer.h"
#include "Core/Renderer/Shader.h"

namespace Mc {
    struct GuiItem {
        float width;
        float height;
        glm::vec2 uv;
        glm::vec2 translation;
        float scale = 1.0f;

        std::vector<float> getVertices() const;
    };

    class HudLayer : public Core::Layer {
    public:
        HudLayer();

        void OnEvent(Core::Event &event) override;

        bool OnMouseScrolledEvent(const Core::MouseScrolledEvent &e);

        void OnUpdate(float ts) override;

        void OnRender() override;

    private:
        bool OnKeyPressed(Core::KeyPressedEvent &event);

        int m_pickedItem=0;
        unsigned int dynamicItemOffset = 0;
        Texture texture{RESOURCES_PATH "minecraft/assets/minecraft/textures/gui/widgets.png"};
        std::unique_ptr<VertexArray> vao;
        std::unique_ptr<VertexBuffer> vb;
        std::unique_ptr<IndexBuffer> ib;
        Shader m_shader;
        glm::mat4 mvp;
    };
}
