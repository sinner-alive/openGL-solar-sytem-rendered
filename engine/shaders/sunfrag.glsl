#version 410 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D texture_emissive;
uniform bool hasDiffuseTexture;

void main() {
    vec3 emissive = texture(texture_emissive, TexCoords).rgb;
    vec3 sunEmission = emissive;
    FragColor = vec4(sunEmission, 1.0);
}