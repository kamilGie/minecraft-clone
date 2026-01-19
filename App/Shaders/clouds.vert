#version 330 core
layout(location = 0) in vec3 in_position;
layout(location = 1) in vec2 in_texCord;

out vec2 v_texCord;

uniform mat4 u_MVP;
uniform vec3 u_Offset; // Pozycja gracza X, Z
uniform float u_Time;

void main(){
    gl_Position = u_MVP * vec4(in_position, 1.0);

    // in_texCord to np. 0..1. Ponieważ quad jest wielki (2000 jednostek),
    // chcemy, żeby tekstura powtórzyła się wiele razy (np. 40 razy).
    // Dodajemy u_Offset, żeby tekstura "stała w miejscu" w świecie, gdy quad się przesuwa z graczem.

    float scale = 0.5; // Im więcej, tym gęstsze chmury
    float windSpeed = 0.0005;

    // Obliczamy UV na podstawie pozycji świata, a nie lokalnej pozycji modelu
    vec2 worldUV = (in_position.xz * scale) + (u_Offset.xz * (scale / 2000.0));


    v_texCord = worldUV + (u_Time * windSpeed);
}
