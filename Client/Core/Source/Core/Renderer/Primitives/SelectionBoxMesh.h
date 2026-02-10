#pragma once
#include <memory>
#include <vector>
#include "Core/Renderer/IndexBuffer.h"
#include "Core/Renderer/VertexArray.h"
#include "Core/Renderer/VertexBufferLayout.h"

namespace Core {
    class SelectionBoxMesh {
    public:
        SelectionBoxMesh() {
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

            m_Vao = std::make_unique<VertexArray>();
            m_Vbo = std::make_unique<VertexBuffer>(vertices.data(), vertices.size() * sizeof(float));

            VertexBufferLayout layout;
            layout.Push<float>(3);
            m_Vao->addLayout(*m_Vbo, layout);

            m_Ibo = std::make_unique<IndexBuffer>(indices.data(), indices.size());
        }

        void Bind() const {
            m_Vao->Bind();
            m_Ibo->Bind();
        }

        [[nodiscard]] unsigned int GetCount() const { return m_Ibo->GetCount(); }

    private:
        std::unique_ptr<VertexArray> m_Vao;
        std::unique_ptr<VertexBuffer> m_Vbo;
        std::unique_ptr<IndexBuffer> m_Ibo;
    };
}
