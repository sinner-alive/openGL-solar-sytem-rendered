#pragma once
// ============================================================
//  CosmosEngine — Body.hpp
//  Core data structure for every simulated object
// ============================================================
#include "utils/MathUtils.hpp"
#include <cstdint>
#include <string>

namespace CosmosEngine {

// ── Stellar classification ───────────────────────────────────
enum class StellarType : uint8_t {
    GasCloud,
    Protostar,
    MainSequence,
    SubGiant,
    RedGiant,
    WhiteDwarf,
    NeutronStar,
    BlackHole,
    Planet,
    DarkMatter,   // invisible, gravitational only
    Particle      // generic (galaxy dust / nebula)
};

// ── Civilization state ────────────────────────────────────────
enum class CivState : uint8_t {
    None,
    Emerging,
    Spacefaring,
    Interstellar,
    Dying
};

// ── The Body ──────────────────────────────────────────────────
struct Body {
    // ── Kinematics ──
    Vec3  position  {};
    Vec3  velocity  {};
    Vec3  accel     {};          // accumulated this frame, reset each step

    // ── Physical ──
    float mass      = 1.0f;      // kg (internally scaled)
    float radius    = 1.0f;      // AU or arbitrary units
    float density   = 1.0f;

    // ── Stellar ──
    StellarType type         = StellarType::Particle;
    float       temperature  = 5778.f;   // Kelvin (solar default)
    float       luminosity   = 1.0f;     // solar luminosities
    float       age          = 0.f;      // Myr
    float       lifespan     = 10000.f;  // Myr (10 Gyr for sun-like)
    bool        isAlive      = true;

    // ── Visuals ──
    Color       color        {};
    float       glowRadius   = 1.f;

    // ── AI Civilisation ──
    CivState    civState     = CivState::None;
    float       techLevel    = 0.f;
    float       population   = 0.f;   // billions
    uint32_t    civID        = 0;     // 0 = no civ

    // ── Utility ──
    uint64_t    id           = 0;
    bool        isMerging    = false;

    // ── Helpers ──
    bool isBlackHole()    const { return type == StellarType::BlackHole; }
    bool isStar()         const {
        return type == StellarType::MainSequence ||
               type == StellarType::RedGiant     ||
               type == StellarType::Protostar    ||
               type == StellarType::SubGiant;
    }
    bool hasCivilisation()const { return civState != CivState::None; }

    // Schwarzschild radius (in sim units); valid for black holes
    float schwarzschildRadius() const {
        // r_s = 2GM/c²   — using scaled G & c
        constexpr float G_SIM = 1.0f;
        constexpr float c_SIM = 300.0f;
        return 2.f * G_SIM * mass / (c_SIM * c_SIM);
    }

    // Update color from temperature
    void refreshColor() {
        color = Color::fromTemperature(temperature);
        if (isBlackHole())    color = {0.f, 0.f, 0.f, 1.f};
        if (type == StellarType::NeutronStar) color = {0.7f, 0.9f, 1.f};
        if (type == StellarType::WhiteDwarf)  color = {0.9f, 0.95f, 1.f};
    }
};

} // namespace CosmosEngine
