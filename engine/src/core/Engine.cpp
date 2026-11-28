// ============================================================
//  CosmosEngine — Engine.cpp
// ============================================================
#include "core/Engine.hpp"
#include <GLFW/glfw3.h>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace CosmosEngine {

// ─── Singleton access via GLFW user pointer ──────────────────
static Engine* gInstance = nullptr;

Engine::Engine()  { gInstance = this; }
Engine::~Engine() { if (window_) glfwDestroyWindow(window_); glfwTerminate(); }

// ═══════════════════════════════════════════════════════════════
//  Init
// ═══════════════════════════════════════════════════════════════
void Engine::init(int width, int height, const char* title) {
    winW_ = width; winH_ = height;

    // ── GLFW ─────────────────────────────────────────────────
    if (!glfwInit())
        throw std::runtime_error("GLFW init failed");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE,        GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);   // macOS
    glfwWindowHint(GLFW_SAMPLES, 4);                          // MSAA

    window_ = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!window_) throw std::runtime_error("Window creation failed");

    glfwSetWindowUserPointer(window_, this);
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);   // vsync

    // ── Callbacks ─────────────────────────────────────────────
    glfwSetFramebufferSizeCallback(window_, cbFramebufferSize);
    glfwSetMouseButtonCallback    (window_, cbMouseButton);
    glfwSetCursorPosCallback      (window_, cbMouseMove);
    glfwSetScrollCallback         (window_, cbScroll);
    glfwSetKeyCallback            (window_, cbKey);

    // ── Sub-systems ───────────────────────────────────────────
    renderer_.init(width, height);
    physics_.init();
    ai_.init();

    // Event callbacks
    physics_.onSupernova = [this](const SupernovaEvent& ev) {
        logEvent("💥 Supernova at ("
            + std::to_string((int)ev.position.x) + ", "
            + std::to_string((int)ev.position.y) + ", "
            + std::to_string((int)ev.position.z) + ")");
    };
    ai_.onEvent = [this](const std::string& msg) { logEvent(msg); };

    // ── Scene ─────────────────────────────────────────────────
    setupScene(currentMode_);

    lastTime_ = glfwGetTime();
    std::cout << "[Engine] Initialised. Bodies: " << physics_.bodyCount() << "\n";
}

// ═══════════════════════════════════════════════════════════════
//  Main loop
// ═══════════════════════════════════════════════════════════════
void Engine::run() {
    running_ = true;
    while (running_ && !glfwWindowShouldClose(window_)) {
        double now = glfwGetTime();
        float  dt  = (float)(now - lastTime_);
        lastTime_  = now;
        dt = std::min(dt, 0.05f);   // cap at 50 ms

        // FPS counter
        fpsTimer_  += dt;
        frameCount_++;
        if (fpsTimer_ >= 0.5) {
            fps_       = frameCount_ / (float)fpsTimer_;
            fpsTimer_  = 0;
            frameCount_= 0;
        }
        simTime_ += dt;

        glfwPollEvents();
        renderer_.camera.update(dt);
        update(dt);
        render();
        glfwSwapBuffers(window_);
    }
}

void Engine::quit() { running_ = false; }

// ═══════════════════════════════════════════════════════════════
//  Update
// ═══════════════════════════════════════════════════════════════
void Engine::update(float dt) {
    physics_.dt = dt;
    physics_.step();
    ai_.step(physics_.bodies, dt * physics_.timeScale * 0.01f);
}

// ═══════════════════════════════════════════════════════════════
//  Render
// ═══════════════════════════════════════════════════════════════
void Engine::render() {
    renderer_.beginFrame();

    if (renderer_.showGrid) renderer_.renderGrid();

    renderer_.renderBodies(physics_.bodies);
    renderer_.renderSupernovas(physics_.supernovaEvents);

    // Accretion disks on all black holes
    for (const auto& b : physics_.bodies)
        if (b.isBlackHole() && b.isAlive)
            renderer_.renderAccretionDisk(b);

    renderer_.endFrame();
    renderHUDOverlay();
}

// ─── Simple terminal HUD (replace with ImGui for full GUI) ───
void Engine::renderHUDOverlay() {
    // Update title bar with live stats
    std::ostringstream title;
    title << "CosmosEngine  |  "
          << physics_.bodyCount() << " bodies  |  "
          << ai_.civs.size() << " civs  |  "
          << std::fixed << std::setprecision(1) << fps_ << " fps"
          << "  |  Time ×" << physics_.timeScale;
    glfwSetWindowTitle(window_, title.str().c_str());
}

// ═══════════════════════════════════════════════════════════════
//  Scene setup
// ═══════════════════════════════════════════════════════════════
void Engine::setupScene(SimMode mode) {
    physics_.bodies.clear();
    ai_.civs.clear();

    switch (mode) {
        case SimMode::Galaxy:           setupGalaxyScene();       break;
        case SimMode::BlackHoleDemo:    setupBlackHoleScene();    break;
        case SimMode::CivilisationDemo: setupCivilisationScene(); break;
    }
}

void Engine::setupGalaxyScene() {
    logEvent("🌌 Generating galaxy cluster...");

    // Use procedural gen to place galaxies
    auto descs = procGen_.generateUniverse(800.f, 4, 200.f);

    for (const auto& g : descs) {
        physics_.spawnGalaxy(g.center, g.radius,
                              g.numStars, g.blackHoleMass);
    }

    // A few nebulae
    physics_.spawnNebula({100, 50, -200}, 40.f, 500);
    physics_.spawnNebula({-300, -20, 100}, 60.f, 800);

    renderer_.camera.position = {0, 300, 900};
    renderer_.camera.target   = {0, 0, 0};
    logEvent("✅ Galaxy cluster ready. " +
             std::to_string(physics_.bodyCount()) + " bodies.");
}

void Engine::setupBlackHoleScene() {
    logEvent("🕳️ Black hole collision demo...");
    physics_.spawnBlackHole({ -100, 0, 0 }, 500.f);
    physics_.spawnBlackHole({  100, 0, 0 }, 500.f);
    physics_.bodies[0].velocity = { 0.5f, 0, 0.1f };
    physics_.bodies[1].velocity = {-0.5f, 0,-0.1f };
    // Surrounding star cluster
    physics_.spawnGalaxy({0,0,0}, 200.f, 800, 500.f);
    renderer_.camera.position = {0, 100, 400};
    renderer_.camera.target   = {0, 0, 0};
}

void Engine::setupCivilisationScene() {
    logEvent("🤖 Civilisation sim starting...");
    physics_.spawnGalaxy({0,0,0}, 150.f, 500, 300.f);

    // Seed several planets manually
    for (int i = 0; i < 10; ++i) {
        Body planet;
        planet.position = randInDisk(80.f);
        planet.mass     = 1.f;
        planet.type     = StellarType::Planet;
        planet.temperature = 280.f;
        planet.radius   = 0.5f;
        planet.id       = 100000 + i;
        planet.color    = {0.3f, 0.6f, 0.9f};
        physics_.bodies.push_back(planet);

        // Seed a civ on first few planets
        if (i < 5) ai_.spawnCiv((int)physics_.bodies.size()-1, physics_.bodies);
    }
    renderer_.camera.position = {0, 80, 200};
    renderer_.camera.target   = {0, 0, 0};
}

// ═══════════════════════════════════════════════════════════════
//  Event log
// ═══════════════════════════════════════════════════════════════
void Engine::logEvent(const std::string& msg) {
    std::cout << "[Event] " << msg << "\n";
    eventLog_.push_back(msg);
    if (eventLog_.size() > 10) eventLog_.pop_front();
}

// ═══════════════════════════════════════════════════════════════
//  Input
// ═══════════════════════════════════════════════════════════════
void Engine::onKey(int key, int action) {
    if (action != 1 && action != 2) return;  // PRESS or REPEAT

    switch (key) {
        case 256: quit(); break;                    // ESC
        case 32:  physics_.timeScale = physics_.timeScale > 0.1f ? 0.f : 1.f; break; // SPACE: pause
        case 265: physics_.timeScale *= 2.f; break; // UP: speed up
        case 264: physics_.timeScale *= 0.5f; break;// DOWN: slow
        case 71:  renderer_.showGrid = !renderer_.showGrid; break;       // G: grid
        case 68:  renderer_.showDarkMatter = !renderer_.showDarkMatter; break; // D
        case 49: setupScene(SimMode::Galaxy);           currentMode_=SimMode::Galaxy; break;
        case 50: setupScene(SimMode::BlackHoleDemo);    currentMode_=SimMode::BlackHoleDemo; break;
        case 51: setupScene(SimMode::CivilisationDemo); currentMode_=SimMode::CivilisationDemo; break;
        case 66: renderer_.postFX.bloom = !renderer_.postFX.bloom; break; // B
        case 82: setupScene(currentMode_); break;      // R: reset
        case 70: {                                     // F: fly to nearest BH
            Body* bh = physics_.findNearestBlackHole(renderer_.camera.target);
            if (bh) renderer_.camera.flyTo(bh->position + Vec3{0, 20, 60}, 2.f);
            break;
        }
    }
}

void Engine::onMouseButton(int btn, int action) {
    if (btn == 0) mouse_.leftDown  = (action == 1);
    if (btn == 1) mouse_.rightDown = (action == 1);
}

void Engine::onMouseMove(double x, double y) {
    float dx = (float)(x - mouse_.lastX);
    float dy = (float)(y - mouse_.lastY);
    mouse_.lastX = x; mouse_.lastY = y;

    if (mouse_.leftDown)  renderer_.camera.orbit(dx, dy);
    if (mouse_.rightDown) renderer_.camera.pan(dx, dy);
}

void Engine::onScroll(double dy) {
    renderer_.camera.zoom((float)dy * 5.f);
}

// ─── GLFW callback forwarders ─────────────────────────────────
void Engine::cbFramebufferSize(GLFWwindow* w, int wd, int ht) {
    auto* e = static_cast<Engine*>(glfwGetWindowUserPointer(w));
    e->renderer_.resize(wd, ht);
}
void Engine::cbMouseButton(GLFWwindow* w, int btn, int action, int) {
    static_cast<Engine*>(glfwGetWindowUserPointer(w))->onMouseButton(btn, action);
}
void Engine::cbMouseMove(GLFWwindow* w, double x, double y) {
    static_cast<Engine*>(glfwGetWindowUserPointer(w))->onMouseMove(x, y);
}
void Engine::cbScroll(GLFWwindow* w, double, double dy) {
    static_cast<Engine*>(glfwGetWindowUserPointer(w))->onScroll(dy);
}
void Engine::cbKey(GLFWwindow* w, int key, int, int action, int) {
    static_cast<Engine*>(glfwGetWindowUserPointer(w))->onKey(key, action);
}

} // namespace CosmosEngine
