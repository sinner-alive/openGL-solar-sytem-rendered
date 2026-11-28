#pragma once
// ============================================================
//  CosmosEngine — Engine.hpp
//  Top-level orchestrator
// ============================================================
#include "physics/PhysicsEngine.hpp"
#include "rendering/Renderer.hpp"
#include "ai/AIEngine.hpp"
#include "procedural/ProceduralGen.hpp"
#include <string>
#include <vector>
#include <deque>

// Forward-declare OS window handle
struct GLFWwindow;

namespace CosmosEngine {

// ── Simulation mode ──────────────────────────────────────────
enum class SimMode {
    Galaxy,         // Default: galaxy cluster
    BlackHoleDemo,  // Showcase BH mergers
    CivilisationDemo
};

// ─────────────────────────────────────────────────────────────
class Engine {
public:
    Engine();
    ~Engine();

    void init(int width, int height, const char* title);
    void run();    // blocks until window closed
    void quit();

    // ── Expose sub-systems for external config ────────────────
    PhysicsEngine& physics()    { return physics_; }
    Renderer&      renderer()   { return renderer_; }
    AIEngine&      ai()         { return ai_; }

private:
    // ── Sub-systems ───────────────────────────────────────────
    PhysicsEngine  physics_;
    Renderer       renderer_;
    AIEngine       ai_;
    ProceduralGen  procGen_;

    // ── Window ────────────────────────────────────────────────
    GLFWwindow* window_ = nullptr;
    int  winW_ = 1600, winH_ = 900;
    bool running_ = false;

    // ── Timing ────────────────────────────────────────────────
    double lastTime_  = 0.0;
    double simTime_   = 0.0;
    float  fps_       = 0.f;
    int    frameCount_= 0;
    double fpsTimer_  = 0.0;

    // ── HUD / events ──────────────────────────────────────────
    std::deque<std::string> eventLog_;  // rolling 10-entry log
    SimMode currentMode_ = SimMode::Galaxy;

    // ── Input state ───────────────────────────────────────────
    struct MouseState {
        double lastX = 0, lastY = 0;
        bool   leftDown = false;
        bool   rightDown= false;
    } mouse_;

    // ── Scene setup ───────────────────────────────────────────
    void setupScene(SimMode mode);
    void setupGalaxyScene();
    void setupBlackHoleScene();
    void setupCivilisationScene();

    // ── Per-frame ─────────────────────────────────────────────
    void update(float dt);
    void render();
    void renderHUDOverlay();

    // ── GLFW callbacks (static → forward to instance) ─────────
    static void cbFramebufferSize(GLFWwindow*, int w, int h);
    static void cbMouseButton(GLFWwindow*, int btn, int action, int mods);
    static void cbMouseMove(GLFWwindow*, double x, double y);
    static void cbScroll(GLFWwindow*, double dx, double dy);
    static void cbKey(GLFWwindow*, int key, int scancode, int action, int mods);

    void onKey(int key, int action);
    void onMouseButton(int btn, int action);
    void onMouseMove(double x, double y);
    void onScroll(double dy);

    void logEvent(const std::string& msg);
};

} // namespace CosmosEngine
