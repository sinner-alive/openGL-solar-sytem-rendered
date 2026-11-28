// ============================================================
//  CosmosEngine — ProceduralGen.cpp
// ============================================================
#include "procedural/ProceduralGen.hpp"
#include <algorithm>
#include <numeric>

namespace CosmosEngine {

// ═══════════════════════════════════════════════════════════════
//  Perlin Noise
// ═══════════════════════════════════════════════════════════════
PerlinNoise::PerlinNoise(uint32_t seed) {
    std::iota(p_, p_ + 256, 0);
    // Shuffle with seeded LCG
    uint32_t s = seed;
    for (int i = 255; i > 0; --i) {
        s = s * 1664525u + 1013904223u;
        int j = (int)(s >> 16) % (i + 1);
        std::swap(p_[i], p_[j]);
    }
    for (int i = 0; i < 256; ++i) p_[i + 256] = p_[i];
}

float PerlinNoise::fade(float t) { return t*t*t*(t*(t*6-15)+10); }
float PerlinNoise::lerp(float a, float b, float t) { return a + t*(b-a); }

float PerlinNoise::grad(int h, float x, float y, float z) {
    int c = h & 15;
    float u = c < 8 ? x : y;
    float v = c < 4 ? y : (c==12||c==14 ? x : z);
    return ((c&1)?-u:u) + ((c&2)?-v:v);
}

float PerlinNoise::noise(float x, float y, float z) const {
    int X = (int)std::floor(x) & 255;
    int Y = (int)std::floor(y) & 255;
    int Z = (int)std::floor(z) & 255;
    x -= std::floor(x); y -= std::floor(y); z -= std::floor(z);
    float u=fade(x), v=fade(y), w=fade(z);
    int A=p_[X]+Y, AA=p_[A]+Z, AB=p_[A+1]+Z;
    int B=p_[X+1]+Y, BA=p_[B]+Z, BB=p_[B+1]+Z;
    return lerp(w,
        lerp(v,
            lerp(u, grad(p_[AA],x,y,z),   grad(p_[BA],x-1,y,z)),
            lerp(u, grad(p_[AB],x,y-1,z), grad(p_[BB],x-1,y-1,z))),
        lerp(v,
            lerp(u, grad(p_[AA+1],x,y,z-1),   grad(p_[BA+1],x-1,y,z-1)),
            lerp(u, grad(p_[AB+1],x,y-1,z-1), grad(p_[BB+1],x-1,y-1,z-1))));
}

float PerlinNoise::fractal(float x, float y, float z,
                           int octaves, float persist, float lacun) const {
    float val=0, amp=1, maxAmp=0, freq=1;
    for (int o=0; o<octaves; ++o) {
        val   += noise(x*freq, y*freq, z*freq) * amp;
        maxAmp += amp;
        amp   *= persist;
        freq  *= lacun;
    }
    return val / maxAmp;
}

// ═══════════════════════════════════════════════════════════════
//  ProceduralGen
// ═══════════════════════════════════════════════════════════════
ProceduralGen::ProceduralGen(uint32_t seed)
    : noise_(seed), seed_(seed) {}

// ─── Universe layout ─────────────────────────────────────────
std::vector<GalaxyDesc> ProceduralGen::generateUniverse(
    float universeRadius, int numGalaxies, float minSeparation)
{
    std::vector<GalaxyDesc> galaxies;
    galaxies.reserve(numGalaxies);

    uint32_t s = seed_;
    int attempts = 0;

    while ((int)galaxies.size() < numGalaxies && attempts < numGalaxies * 20) {
        ++attempts;
        // Sample position biased toward filament structures
        s = s * 1664525u + 1013904223u;
        float t1 = (float)(s & 0xFFFF) / 0xFFFF;
        s = s * 1664525u + 1013904223u;
        float t2 = (float)(s & 0xFFFF) / 0xFFFF;
        s = s * 1664525u + 1013904223u;
        float t3 = (float)(s & 0xFFFF) / 0xFFFF;

        Vec3 pos {
            (t1 * 2.f - 1.f) * universeRadius,
            (t2 * 2.f - 1.f) * universeRadius * 0.3f,  // flatter along y
            (t3 * 2.f - 1.f) * universeRadius
        };

        // Filament density bias using Perlin
        float density = densityAt(pos);
        if (density < 0.3f) {
            // Occasionally allow galaxies in voids (less common)
            float reject = 0.95f - density;
            s = s * 1664525u + 1013904223u;
            if ((float)(s & 0xFFFF) / 0xFFFF < reject) continue;
        }

        if (tooClose(pos, galaxies, minSeparation)) continue;

        GalaxyDesc g;
        g.center = pos;

        s = s * 1664525u + 1013904223u;
        float sizeRoll = (float)(s & 0xFFFF) / 0xFFFF;

        // Size power-law distribution
        g.radius = 30.f * std::pow(sizeRoll + 0.1f, -0.3f);
        g.radius = std::clamp(g.radius, 20.f, 200.f);
        g.numStars = (int)(g.radius * g.radius * 0.5f);
        g.numStars = std::clamp(g.numStars, 50, 2000);
        g.blackHoleMass = g.radius * 50.f;

        // Shape
        s = s * 1664525u + 1013904223u;
        int shapeRoll = s & 3;
        g.shape = (shapeRoll == 0) ? GalaxyDesc::Shape::Elliptical :
                  (shapeRoll == 1) ? GalaxyDesc::Shape::Irregular :
                                     GalaxyDesc::Shape::Spiral;

        g.rotationSpeed = 0.2f + sizeRoll * 0.3f;
        galaxies.push_back(g);
    }
    return galaxies;
}

// ─── Planet system ────────────────────────────────────────────
std::vector<ProceduralGen::PlanetDesc>
ProceduralGen::generatePlanetSystem(float starMass, float starLum) {
    std::vector<PlanetDesc> planets;

    // Habitable zone (AU-ish): sqrt(L) 
    float hzInner = 0.95f * std::sqrt(starLum);
    float hzOuter = 1.40f * std::sqrt(starLum);

    int numPlanets = (int)(2.f + starMass * 3.f);
    numPlanets = std::clamp(numPlanets, 1, 10);

    float orbit = 0.3f;
    for (int i = 0; i < numPlanets; ++i) {
        PlanetDesc p;
        p.orbitRadius = orbit;
        p.mass        = randFloat(0.001f, 2.f) * (orbit > 3.f ? 100.f : 1.f);
        p.habitable   = (orbit >= hzInner && orbit <= hzOuter);
        p.atmosphereColor = p.habitable ?
            Color{0.3f, 0.5f, 1.f} :
            Color{0.8f + randFloat(-0.2f,0.2f),
                  0.6f + randFloat(-0.2f,0.2f),
                  0.3f + randFloat(-0.2f,0.2f)};
        planets.push_back(p);
        orbit *= (1.5f + randFloat(0.f, 0.8f));  // Titius–Bode-like spacing
    }
    return planets;
}

// ─── Density at point (filament field) ───────────────────────
float ProceduralGen::densityAt(Vec3 pos) const {
    float scale = 1.f / 500.f;
    float n     = noise_.fractal(pos.x*scale, pos.y*scale, pos.z*scale, 4);
    // Map [-1,1] → [0,1]
    return (n + 1.f) * 0.5f;
}

// ─── Filament spine parametric ────────────────────────────────
Vec3 ProceduralGen::sampleFilament(float t) const {
    return {
        noise_.noise(t*0.3f, 0, 0) * 500.f,
        noise_.noise(0, t*0.3f, 0) * 100.f,
        noise_.noise(0, 0, t*0.3f) * 500.f
    };
}

// ─── Proximity check ─────────────────────────────────────────
bool ProceduralGen::tooClose(const Vec3& pos,
                             const std::vector<GalaxyDesc>& existing,
                             float minDist) const {
    for (const auto& g : existing)
        if (Vec3::distance(g.center, pos) < minDist) return true;
    return false;
}

} // namespace CosmosEngine
