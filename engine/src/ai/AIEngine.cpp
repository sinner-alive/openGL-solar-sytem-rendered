// ============================================================
//  CosmosEngine — AIEngine.cpp
// ============================================================
#include "ai/AIEngine.hpp"
#include <algorithm>
#include <numeric>
#include <sstream>
#include <cmath>

namespace CosmosEngine {

// ─── Genome ──────────────────────────────────────────────────
void CivGenome::mutate(float rate) {
    auto mut = [&](float& v) {
        if (randFloat() < rate) v = std::clamp(v + randFloat(-0.2f,0.2f),0.f,1.f);
    };
    mut(aggressionBias); mut(expansionRate);
    mut(techResearchRate); mut(colonizePref);
    mut(adaptability); mut(cooperativity);
}

CivGenome CivGenome::crossover(const CivGenome& a, const CivGenome& b) {
    CivGenome c;
    auto pick = [](float x, float y){ return randFloat()<0.5f ? x : y; };
    c.aggressionBias   = pick(a.aggressionBias,   b.aggressionBias);
    c.expansionRate    = pick(a.expansionRate,    b.expansionRate);
    c.techResearchRate = pick(a.techResearchRate, b.techResearchRate);
    c.colonizePref     = pick(a.colonizePref,     b.colonizePref);
    c.adaptability     = pick(a.adaptability,     b.adaptability);
    c.cooperativity    = pick(a.cooperativity,    b.cooperativity);
    return c;
}

float CivGenome::fitness() const {
    // Higher tech research + adaptability = better survivor
    return techResearchRate * 0.4f + adaptability * 0.3f +
           cooperativity   * 0.2f + expansionRate * 0.1f;
}

// ─── AIEngine ────────────────────────────────────────────────
void AIEngine::init() {
    civs.clear();
    relations.clear();
}

void AIEngine::step(std::vector<Body>& bodies, float dtMyr) {
    // Spontaneous emergence: check habitable bodies without civ
    for (int i = 0; i < (int)bodies.size(); ++i) {
        Body& b = bodies[i];
        if (!b.isAlive || b.civState != CivState::None) continue;
        if (b.type != StellarType::Planet) continue;
        // Low probability of life emerging each step
        if (randFloat() < 0.00001f * dtMyr) {
            spawnCiv(i, bodies);
        }
    }

    // Update each civ
    for (auto& c : civs) {
        if (!c.isAlive) continue;
        updateCiv(c, bodies, dtMyr);
    }

    // GA periodic trigger
    gaTimer_ += dtMyr;
    if (gaTimer_ >= gaInterval_) {
        gaTimer_ = 0.f;
        runGAGeneration();
    }

    // Prune dead civs
    civs.erase(std::remove_if(civs.begin(), civs.end(),
        [](const Civilisation& c){ return !c.isAlive; }), civs.end());
}

void AIEngine::updateCiv(Civilisation& c, std::vector<Body>& bodies, float dtMyr) {
    c.age += dtMyr;

    // Tech growth (exponential with genome factor)
    float techGrowth = 0.001f * c.genome.techResearchRate * c.techLevel * dtMyr;
    c.techLevel = std::min(c.techLevel + techGrowth, 100.f);

    // Population growth (logistic)
    float carryingCap = (float)c.controlledBodyIndices.size() * 10.f + 1.f;
    float growth      = 0.01f * c.population * (1.f - c.population / carryingCap) * dtMyr;
    c.population      = std::max(0.f, c.population + growth);

    // Resource generation
    c.resources += c.population * 0.01f * dtMyr;

    // Advance state
    if (c.techLevel >= 3.f  && c.state == CivState::Emerging)    c.state = CivState::Spacefaring;
    if (c.techLevel >= 10.f && c.state == CivState::Spacefaring)  c.state = CivState::Interstellar;

    // Update body labels
    for (int idx : c.controlledBodyIndices)
        if (idx < (int)bodies.size()) {
            bodies[idx].civState  = c.state;
            bodies[idx].techLevel = c.techLevel;
            bodies[idx].population= c.population / (float)std::max(1,(int)c.controlledBodyIndices.size());
            bodies[idx].civID     = c.id;
        }

    // Decisions
    if (c.resources > 200.f && c.genome.expansionRate > 0.4f)  tryExpand(c, bodies);
    if (c.warWeariness < 0.5f && c.genome.aggressionBias > 0.6f) tryWar(c, bodies);

    c.warWeariness = std::max(0.f, c.warWeariness - 0.001f * dtMyr);

    checkExtinction(c, bodies);
}

void AIEngine::tryExpand(Civilisation& c, std::vector<Body>& bodies) {
    // Find nearest unclaimed habitable body
    if (c.controlledBodyIndices.empty()) return;
    int homeIdx = c.controlledBodyIndices[0];
    if (homeIdx >= (int)bodies.size()) return;

    Vec3 homePos = bodies[homeIdx].position;
    float bestD  = 1e30f;
    int   bestI  = -1;

    for (int i = 0; i < (int)bodies.size(); ++i) {
        Body& b = bodies[i];
        if (!b.isAlive || b.civID != 0) continue;
        if (b.type != StellarType::Planet && b.type != StellarType::MainSequence) continue;
        float d = Vec3::distance(homePos, b.position);
        float colonizeD = 200.f / c.techLevel;    // range scales with tech
        if (d < colonizeD && d < bestD) {
            bestD = d; bestI = i;
        }
    }

    if (bestI >= 0) {
        c.controlledBodyIndices.push_back(bestI);
        bodies[bestI].civID    = c.id;
        bodies[bestI].civState = c.state;
        c.resources -= 100.f;
        if (onEvent) {
            std::ostringstream oss;
            oss << c.name << " colonised a new world!";
            onEvent(oss.str());
        }
    }
}

void AIEngine::tryWar(Civilisation& c, std::vector<Body>& bodies) {
    // Find nearest enemy civ
    for (auto& other : civs) {
        if (!other.isAlive || other.id == c.id) continue;
        if (getRelation(c.id, other.id) == DiplomaticStatus::Allied) continue;

        // Overlap check: do they share a nearby body?
        for (int myIdx : c.controlledBodyIndices) {
            for (int theirIdx : other.controlledBodyIndices) {
                if (myIdx >= (int)bodies.size() || theirIdx >= (int)bodies.size()) continue;
                float d = Vec3::distance(bodies[myIdx].position, bodies[theirIdx].position);
                if (d < 50.f / c.techLevel) {
                    setRelation(c.id, other.id, DiplomaticStatus::AtWar);
                    resolveCombat(c, other);
                    return;
                }
            }
        }
    }
}

void AIEngine::resolveCombat(Civilisation& attacker, Civilisation& defender) {
    float atkPower = attacker.techLevel * attacker.population * attacker.genome.aggressionBias;
    float defPower = defender.techLevel * defender.population * (1.f - defender.genome.aggressionBias + 0.5f);

    if (atkPower > defPower * 1.5f) {
        // Attacker wins, takes one world
        if (!defender.controlledBodyIndices.empty()) {
            int taken = defender.controlledBodyIndices.back();
            defender.controlledBodyIndices.pop_back();
            attacker.controlledBodyIndices.push_back(taken);
            if (onEvent) {
                std::ostringstream oss;
                oss << attacker.name << " defeated " << defender.name << " in battle!";
                onEvent(oss.str());
            }
        }
    }
    attacker.warWeariness += 0.3f;
    defender.warWeariness += 0.3f;
    attacker.population   *= 0.95f;
    defender.population   *= 0.9f;
}

void AIEngine::checkExtinction(Civilisation& c, std::vector<Body>& bodies) {
    if (c.population < 0.001f || c.controlledBodyIndices.empty()) {
        c.isAlive = false;
        c.state   = CivState::Dying;
        for (int idx : c.controlledBodyIndices)
            if (idx < (int)bodies.size()) {
                bodies[idx].civState = CivState::None;
                bodies[idx].civID    = 0;
            }
        if (onEvent) onEvent(c.name + " went extinct.");
    }
}

void AIEngine::spawnCiv(int bodyIndex, std::vector<Body>& bodies) {
    Civilisation c;
    c.id    = nextCivID_++;
    c.name  = generateName(c.id);
    c.color = randomCivColor(c.id);
    c.genome.mutate(0.3f);   // random starting genome
    c.controlledBodyIndices.push_back(bodyIndex);
    bodies[bodyIndex].civID    = c.id;
    bodies[bodyIndex].civState = CivState::Emerging;

    civs.push_back(c);
    if (onEvent) onEvent("New civilisation '" + c.name + "' has emerged!");
}

// ─── GA generation ───────────────────────────────────────────
void AIEngine::runGAGeneration() {
    if (civs.size() < 2) return;

    // Sort by fitness
    std::sort(civs.begin(), civs.end(), [](const Civilisation& a, const Civilisation& b){
        return a.genome.fitness() > b.genome.fitness();
    });

    // Offspring from top 50%
    int half = (int)civs.size() / 2;
    for (int i = half; i < (int)civs.size(); ++i) {
        int pa = rand() % half;
        int pb = rand() % half;
        civs[i].genome = CivGenome::crossover(civs[pa].genome, civs[pb].genome);
        civs[i].genome.mutate(0.05f);
    }
}

// ─── Helpers ─────────────────────────────────────────────────
Civilisation* AIEngine::findCiv(uint32_t id) {
    for (auto& c : civs) if (c.id == id) return &c;
    return nullptr;
}

DiplomaticStatus AIEngine::getRelation(uint32_t a, uint32_t b) const {
    for (const auto& r : relations)
        if ((r.civA == a && r.civB == b) || (r.civA == b && r.civB == a))
            return r.status;
    return DiplomaticStatus::Neutral;
}

void AIEngine::setRelation(uint32_t a, uint32_t b, DiplomaticStatus s) {
    for (auto& r : relations)
        if ((r.civA==a&&r.civB==b)||(r.civA==b&&r.civB==a)) { r.status=s; return; }
    relations.push_back({a,b,s});
}

Color AIEngine::randomCivColor(uint32_t id) const {
    float h = (float)(id * 137.508f);  // golden angle
    h = std::fmod(h, 360.f) / 360.f;
    // HSV to RGB (S=0.8, V=1.0)
    float x = 1.f - std::abs(std::fmod(h*6.f, 2.f) - 1.f);
    float r,g,b;
    int i = (int)(h*6);
    switch(i%6){
        case 0: r=1;g=x;b=0;break; case 1: r=x;g=1;b=0;break;
        case 2: r=0;g=1;b=x;break; case 3: r=0;g=x;b=1;break;
        case 4: r=x;g=0;b=1;break; default:r=1;g=0;b=x;
    }
    return {r*0.8f+0.2f, g*0.8f+0.2f, b*0.8f+0.2f};
}

std::string AIEngine::generateName(uint32_t id) const {
    static const char* syllables[] = {
        "Ar","Zel","Vo","Kra","Nu","Thi","Pha","Sol","Mor","Ith",
        "Xen","Ula","Bri","Gal","Orn","Ves","Quo","Nan","Elu","Dor"
    };
    int n = sizeof(syllables)/sizeof(syllables[0]);
    std::string name;
    uint32_t s = id * 2654435761u;
    name += syllables[s % n]; s ^= s >> 16;
    name += syllables[s % n]; s ^= s >> 8;
    if (id % 3 == 0) name += syllables[s % n];
    name[0] = (char)toupper(name[0]);
    return name;
}

} // namespace CosmosEngine
