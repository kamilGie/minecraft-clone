#include "Shader.h"
#include <string>
#include <fstream>
#include <iostream>

//this allocates memory!
char *readEntireFile(const char *source) {
    std::ifstream file;
    file.open(source);

    if (!file.is_open()) {
        std::cout << "Error openning file: " << source << "\n";
        return nullptr;
    }

    GLint size = 0;
    file.seekg(0, file.end);
    size = file.tellg();
    file.seekg(0, file.beg);

    char *fileContent = new char[size + 1]{};

    file.read(fileContent, size);

    file.close();

    return fileContent;
}

bool Shader::loadShaderProgramFromFile(const char *vertexShaderPath,
                                       const char *fragmentShaderPath) {
    char *vertexData = readEntireFile(vertexShaderPath);
    char *fragmentData = readEntireFile(fragmentShaderPath);


    if (vertexData == nullptr || fragmentData == nullptr) {
        delete[] vertexData;
        delete[] fragmentData;

        return 0;
    }

    bool rez = loadShaderProgramFromData(vertexData, fragmentData);


    delete[] vertexData;
    delete[] fragmentData;

    return rez;
}


GLint createShaderFromData(const char *data, GLenum shaderType) {
    GLuint shaderId = glCreateShader(shaderType);
    glShaderSource(shaderId, 1, &data, nullptr);
    glCompileShader(shaderId);

    GLint rezult = 0;
    glGetShaderiv(shaderId, GL_COMPILE_STATUS, &rezult);

    if (!rezult) {
        char *message = 0;
        int l = 0;

        glGetShaderiv(shaderId, GL_INFO_LOG_LENGTH, &l);

        if (l) {
            message = new char[l];

            glGetShaderInfoLog(shaderId, l, &l, message);

            message[l - 1] = 0;

            std::cout << data << ":\n" << message << "\n";

            delete[] message;
        } else {
            std::cout << data << ":\n" << "unknown error" << "\n";
        }

        glDeleteShader(shaderId);

        shaderId = 0;
        return shaderId;
    }

    return shaderId;
}


bool Shader::loadShaderProgramFromData(const char *vertexShaderData,
                                       const char *fragmentShaderData) {
    auto vertexId = createShaderFromData(vertexShaderData, GL_VERTEX_SHADER);

    if (vertexId == 0) { return 0; }

    auto fragmentId = createShaderFromData(fragmentShaderData, GL_FRAGMENT_SHADER);

    if (fragmentId == 0) {
        glDeleteShader(vertexId);
        return 0;
    }

    id = glCreateProgram();

    glAttachShader(id, vertexId);
    glAttachShader(id, fragmentId);

    glLinkProgram(id);

    glDeleteShader(vertexId);
    glDeleteShader(fragmentId);

    GLint info = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &info);

    if (info != GL_TRUE) {
        char *message = 0;
        int l = 0;

        glGetProgramiv(id, GL_INFO_LOG_LENGTH, &l);

        message = new char[l];

        glGetProgramInfoLog(id, l, &l, message);

        message[l - 1] = 0;

        std::cout << "Link error: " << message << "\n";

        delete[] message;

        glDeleteProgram(id);
        id = 0;
        return 0;
    }

    glValidateProgram(id);

    return true;
}

void Shader::Bind() const {
    glUseProgram(id);
}

void Shader::clear() {
    glDeleteProgram(id);

    *this = {};
}

void Shader::SetUniformLocation(const char *name, float value) {
    if (cache.find(name) == cache.end()) {
        GLint rez = glGetUniformLocation(id, name);

        if (rez == -1) {
            std::cout << "Uniform location not found: " << name << "\n";
            return;
        }
        cache[name] = rez;
    }
    glUniform1f(cache[name], value);
}

void Shader::SetUniformLocationi(const char *name, int value) {
    if (cache.find(name) == cache.end()) {
        GLint rez = glGetUniformLocation(id, name);

        if (rez == -1) {
            std::cout << "Uniform location not found: " << name << "\n";
            return;
        }
        cache[name] = rez;
    }
    glUniform1i(cache[name], value);
}

void Shader::SetUniformLocationarray(const char *name, int *value) {
    if (cache.find(name) == cache.end()) {
        GLint rez = glGetUniformLocation(id, name);

        if (rez == -1) {
            std::cout << "Uniform location not found: " << name << "\n";
            return;
        }
        cache[name] = rez;
    }

    glUniform1iv(cache[name], 2, value);
}

void Shader::SetUniformLocationFloat3(const char *name, float value1,float value2,float value3) {
    if (cache.find(name) == cache.end()) {
        GLint rez = glGetUniformLocation(id, name);

        if (rez == -1) {
            std::cout << "Uniform location not found: " << name << "\n";
            return;
        }
        cache[name] = rez;
    }
    glUniform3f(cache[name], value1,value2,value3);
}

void Shader::SetUniformLocationMat4(const char *name,const glm::mat4& value) {
    if (cache.find(name) == cache.end()) {
        GLint rez = glGetUniformLocation(id, name);

        if (rez == -1) {
            std::cout << "Uniform location not found: " << name << "\n";
            return;
        }
        cache[name] = rez;
    }
    glUniformMatrix4fv(cache[name],1,GL_FALSE, &value[0][0]);
}
