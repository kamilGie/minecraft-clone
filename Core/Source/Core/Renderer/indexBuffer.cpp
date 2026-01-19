#include "indexBuffer.h"

indexBuffer::indexBuffer(const unsigned int *data, unsigned int count) : m_Count(count) {
    glGenBuffers(1, &m_RendererID);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_RendererID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * count, data, GL_STATIC_DRAW);
}

indexBuffer::~indexBuffer() {
    glDeleteBuffers(1, &m_RendererID);
}

void indexBuffer::Bind() const {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_RendererID);
}

void indexBuffer::Unbind() const {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

GLsizei indexBuffer::getCount() const {
    return m_Count;
}
