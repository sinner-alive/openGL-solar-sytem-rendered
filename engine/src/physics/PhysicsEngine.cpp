// ============================================================
//  CosmosEngine — PhysicsEngine.cpp
// ============================================================
#include "physics/PhysicsEngine.hpp"
#include <algorithm>
#include <cmath>
#include <thread>
#include <vector>

namespace CosmosEngine {

// ─────────────────────────────────────────────────────────────
void PhysicsEngine::init() {
    bodies.clear();
    bodies.reserve(50000);
}

// ─── Main step ───────────────────────────────────────────────
void PhysicsEngine::step() {
    flushSpawnQueue();

    float dtEff = dt * timeScale;
    float dtMyr = dtEff * 0.001f;   // Convert to Myr (game-scaled)

    // 1. Build Barnes-Hut octree
    buildTree();

    // 2. Compute accelerations (multithreaded)
    int n = (int)bodies.size();
    int chunk = std::max(1, n / numThreads);

    std::vector<std::thread> threads;
    for (int t = 0; t < numThreads; ++t) {
        int start = t * chunk;
        int end   = (t == numThreads-1) ? n : start + chunk;
        threads.emplace_back([=]() {
            for (int i = start; i < end; ++i) {
                if (!bodies[i].isAlive) continue;
                bodies[i].accel = tree_.computeAcceleration(
                                      i, bodies, G, softening);
            }
        });
    }
    for (auto& th : threads) th.join();

    // 3. Leapfrog integration (all alive bodies)
    for (int t = 0; t < numThreads; ++t) {
        int start = t * chunk;
        int end   = (t == numThreads-1) ? n : start + chunk;
        threads.emplace_back([=]() {
            integrateLeapfrog(start, end, dtEff);
        });
    }
    threads.clear();
    for (int i = 0; i < n; ++i) {
        if (!bodies[i].isAlive) continue;
        // v(t+½) → v(t+1)
        bodies[i].velocity += bodies[i].accel * (0.5f * dtEff);
    }

    // 4. Stellar evolution
    updateStellarEvolution(dtMyr);

    // 5. Handle mergers
    handleMergers();

    // 6. Process supernova shockwaves
    processSupernovas();

    // 7. Remove dead bodies (keep list compact)
    bodies.erase(std::remove_if(bodies.begin(), bodies.end(),
        [](const Body& b){ return !b.isAlive && b.isMerging; }),
        bodies.end());
}

// ─── Barnes-Hut tree build ────────────────────────────────────
void PhysicsEngine::buildTree() {
    tree_.build(bodies, universeSize);
}

// ─── Leapfrog ────────────────────────────────────────────────
void PhysicsEngine::integrateLeapfrog(int start, int end, float dtEff) {
    for (int i = start; i < end; ++i) {
        Body& b = bodies[i];
        if (!b.isAlive) continue;
        // Kick: v(t-½) → v(t+½)
        b.velocity += b.accel * (0.5f * dtEff);
        // Drift: x(t) → x(t+1)
        b.position += b.velocity * dtEff;
    }
}

// ─── Stellar evolution ────────────────────────────────────────
void PhysicsEngine::updateStellarEvolution(float dtMyr) {
    for (int i = 0; i < (int)bodies.size(); ++i) {
        if (!bodies[i].isAlive) continue;
        evolveBody(bodies[i], dtMyr);
    }
}

void PhysicsEngine::evolveBody(Body& b, float dtMyr) {
    b.age += dtMyr;

    switch (b.type) {
    case StellarType::GasCloud:
        // Collapse when dense enough
        if (b.mass > 0.08f) {   // sub-stellar mass threshold
            b.type = StellarType::Protostar;
            b.temperature = 3000.f;
        }
        break;

    case StellarType::Protostar:
        b.temperature += 100.f * dtMyr;
        if (b.temperature > 7000.f || b.age > 1.f) {
            b.type        = StellarType::MainSequence;
            b.temperature = 5778.f * std::pow(b.mass, 0.505f);
            b.luminosity  = std::pow(b.mass, 3.5f);
            // Lifespan ∝ M / L  → M / M^3.5 = M^-2.5
            b.lifespan    = 10000.f * std::pow(b.mass, -2.5f);
        }
        break;

    case StellarType::MainSequence:
        if (b.age >= b.lifespan) {
            if (b.mass < 0.5f) {
                // Low-mass → white dwarf directly
                b.type        = StellarType::WhiteDwarf;
                b.temperature = 25000.f;
                b.radius     *= 0.01f;
            } else if (b.mass < 8.f) {
                b.type        = StellarType::RedGiant;
                b.temperature = 3500.f;
                b.radius     *= 50.f;
                b.luminosity *= 1000.f;
                b.age         = 0.f;
                b.lifespan    = 500.f;
            } else {
                // Massive → supernova!
                triggerSupernova((int)(&b - bodies.data()));
            }
        }
        break;

    case StellarType::RedGiant:
        if (b.age >= b.lifespan) {
            if (b.mass < 8.f) {
                b.type        = StellarType::WhiteDwarf;
                b.temperature = 20000.f;
                b.radius     *= 0.01f;
                b.mass       *= 0.6f;
            } else {
                triggerSupernova((int)(&b - bodies.data()));
            }
        }
        break;

    case StellarType::WhiteDwarf:
        // Cool over billions of years
        b.temperature -= 0.001f * dtMyr;
        b.temperature  = std::max(b.temperature, 2700.f);
        break;

    case StellarType::NeutronStar:
        // Stable
        break;

    case StellarType::BlackHole:
        // Hawking radiation (negligible for stellar-mass BHs, cosmetic)
        break;

    default: break;
    }

    b.refreshColor();
}

// ─── Supernova ────────────────────────────────────────────────
void PhysicsEngine::triggerSupernova(int index) {
    Body& b = bodies[index];

    SupernovaEvent ev;
    ev.position    = b.position;
    ev.energy      = b.mass * 1e6f;
    ev.shockRadius = b.radius * 100.f;
    ev.timeToLive  = 3.0f;     // seconds of visual
    supernovaEvents.push_back(ev);

    if (onSupernova) onSupernova(ev);

    // Kick nearby bodies outward (shockwave impulse)
    float blastR = 50.f * b.radius;
    for (auto& other : bodies) {
        if (!other.isAlive || &other == &b) continue;
        Vec3  d  = other.position - b.position;
        float r2 = d.lengthSq();
        if (r2 < blastR * blastR) {
            float r    = std::sqrt(r2);
            float kick = ev.energy / (r2 + 1.f) * 0.001f;
            other.velocity += d.normalized() * kick;
        }
    }

    // Replace with remnant
    Body remnant = makeRemnant(b);
    b             = remnant;          // overwrite in-place
}

Body PhysicsEngine::makeRemnant(const Body& p) {
    Body r;
    r.position    = p.position;
    r.velocity    = p.velocity;
    r.mass        = p.mass * 0.3f;
    r.id          = p.id;
    r.isAlive     = true;

    if (p.mass >= 25.f) {
        r.type        = StellarType::BlackHole;
        r.mass        = p.mass * 0.8f;
        r.radius      = r.schwarzschildRadius();
        r.temperature = 0.f;
    } else {
        r.type        = StellarType::NeutronStar;
        r.radius      = 0.00001f;     // ~10 km in AU
        r.temperature = 1e6f;
    }
    r.refreshColor();
    return r;
}

// ─── Mergers ─────────────────────────────────────────────────
void PhysicsEngine::handleMergers() {
    for (int i = 0; i < (int)bodies.size(); ++i) {
        Body& a = bodies[i];
        if (!a.isAlive) continue;

        for (int j = i+1; j < (int)bodies.size(); ++j) {
            Body& b = bodies[j];
            if (!b.isAlive) continue;

            float dist = Vec3::distance(a.position, b.position);
            float mergeR = (a.radius + b.radius) * 0.1f;
            if (mergeR < 0.01f) mergeR = 0.01f;

            if (dist < mergeR) {
                // Conserve momentum; absorb smaller into larger
                Body& big   = (a.mass >= b.mass) ? a : b;
                Body& small = (a.mass >= b.mass) ? b : a;

                big.velocity = (big.velocity * big.mass +
                                small.velocity * small.mass) /
                               (big.mass + small.mass);
                big.mass    += small.mass;
                big.radius   = std::cbrt(big.radius*big.radius*big.radius +
                                         small.radius*small.radius*small.radius);
                big.refreshColor();
                small.isAlive   = false;
                small.isMerging = true;
            }
        }
    }
}

// ─── Supernova age-out ────────────────────────────────────────
void PhysicsEngine::processSupernovas() {
    for (auto& ev : supernovaEvents)
        ev.timeToLive -= dt * timeScale;

    supernovaEvents.erase(
        std::remove_if(supernovaEvents.begin(), supernovaEvents.end(),
            [](const SupernovaEvent& e){ return e.timeToLive <= 0.f; }),
        supernovaEvents.end());
}

// ─── Spawn queue flush ────────────────────────────────────────
void PhysicsEngine::flushSpawnQueue() {
    for (auto& ev : spawnQueue) {
        ev.body.id = newID();
        bodies.push_back(ev.body);
    }
    spawnQueue.clear();
}

// ═══════════════════════════════════════════════════════════════
//  Galaxy spawn
// ═══════════════════════════════════════════════════════════════
void PhysicsEngine::spawnGalaxy(Vec3 center, float radius,
                                int numStars, float coreBlackHoleMass)
{
    // Central black hole
    {
        Body bh;
        bh.position    = center;
        bh.mass        = coreBlackHoleMass;
        bh.type        = StellarType::BlackHole;
        bh.radius      = bh.schwarzschildRadius();
        bh.id          = newID();
        bh.refreshColor();
        bodies.push_back(bh);
    }

    // Stars in a rotating disk (spiral)
    float arms    = 2.f;
    float spread  = 0.3f;
    for (int i = 0; i < numStars; ++i) {
        float r       = randFloat(2.f, radius);
        float armAng  = (float(i % (int)(numStars/arms)) / (numStars/arms)) * TWO_PI;
        float angle   = armAng + (r / radius) * TWO_PI * 1.5f + randFloat(-spread, spread);
        float height  = randFloat(-radius*0.05f, radius*0.05f);

        Body star;
        star.position = center + Vec3{
            r * std::cos(angle),
            height,
            r * std::sin(angle)
        };

        // Circular velocity for stable orbit
        float vcir    = std::sqrt(G * coreBlackHoleMass / r);
        star.velocity = Vec3{
            -vcir * std::sin(angle) + randFloat(-0.05f, 0.05f) * vcir,
             randFloat(-0.02f, 0.02f) * vcir,
             vcir * std::cos(angle) + randFloat(-0.05f, 0.05f) * vcir
        };

        // Mass distribution (IMF)
        float u   = randFloat();
        star.mass = 0.1f * std::pow(u, -0.5f);        // Salpeter-ish
        star.mass = std::clamp(star.mass, 0.1f, 50.f);
        star.type = (star.mass < 0.08f) ? StellarType::GasCloud
                                        : StellarType::MainSequence;
        star.temperature = 5778.f * std::pow(star.mass, 0.505f);
        star.luminosity  = std::pow(star.mass, 3.5f);
        star.lifespan    = 10000.f * std::pow(star.mass, -2.5f);
        star.radius      = std::pow(star.mass, 0.8f);
        star.age         = randFloat(0.f, star.lifespan * 0.3f); // pre-age
        star.id          = newID();
        star.refreshColor();
        bodies.push_back(star);
    }

    // Dark matter halo (invisible mass for stable outer rotation)
    int dmCount = numStars / 5;
    for (int i = 0; i < dmCount; ++i) {
        Body dm;
        dm.position = center + randOnSphere(radius * randFloat(0.5f, 3.f));
        dm.velocity = {};
        dm.mass     = coreBlackHoleMass * 0.1f;
        dm.type     = StellarType::DarkMatter;
        dm.isAlive  = true;
        dm.id       = newID();
        bodies.push_back(dm);
    }
}

// ─── Spawn single black hole ──────────────────────────────────
void PhysicsEngine::spawnBlackHole(Vec3 pos, float mass) {
    Body bh;
    bh.position = pos;
    bh.mass     = mass;
    bh.type     = StellarType::BlackHole;
    bh.radius   = bh.schwarzschildRadius();
    bh.id       = newID();
    bh.refreshColor();
    bodies.push_back(bh);
}

// ─── Spawn nebula ────────────────────────────────────────────
void PhysicsEngine::spawnNebula(Vec3 center, float radius, int particles) {
    for (int i = 0; i < particles; ++i) {
        Body p;
        p.position = center + randOnSphere(radius * randFloat(0.f, 1.f));
        p.velocity = randOnSphere(randFloat(0.f, 0.01f));
        p.mass     = randFloat(0.001f, 0.1f);
        p.type     = StellarType::GasCloud;
        p.temperature = randFloat(50.f, 300.f);
        p.radius   = randFloat(0.1f, 1.f);
        p.id       = newID();
        p.refreshColor();
        bodies.push_back(p);
    }
}

// ─── Nearest black hole query ────────────────────────────────
Body* PhysicsEngine::findNearestBlackHole(Vec3 pos) {
    Body* nearest = nullptr;
    float bestD   = 1e30f;
    for (auto& b : bodies) {
        if (!b.isAlive || !b.isBlackHole()) continue;
        float d = Vec3::distance(b.position, pos);
        if (d < bestD) { bestD = d; nearest = &b; }
    }
    return nearest;
}

} // namespace CosmosEngine
