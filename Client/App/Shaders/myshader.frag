#version 330 core

layout(location = 0) out vec4 out_color;

in vec2 v_texCord;
in float v_lightLevel;

uniform sampler2D u_texture;

void main(){
    vec4 texColor =  texture(u_texture, v_texCord);
    vec3 colors = texColor.rgb * max(v_lightLevel/15.f , 0.05f);
    if (texColor.a < 0.5){
        discard;
    }

    out_color = vec4(colors, texColor.a);
}