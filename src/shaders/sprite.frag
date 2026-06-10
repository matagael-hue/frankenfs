#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D uTextura;
uniform vec4 uTinte;

void main() {
    vec4 texColor = texture(uTextura, TexCoords);
    if(texColor.a < 0.1) discard; // Esto hace que el fondo sea transparente
    FragColor = texColor * uTinte;
}