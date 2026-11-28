#pragma once
// ============================================================
//  CosmosEngine — PhysicsEngine.hpp
//  N-body integrator + star lifecycle + black hole merger
// ============================================================
#include "Body.hpp"
#include "Octree.hpp"
#include <vector>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>

namespace CosmosEngine {

// ── Event fired when a supernova detonates ───────────────────
struct SupernovaEvent {
    Vec3  position;
    float energy;
    float shockRadius;
    float timeToLive;
};

// ── Event for new body spawning ───────────────────────────────
struct SpawnEvent {
    Body body;
};

// ─────────────────────────────────────────────────────────────
class PhysicsEngine {
public:
    // Simulation constants (all in internal units)
    float G           = 1.0f;       // Gravitational constant (scaled)
    float softening   = 0.5f;       // Plummer softening to avoid divergence
    float dt          = 0.016f;     // Time step (seconds per tick → scaled)
    float timeScale   = 1.0f;       // Speed multiplier
    float universeSize= 1000.f;     // Half-width of universe (AU equiv.)
    int   numThreads  = 4;

    // Body list (shared with renderer)
    std::vector<Body> bodies;

    // Events this frame
    std::vector<SupernovaEvent> supernovaEvents;
    std::vector<SpawnEvent>     spawnQueue;

    // ── Lifecycle ─────────────────────────────────────────────
    void init();
    void step();                     // Advance one timestep

    // ── Spawn helpers ─────────────────────────────────────────
    void spawnGalaxy(Vec3 center, float radius,
                     int numStars, float coreBlackHoleMass);
    void spawnBlackHole(Vec3 pos, float mass);
    void spawnNebula(Vec3 center, float radius, int particles);

    // ── Queries ───────────────────────────────────────────────
    int  bodyCount() const { return (int)bodies.size(); }
    Body* findNearestBlackHole(Vec3 pos);

    // ── Callbacks ─────────────────────────────────────────────
    std::function<void(const SupernovaEvent&)> onSupernova;

private:
    BarnesHutTree tree_;
    uint64_t      nextID_ = 1;

    void buildTree();
    void integrateLeapfrog(int start, int end, float dtEff);
    void updateStellarEvolution(float dtMyr);
    void handleMergers();
    void processSupernovas();
    void flushSpawnQueue();

    // Stellar evolution helpers
    void evolveBody(Body& b, float dtMyr);
    void triggerSupernova(int index);
    Body makeRemnant(const Body& progenitor);

    uint64_t newID() { return nextID_++; }
};

} // namespace CosmosEngine
