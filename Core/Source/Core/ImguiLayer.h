#pragma once

#include "Core/Layer.h"

namespace Core{
    class ImGuiLayer : public Layer
    {
    public:
        ImGuiLayer();
        ~ImGuiLayer() override;
        void OnUpdate(float ts) override;
        void OnRender() override;
        void OnImGuiRender() override;
        void OnEvent(Event& event) override;

        void Begin();
        void End();
    };
}
