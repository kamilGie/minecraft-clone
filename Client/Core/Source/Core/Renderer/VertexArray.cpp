#include "VertexArray.h"
#include <glad/gl.h>

VertexArray::VertexArray() {
    glGenVertexArrays(1, &m_rendererID);
    glBindVertexArray(m_rendererID);
}

VertexArray::~VertexArray() {
    glDeleteVertexArrays(1, &m_rendererID);
}

void VertexArray::Bind()const {
    glBindVertexArray(m_rendererID);
}

void VertexArray::unbind() {
    glBindVertexArray(0);
}

void VertexArray::addLayout(const VertexBuffer &vb, const VertexBufferLayout &layout) {
    Bind();
    vb.Bind();

    unsigned int offset = 0;
    const auto& elements = layout.getElements();
    for (int i = 0; i < elements.size(); i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,elements[i].count ,elements[i].type,elements[i].normalized,layout.getStride() ,reinterpret_cast<const void *>(offset) );
        offset += sizeof(float) * elements[i].count;
    }
}