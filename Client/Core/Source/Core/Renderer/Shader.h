#pragma once
#include <unordered_map>
#include <glad/gl.h>

#include <glm/glm.hpp>


struct Shader
{
	GLuint id = 0;
	std::unordered_map<const char*,GLint> cache;

	bool loadShaderProgramFromFile(const char *vertexShaderPath, const char *fragmentShaderPath);
	
	bool loadShaderProgramFromData(const char *vertexShaderData, const char *fragmentShaderData);

	void Bind() const;

	void clear();

	void SetUniformLocation(const char* name,float value);
	void SetUniformLocationi(const char* name,int value);
	void SetUniformLocationarray(const char* name,int* value);
	void SetUniformLocationFloat3(const char* name, float value1,float value2,float value3);

	void SetUniformLocationMat4(const char *str,const glm::mat4& mat);
};

