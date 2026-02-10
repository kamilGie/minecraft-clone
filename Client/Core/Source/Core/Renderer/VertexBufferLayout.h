#pragma once
#include <cassert>
#include <vector>
#include <glad/gl.h>

struct VertexBufferElement {
    unsigned int type;
    unsigned int count;
    unsigned char normalized;
};

class VertexBufferLayout {
    std::vector<VertexBufferElement> m_elements;
    unsigned int m_stride = 0;

public:
    VertexBufferLayout();

    template<typename>
    void Push(unsigned int) {
        assert(false);
    }

    template<>
    void Push<float>(unsigned int count) {
        m_elements.push_back(VertexBufferElement{GL_FLOAT, count,GL_FALSE});
        m_stride += sizeof(float) * count;
    }

    template<>
    void Push<unsigned int>(unsigned int count) {
        m_elements.push_back(VertexBufferElement{GL_UNSIGNED_INT, count,GL_FALSE});
        m_stride += sizeof(unsigned int) * count;
    }

    const std::vector<VertexBufferElement>& getElements() const{
        return m_elements;
    }

    unsigned int getStride() const {
        return m_stride;
    }
};
