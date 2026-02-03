//
// Created by kgieras on 5.01.2026.
//

#include "Texture.h"

#include <cassert>
#include <glad/gl.h>
#include "stb_image.h"
#include <filesystem>

Texture::Texture(const std::string &path) : m_filePath(path) {
    stbi_set_flip_vertically_on_load(1);

    assert(std::filesystem::exists(m_filePath));
    m_localBuffer = stbi_load(path.c_str(), &m_width, &m_height, &m_bpm, 4);

    glGenTextures(1, &m_rendererID);
    glBindTexture(GL_TEXTURE_2D, m_rendererID);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, m_localBuffer);

    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 1);

    glBindTexture(GL_TEXTURE_2D, 0);

    if (m_localBuffer)
        stbi_image_free(m_localBuffer);
}

Texture::~Texture() {
    glDeleteTextures(1, &m_rendererID);
}

void Texture::Bind(unsigned int slots) {
    glActiveTexture(GL_TEXTURE0 + slots);
    glBindTexture(GL_TEXTURE_2D, m_rendererID);
}

void Texture::Unbind(unsigned int slots) {
    glBindTexture(GL_TEXTURE_2D, 0);
}
