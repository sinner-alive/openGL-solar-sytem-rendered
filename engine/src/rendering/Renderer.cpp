// ============================================================
//  CosmosEngine — Renderer.cpp
//  OpenGL 4.1 Core Profile (macOS / M2)
// ============================================================
#include "rendering/Renderer.hpp"
#include <OpenGL/gl3.h>
#include <cmath>
#include <cstdio>
#include <vector>

namespace CosmosEngine {

// ═══════════════════════════════════════════════════════════════
//  GLSL sources (embedded strings)
// ═══════════════════════════════════════════════════════════════

// ── Star / particle vertex + fragment ────────────────────────
static const char* STAR_VERT = R"(
#version 410 core
layout(location=0) in vec3  aPos;
layout(location=1) in vec4  aColor;
layout(location=2) in float aSize;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uBrightness;

out vec4 vColor;

void main() {
    gl_Position  = uProj * uView * vec4(aPos, 1.0);
    gl_PointSize = clamp(aSize * uBrightness, 1.0, 64.0);
    vColor       = aColor;
}
)";

static const char* STAR_FRAG = R"(
#version 410 core
in  vec4 vColor;
out vec4 fragColor;

void main() {
    // Soft circular point with glow falloff
    vec2  uv   = gl_PointCoord * 2.0 - 1.0;
    float dist = dot(uv, uv);
    if (dist > 1.0) discard;

    // Core bright + outer halo
    float core = exp(-dist * 4.0);
    float halo = exp(-dist * 1.5) * 0.4;
    float brightness = clamp(core + halo, 0.0, 1.0);

    fragColor = vec4(vColor.rgb * brightness * 1.5, vColor.a * brightness);
}
)";

// ── Fullscreen quad (post-process) ───────────────────────────
static const char* QUAD_VERT = R"(
#version 410 core
out vec2 vUV;
void main() {
    // Triangle that covers NDC
    vec2 pos[3] = vec2[](vec2(-1,-1), vec2(3,-1), vec2(-1,3));
    gl_Position = vec4(pos[gl_VertexID], 0.0, 1.0);
    vUV         = (pos[gl_VertexID] + 1.0) * 0.5;
}
)";

// ── Bloom bright-pass ─────────────────────────────────────────
static const char* BLOOM_FRAG = R"(
#version 410 core
in  vec2 vUV;
out vec4 fragColor;
uniform sampler2D uScene;
uniform float uThreshold;
void main() {
    vec3 col   = texture(uScene, vUV).rgb;
    float lum  = dot(col, vec3(0.2126, 0.7152, 0.0722));
    fragColor  = lum > uThreshold ? vec4(col, 1.0) : vec4(0.0);
}
)";

// ── Composite: scene + bloom + vignette ──────────────────────
static const char* POST_FRAG = R"(
#version 410 core
in  vec2 vUV;
out vec4 fragColor;
uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform float uBloomIntensity;
uniform bool  uVignette;
uniform bool  uLensFlare;

vec3 lensFlare(vec2 uv, vec2 lightPos) {
    vec2  d   = uv - lightPos;
    float r   = length(d);
    float streak = exp(-r * 8.0) * 0.6;
    return vec3(1.0, 0.9, 0.7) * streak;
}

void main() {
    vec3 scene  = texture(uScene, vUV).rgb;
    vec3 bloom  = texture(uBloom, vUV).rgb;
    vec3 color  = scene + bloom * uBloomIntensity;

    // Vignette
    if (uVignette) {
        vec2  vig  = vUV - 0.5;
        float vf   = 1.0 - dot(vig, vig) * 2.0;
        color     *= max(vf, 0.2);
    }

    // Gamma correction
    color = pow(color, vec3(1.0/2.2));
    fragColor = vec4(color, 1.0);
}
)";

// ── Grid fragment ─────────────────────────────────────────────
static const char* GRID_VERT = R"(
#version 410 core
layout(location=0) in vec3 aPos;
uniform mat4 uView;
uniform mat4 uProj;
out float vFade;
void main() {
    gl_Position = uProj * uView * vec4(aPos, 1.0);
    vFade       = 1.0 - clamp(length(aPos) / 1000.0, 0.0, 1.0);
}
)";
static const char* GRID_FRAG = R"(
#version 410 core
in  float vFade;
out vec4  fragColor;
void main() {
    fragColor = vec4(0.15, 0.2, 0.35, vFade * 0.4);
}
)";

// ═══════════════════════════════════════════════════════════════
//  Renderer
// ═══════════════════════════════════════════════════════════════

bool Renderer::init(int width, int height) {
    viewWidth = width; viewHeight = height;

    // Compile shaders
    starShader_  = compileShader(STAR_VERT, STAR_FRAG);
    bloomShader_ = compileShader(QUAD_VERT, BLOOM_FRAG);
    postShader_  = compileShader(QUAD_VERT, POST_FRAG);
    gridShader_  = compileShader(GRID_VERT, GRID_FRAG);

    // VAO / VBO for particles
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(ParticleVertex) * 200000,
                 nullptr, GL_DYNAMIC_DRAW);
    // layout 0: position (3f)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex),
                          (void*)offsetof(ParticleVertex, x));
    glEnableVertexAttribArray(0);
    // layout 1: color (4f)
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex),
                          (void*)offsetof(ParticleVertex, r));
    glEnableVertexAttribArray(1);
    // layout 2: size (1f)
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex),
                          (void*)offsetof(ParticleVertex, size));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    createFramebuffers();

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);   // additive for stars
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    cpuBatch_.reserve(100000);
    return true;
}

void Renderer::shutdown() {
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteFramebuffers(1, &fbo_);
    glDeleteFramebuffers(1, &bloomFBO_);
    glDeleteTextures(1, &colorTex_);
    glDeleteTextures(1, &bloomTex_);
    glDeleteRenderbuffers(1, &depthRBO_);
}

void Renderer::resize(int w, int h) {
    viewWidth = w; viewHeight = h;
    glDeleteFramebuffers(1, &fbo_);
    glDeleteFramebuffers(1, &bloomFBO_);
    glDeleteTextures(1, &colorTex_);
    glDeleteTextures(1, &bloomTex_);
    glDeleteRenderbuffers(1, &depthRBO_);
    createFramebuffers();
}

void Renderer::createFramebuffers() {
    auto makeColorFBO = [&](GLuint& fbo, GLuint& tex) {
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, viewWidth, viewHeight,
                     0, GL_RGB, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, tex, 0);
    };

    makeColorFBO(fbo_, colorTex_);
    // Depth renderbuffer for main FBO
    glGenRenderbuffers(1, &depthRBO_);
    glBindRenderbuffer(GL_RENDERBUFFER, depthRBO_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                          viewWidth, viewHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, depthRBO_);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    makeColorFBO(bloomFBO_, bloomTex_);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// ─── Frame begin ─────────────────────────────────────────────
void Renderer::beginFrame() {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, viewWidth, viewHeight);
    glClearColor(0.0f, 0.0f, 0.02f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    cpuBatch_.clear();
}

// ─── Render bodies ───────────────────────────────────────────
void Renderer::renderBodies(const std::vector<Body>& bodies) {
    for (const auto& b : bodies) {
        if (!b.isAlive) continue;
        if (b.type == StellarType::DarkMatter && !showDarkMatter) continue;

        ParticleVertex v;
        v.x = b.position.x; v.y = b.position.y; v.z = b.position.z;
        v.r = b.color.r;    v.g = b.color.g;    v.b = b.color.b;
        v.a = 1.f;
        v.size = pointSizeForBody(b);

        // Tint civilised worlds
        if (b.hasCivilisation()) {
            v.r = v.r * 0.5f + 0.5f;
            v.g = v.g * 0.5f + 0.8f;
            v.b = v.b * 0.5f + 0.5f;
        }

        cpuBatch_.push_back(v);
    }
    flushBatch();
}

// ─── Render supernova flashes ─────────────────────────────────
void Renderer::renderSupernovas(const std::vector<SupernovaEvent>& events) {
    for (const auto& ev : events) {
        float t    = ev.timeToLive / 3.0f;   // 0→1 fade
        float sz   = (1.f - t) * 80.f + 10.f;
        ParticleVertex v;
        v.x = ev.position.x; v.y = ev.position.y; v.z = ev.position.z;
        v.r = 1.f; v.g = 0.8f + t*0.2f; v.b = t;
        v.a = t * 0.9f;
        v.size = sz * particleScale;
        cpuBatch_.push_back(v);
        // Shock ring particles
        for (int i = 0; i < 16; ++i) {
            float ang = i / 16.f * TWO_PI;
            float r   = ev.shockRadius * (1.f - t);
            ParticleVertex sv;
            sv.x = ev.position.x + r*std::cos(ang);
            sv.y = ev.position.y;
            sv.z = ev.position.z + r*std::sin(ang);
            sv.r = 1.f; sv.g = 0.5f; sv.b = 0.f; sv.a = t * 0.6f;
            sv.size = 4.f;
            cpuBatch_.push_back(sv);
        }
    }
    flushBatch();
}

// ─── Accretion disk (ring of particles) ──────────────────────
void Renderer::renderAccretionDisk(const Body& bh) {
    if (!bh.isAlive || !bh.isBlackHole()) return;
    int rings = 80;
    for (int i = 0; i < rings; ++i) {
        float ang  = i / (float)rings * TWO_PI;
        float orbitR = bh.radius * 3.f + bh.schwarzschildRadius() * 1.5f;
        float heat   = (float)i / rings;
        ParticleVertex v;
        v.x = bh.position.x + orbitR * std::cos(ang);
        v.y = bh.position.y + std::sin(ang * 4.f) * orbitR * 0.05f;
        v.z = bh.position.z + orbitR * std::sin(ang);
        v.r = 1.f; v.g = 0.4f + heat*0.4f; v.b = heat * 0.2f;
        v.a = 0.8f;
        v.size = 3.f;
        cpuBatch_.push_back(v);
    }
    flushBatch();
}

// ─── Grid ────────────────────────────────────────────────────
void Renderer::renderGrid() {
    if (!showGrid) return;
    // Simple GL_LINES grid — generate on-the-fly
    std::vector<float> lines;
    float ext = 500.f;
    float step = 50.f;
    for (float x = -ext; x <= ext; x += step) {
        lines.insert(lines.end(), {x, 0, -ext,  x, 0, ext});
        lines.insert(lines.end(), {-ext, 0, x,   ext, 0, x});
    }
    GLuint tmp; glGenBuffers(1, &tmp);
    glBindBuffer(GL_ARRAY_BUFFER, tmp);
    glBufferData(GL_ARRAY_BUFFER, lines.size()*sizeof(float),
                 lines.data(), GL_STATIC_DRAW);
    // ... (bind gridShader_, draw lines) ...
    glDeleteBuffers(1, &tmp);
}

// ─── Flush CPU batch to GPU ───────────────────────────────────
void Renderer::flushBatch() {
    if (cpuBatch_.empty()) return;

    float aspect = (float)viewWidth / (float)viewHeight;
    Mat4 view  = camera.viewMatrix();
    Mat4 proj  = camera.projMatrix(aspect);

    glUseProgram(starShader_);
    glUniformMatrix4fv(glGetUniformLocation(starShader_,"uView"),1,GL_FALSE,view.ptr());
    glUniformMatrix4fv(glGetUniformLocation(starShader_,"uProj"),1,GL_FALSE,proj.ptr());
    glUniform1f(glGetUniformLocation(starShader_,"uBrightness"), starBrightness);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    cpuBatch_.size() * sizeof(ParticleVertex),
                    cpuBatch_.data());
    glDrawArrays(GL_POINTS, 0, (GLint)cpuBatch_.size());
    glBindVertexArray(0);
    cpuBatch_.clear();
}

// ─── Post-process + present ───────────────────────────────────
void Renderer::endFrame() {
    // 1. Bloom bright-pass → bloomFBO
    glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO_);
    glViewport(0,0,viewWidth,viewHeight);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(bloomShader_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTex_);
    glUniform1i(glGetUniformLocation(bloomShader_,"uScene"), 0);
    glUniform1f(glGetUniformLocation(bloomShader_,"uThreshold"),
                postFX.bloomThresh);
    glDrawArrays(GL_TRIANGLES, 0, 3);  // fullscreen triangle

    // 2. Composite → default FBO
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0,0,viewWidth,viewHeight);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(postShader_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTex_);
    glUniform1i(glGetUniformLocation(postShader_,"uScene"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bloomTex_);
    glUniform1i(glGetUniformLocation(postShader_,"uBloom"), 1);
    glUniform1f(glGetUniformLocation(postShader_,"uBloomIntensity"),
                postFX.bloom ? postFX.bloomIntens : 0.f);
    glUniform1i(glGetUniformLocation(postShader_,"uVignette"),
                postFX.vignette ? 1 : 0);
    glUniform1i(glGetUniformLocation(postShader_,"uLensFlare"),
                postFX.lensFlare ? 1 : 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void Renderer::renderHUD(int bodyCount, int civCount,
                         float simTime, float fps) {
    // Placeholder — actual text rendering requires a font atlas
    // (FreeType / stb_truetype); wired up in Engine layer
    (void)bodyCount; (void)civCount; (void)simTime; (void)fps;
}

// ─── Shader compiler ─────────────────────────────────────────
GLuint Renderer::compileShader(const char* vert, const char* frag) {
    auto compile = [](GLenum type, const char* src) -> GLuint {
        GLuint s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[512]; glGetShaderInfoLog(s, 512, nullptr, log);
            fprintf(stderr, "Shader compile error:\n%s\n", log);
        }
        return s;
    };

    GLuint v = compile(GL_VERTEX_SHADER, vert);
    GLuint f = compile(GL_FRAGMENT_SHADER, frag);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glLinkProgram(p);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512]; glGetProgramInfoLog(p, 512, nullptr, log);
        fprintf(stderr, "Shader link error:\n%s\n", log);
    }
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

float Renderer::pointSizeForBody(const Body& b) const {
    float s = 2.f;
    switch (b.type) {
        case StellarType::BlackHole:    s = 12.f; break;
        case StellarType::NeutronStar:  s =  4.f; break;
        case StellarType::WhiteDwarf:   s =  3.f; break;
        case StellarType::RedGiant:     s = std::min(30.f, b.radius); break;
        case StellarType::MainSequence: s = std::clamp(b.luminosity * 2.f, 2.f, 10.f); break;
        case StellarType::GasCloud:     s =  8.f; break;
        default:                        s =  2.f;
    }
    return s * particleScale;
}

} // namespace CosmosEngine
