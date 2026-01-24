#pragma once
#include <memory>
#include <vector>

#include "vertexBuffer.h"
#include "IndexBuffer.h"
#include "VertexBufferLayout.h"

class ChunkVertexArray {
public:
    ChunkVertexArray() {
        glGenVertexArrays(1, &m_RendererID);
    }

    ~ChunkVertexArray() {
        glDeleteVertexArrays(1, &m_RendererID);
    }

    void UpdateMesh(const std::vector<float> &vertices, const std::vector<uint32_t> &indices) {
        Bind();

        VertexBufferLayout layout;
        layout.Push<float>(3);
        layout.Push<float>(2);
        layout.Push<float>(1);
        m_VertexBuffer = std::make_unique<VertexBuffer>(vertices.data(), vertices.size());
        m_VertexBuffer->Bind();
        addLayout(layout);

        m_IndexBuffer = std::make_unique<IndexBuffer>(indices.data(), indices.size());
        m_IndexBuffer->Bind();

        Unbind();
    }

    void Bind() const {
        glBindVertexArray(m_RendererID);
    }

    void Unbind() const {
        glBindVertexArray(0);
    }

    const IndexBuffer &GetIndexBuffer() const { return *m_IndexBuffer; }

private:
    uint32_t m_RendererID{};

    std::unique_ptr<VertexBuffer> m_VertexBuffer;
    std::unique_ptr<IndexBuffer> m_IndexBuffer;

    void addLayout(const VertexBufferLayout &layout) const {
        Bind();
        unsigned int offset = 0;
        const auto &elements = layout.getElements();
        for (int i = 0; i < elements.size(); i++) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, elements[i].count, elements[i].type, elements[i].normalized, layout.getStride(),
                                  reinterpret_cast<const void *>(offset));
            offset += sizeof(float) * elements[i].count;
        }
    }
};
