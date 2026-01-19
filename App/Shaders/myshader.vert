#version 330 core

layout(location = 0) in vec4 in_position;
layout(location = 1) in vec2 in_texCord;
layout(location = 2) in float in_lightLevel;

out vec2 v_texCord;
out float v_lightLevel;

uniform mat4 u_MVP;

void main(){
    gl_Position = u_MVP * in_position;
    v_texCord = in_texCord;
    v_lightLevel = in_lightLevel;
}