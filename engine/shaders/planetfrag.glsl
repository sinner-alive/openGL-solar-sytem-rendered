#version 410 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform sampler2D texture_emissive1;
uniform bool hasDiffuseTexture;
uniform bool hasEmissiveTexture;
uniform vec3 materialDiffuse;
uniform float materialAlpha;
uniform vec3 materialEmissive;

void main() {
    vec3 diffuse = hasDiffuseTexture
        ? texture(texture_diffuse1, TexCoords).rgb * materialDiffuse
        : vec3(0.0);

    vec3 emissive = vec3(0.0);
    if (hasEmissiveTexture) {
        vec3 emissiveTex = texture(texture_emissive1, TexCoords).rgb;
        emissive = (dot(materialEmissive, materialEmissive) > 0.0) ? (emissiveTex * materialEmissive) : emissiveTex;
    }

    vec3 color;
    float alpha = materialAlpha;
    if (hasDiffuseTexture && hasEmissiveTexture) {
        color = max(diffuse, emissive);
    } else if (hasDiffuseTexture) {
        color = diffuse;
    } else if (hasEmissiveTexture) {
        color = emissive;
        if (materialAlpha < 0.99) {
            alpha = max(color.r, max(color.g, color.b)) * materialAlpha;
        }
    } else if (dot(materialEmissive, materialEmissive) > 0.0) {
        color = materialEmissive;
    } else {
        color = materialDiffuse;
    }

    FragColor = vec4(color, alpha);
}