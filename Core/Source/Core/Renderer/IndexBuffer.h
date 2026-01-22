#pragma once
#include <glad/gl.h>

class IndexBuffer {
public:
    IndexBuffer(const unsigned int *data, unsigned int count);

    ~IndexBuffer();

    void Bind() const;

    void Unbind() const;

    GLsizei GetCount() const;

private:
    GLuint m_RendererID{};
    GLuint m_Count{};
};
