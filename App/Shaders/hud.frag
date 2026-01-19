#version 330 core

layout(location = 0) out vec4 out_color;

uniform sampler2D u_texture;
in vec2 v_texCord;

void main(){
    out_color = texture(u_texture, v_texCord);
}
