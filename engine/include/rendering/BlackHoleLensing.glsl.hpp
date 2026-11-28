// ============================================================
//  CosmosEngine — BlackHoleLensing.glsl.hpp
//  Gravitational lensing post-process shader source strings
//  Include this in Renderer.cpp for the lensing pass
// ============================================================
#pragma once

namespace CosmosEngine {
namespace Shaders {

// ── Gravitational lensing vertex (fullscreen quad) ─────────
static const char* LENSING_VERT = R"(
#version 410 core
out vec2 vUV;
void main() {
    vec2 pos[3] = vec2[](vec2(-1,-1), vec2(3,-1), vec2(-1,3));
    gl_Position = vec4(pos[gl_VertexID], 0.0, 1.0);
    vUV         = (pos[gl_VertexID] + 1.0) * 0.5;
}
)";

// ── Schwarzschild lensing fragment ────────────────────────
// Bends rays around a black hole using the deflection angle:
//   α = 2 * r_s / b   (weak-field approximation)
// where r_s = Schwarzschild radius, b = impact parameter
static const char* LENSING_FRAG = R"(
#version 410 core
in  vec2 vUV;
out vec4 fragColor;

uniform sampler2D uScene;
uniform vec2  uScreenSize;     // viewport pixels
uniform vec2  uBHScreenPos;    // black hole NDC position [0,1]
uniform float uBHScreenRadius; // apparent radius in [0,1] space
uniform float uSchwarzschildR; // r_s / scene_scale  → lensing strength

void main() {
    vec2 uv    = vUV;
    vec2 delta = uv - uBHScreenPos;

    // Aspect-correct distance
    float aspect = uScreenSize.x / uScreenSize.y;
    vec2  deltaA = vec2(delta.x * aspect, delta.y);
    float dist   = length(deltaA);

    // Deflection (weak-field GR approximation)
    float strength = uSchwarzschildR * 0.5;
    if (dist > 0.001 && dist > uBHScreenRadius) {
        float bend = strength / (dist * dist);
        bend       = clamp(bend, 0.0, 0.4);
        uv        -= normalize(delta) * bend;
    }

    // Inside event horizon → pure black
    if (dist < uBHScreenRadius * 0.5) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    // Accretion disk glow ring
    float ringInner = uBHScreenRadius * 1.0;
    float ringOuter = uBHScreenRadius * 3.0;
    float ring = smoothstep(ringInner, ringInner+0.002, dist)
               * (1.0 - smoothstep(ringOuter-0.002, ringOuter, dist));
    vec3  diskColor = mix(vec3(1.0, 0.5, 0.1),
                          vec3(1.0, 0.9, 0.3), ring) * ring * 3.0;

    vec3 scene  = texture(uScene, clamp(uv, 0.0, 1.0)).rgb;
    fragColor   = vec4(scene + diskColor, 1.0);
}
)";

// ── Photon sphere — photons orbiting at r = 1.5 r_s ───────
// Approximated as a bright halo ring
static const char* PHOTON_RING_FRAG = R"(
#version 410 core
in  vec2 vUV;
out vec4 fragColor;

uniform sampler2D uScene;
uniform vec2  uBHScreenPos;
uniform float uBHScreenRadius;

void main() {
    vec2  uv    = vUV;
    vec2  delta = uv - uBHScreenPos;
    float dist  = length(delta);

    // Photon sphere at ~1.5× Schwarzschild radius
    float photonR = uBHScreenRadius * 1.5;
    float width   = photonR * 0.1;
    float ring    = exp(-pow((dist - photonR) / width, 2.0));

    vec3 scene = texture(uScene, uv).rgb;
    vec3 glow  = vec3(0.8, 0.95, 1.0) * ring * 2.5;

    fragColor = vec4(scene + glow, 1.0);
}
)";

} // namespace Shaders
} // namespace CosmosEngine
