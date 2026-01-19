#pragma once
#include <glad/gl.h>

class indexBuffer {
public:
    indexBuffer(const unsigned int *data, unsigned int count);

    ~indexBuffer();

    void Bind() const;

    void Unbind() const;

    GLsizei getCount() const;

private:
    GLuint m_RendererID{};
    GLuint m_Count{};
};
