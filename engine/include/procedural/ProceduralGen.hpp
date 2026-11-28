#pragma once
// ============================================================
//  CosmosEngine — ProceduralGen.hpp
//  Perlin noise, galaxy placement, planet systems
// ============================================================
#include "utils/MathUtils.hpp"
#include <vector>
#include <cstdint>

namespace CosmosEngine {

// ─── Perlin Noise (3-D, smooth) ───────────────────────────────
class PerlinNoise {
public:
    explicit PerlinNoise(uint32_t seed = 42);

    float noise(float x, float y, float z) const;
    float fractal(float x, float y, float z,
                  int octaves  = 6,
                  float persist= 0.5f,
                  float lacun  = 2.0f) const;
private:
    int p_[512];
    static float fade(float t);
    static float lerp(float a, float b, float t);
    static float grad(int h, float x, float y, float z);
};

// ─── Galaxy descriptor ────────────────────────────────────────
struct GalaxyDesc {
    Vec3  center;
    float radius;
    int   numStars;
    float blackHoleMass;
    float rotationSpeed;
    enum class Shape { Spiral, Elliptical, Irregular } shape;
};

// ─── Universe layout generator ───────────────────────────────
class ProceduralGen {
public:
    explicit ProceduralGen(uint32_t seed = 0xDEADBEEF);

    // Generate galaxy positions using large-scale structure
    std::vector<GalaxyDesc> generateUniverse(
        float universeRadius,
        int   numGalaxies,
        float minSeparation = 200.f);

    // Generate planetary system around a star
    struct PlanetDesc {
        float   orbitRadius;
        float   mass;
        bool    habitable;
        Color   atmosphereColor;
    };
    std::vector<PlanetDesc> generatePlanetSystem(float starMass, float starLum);

    // Large-scale structure: filaments + voids using Perlin
    Vec3 sampleFilament(float t) const;

    float densityAt(Vec3 pos) const;

private:
    PerlinNoise noise_;
    uint32_t    seed_;

    bool tooClose(const Vec3& pos,
                  const std::vector<GalaxyDesc>& existing,
                  float minDist) const;
};

} // namespace CosmosEngine
