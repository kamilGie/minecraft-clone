#version 330 core

layout(location = 0) out vec4 out_color;

in vec2 v_texCord;
uniform sampler2D u_texture;

void main(){
    vec4 texColor = texture(u_texture, v_texCord);

    if (texColor.a < 0.1){
        discard;
    }

    // Opcjonalnie: Możesz tu lekko zmodyfikować kolor, np. żeby chmury były białe
    // nawet jeśli tekstura jest szara:
    // out_color = vec4(1.0, 1.0, 1.0, texColor.a);

    out_color = texColor;
}
