#pragma once
#include <vector>
#include <memory>
#include <algorithm>
#include "Core/Layer.h"

namespace Core {
    class LayerStack {
    public:
        template<typename TLayer, typename... Args>
            requires(std::is_base_of_v<Layer, TLayer>)
        void PushLayer(Args &&... args) {
            auto insertPos = m_Layers.begin() + m_LayerInsertIndex;
            auto insertedIt = m_Layers.emplace(insertPos, std::make_unique<TLayer>(std::forward<Args>(args)...));
            m_LayerInsertIndex++;
        }

        template<typename TLayer, typename... Args>
            requires(std::is_base_of_v<Layer, TLayer>)
        void PushOverlay(Args &&... args) {
            m_Layers.emplace_back(std::make_unique<TLayer>(std::forward<Args>(args)...));
        }


        template<typename TLayer>
            requires(std::is_base_of_v<Layer, TLayer>)
        void PopLayer() {
            auto it = std::find_if(m_Layers.begin(), m_Layers.begin() + m_LayerInsertIndex,
                                   [](const auto &ptr) { return dynamic_cast<TLayer *>(ptr.get()) != nullptr; });
            if (it != m_Layers.begin() + m_LayerInsertIndex) {
                m_Layers.erase(it);
                m_LayerInsertIndex--;
            }
        }

        template<typename TLayer>
            requires(std::is_base_of_v<Layer, TLayer>)
        void PopOverlay() {
            auto it = std::find_if(m_Layers.begin() + m_LayerInsertIndex, m_Layers.end(),
                                   [](const auto &ptr) { return dynamic_cast<TLayer *>(ptr.get()) != nullptr; });

            if (it != m_Layers.end()) {
                m_Layers.erase(it);
            }
        }

        template<typename TLayer>
            requires(std::is_base_of_v<Layer, TLayer>)
        TLayer *GetLayer() {
            for (const auto &layer: m_Layers) {
                if (auto casted = dynamic_cast<TLayer *>(layer.get()))
                    return casted;
            }
            return nullptr;
        }

        auto begin() { return m_Layers.begin(); }

        auto end() { return m_Layers.end(); }

        auto rbegin() { return m_Layers.rbegin(); }

        auto rend() { return m_Layers.rend(); }

        void clear();

    private:
        std::vector<std::unique_ptr<Layer> > m_Layers;
        unsigned int m_LayerInsertIndex = 0;
    };
}
