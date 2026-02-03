#pragma once
#include "vertexBuffer.h"
#include "VertexBufferLayout.h"

class VertexArray {
    unsigned int m_rendererID{};
public:
    VertexArray();
    ~VertexArray();
    void Bind()const;
    void unbind();

    void addLayout(const VertexBuffer & vb, const VertexBufferLayout & layout);
};
