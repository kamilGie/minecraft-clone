#pragma once
#include <glad/gl.h>


class VertexBuffer {
public:
    VertexBuffer(const float *data, unsigned int count);
    VertexBuffer(unsigned int count);

    ~VertexBuffer();

    void Bind() const;

    void subData(const float *data, unsigned int offset, unsigned int count);

    void Unbind() const;

private:
    GLuint m_RendererID{};
    GLuint m_Count{};
};
