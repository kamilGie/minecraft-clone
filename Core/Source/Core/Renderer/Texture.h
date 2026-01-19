#pragma once
#include <string>

class Texture {
public:
    Texture(const std::string &path);

    ~Texture();

    void Bind(unsigned int slots = 0);

    void Unbind(unsigned int slots = 0);

private:
    unsigned int m_rendererID;
    std::string m_filePath;
    unsigned char *m_localBuffer = nullptr;
    int m_width=0, m_height=0, m_bpm=0;
};
