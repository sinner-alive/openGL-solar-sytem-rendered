#pragma once
// ============================================================
//  CosmosEngine — Renderer.hpp
//  OpenGL 4.1 (macOS Core Profile) particle + post-process
// ============================================================
#include "Camera.hpp"
#include "physics/Body.hpp"
#include "physics/PhysicsEngine.hpp"
#include <vector>
#include <string>

// Forward-declare to avoid including GL headers in .hpp
typedef unsigned int GLuint;
typedef int          GLint;

namespace CosmosEngine {

// ── Vertex for GPU particle batch ────────────────────────────
struct ParticleVertex {
    float x, y, z;       // position
    float r, g, b, a;    // color
    float size;           // point size
};

// ── Post-process effects ──────────────────────────────────────
struct PostFXConfig {
    bool  bloom       = true;
    float bloomThresh = 0.8f;
    float bloomIntens = 1.2f;
    bool  motionBlur  = false;
    float motionBlurAmt = 0.2f;
    bool  lensFlare   = true;
    bool  vignette    = true;
};

// ──────────────────────────────────────────────────────────────
class Renderer {
public:
    Camera      camera;
    PostFXConfig postFX;

    // ── Init / shutdown ───────────────────────────────────────
    bool init(int width, int height);
    void shutdown();
    void resize(int w, int h);

    // ── Frame ─────────────────────────────────────────────────
    void beginFrame();
    void renderBodies(const std::vector<Body>& bodies);
    void renderSupernovas(const std::vector<SupernovaEvent>& events);
    void renderAccretionDisk(const Body& bh);
    void renderBlackHoleLensing(const Body& bh);
    void renderGrid();
    void endFrame();                // applies post-process + present

    // ── HUD ───────────────────────────────────────────────────
    void renderHUD(int bodyCount, int civCount,
                   float simTime, float fps);

    // ── Settings ──────────────────────────────────────────────
    float starBrightness  = 1.0f;
    float particleScale   = 1.0f;
    bool  showDarkMatter  = false;
    bool  showGrid        = false;
    int   viewWidth  = 1600;
    int   viewHeight = 900;

private:
    // ── GL objects ────────────────────────────────────────────
    GLuint vao_      = 0, vbo_      = 0;
    GLuint fbo_      = 0, colorTex_ = 0, depthRBO_ = 0;
    GLuint bloomFBO_ = 0, bloomTex_ = 0;

    // ── Shader programs ───────────────────────────────────────
    GLuint starShader_      = 0;
    GLuint postShader_      = 0;
    GLuint bloomShader_     = 0;
    GLuint lensShader_      = 0;
    GLuint gridShader_      = 0;

    std::vector<ParticleVertex> cpuBatch_;

    // ── Internal helpers ──────────────────────────────────────
    GLuint compileShader(const char* vert, const char* frag);
    void   createFramebuffers();
    void   flushBatch();
    float  pointSizeForBody(const Body& b) const;
};

} // namespace CosmosEngine
