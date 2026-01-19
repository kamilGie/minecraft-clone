#version 330 core

layout(location = 0) in vec2 in_position;
layout(location = 1) in vec2 in_textureUv;

uniform mat4 u_MVP;
out vec2 v_texCord;

void main(){
    gl_Position = u_MVP * vec4(in_position,0.0f,1.0f);
    v_texCord = in_textureUv;
}