#pragma once
// ============================================================
//  CosmosEngine — AIEngine.hpp
//  Genetic-algorithm-driven AI civilisations
// ============================================================
#include "physics/Body.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>

namespace CosmosEngine {

// ─── Genome: parameters evolved by GA ────────────────────────
struct CivGenome {
    float aggressionBias  = 0.5f;   // 0=pacifist, 1=warmonger
    float expansionRate   = 0.5f;
    float techResearchRate= 0.5f;
    float colonizePref    = 0.5f;   // prefers nearby vs habitable
    float adaptability    = 0.5f;   // survival under harsh conditions
    float cooperativity   = 0.5f;   // ability to form alliances

    // GA mutation
    void mutate(float rate = 0.05f);
    static CivGenome crossover(const CivGenome& a, const CivGenome& b);
    float fitness() const;          // higher = more likely to reproduce
};

// ─── Civilisation ────────────────────────────────────────────
struct Civilisation {
    uint32_t    id;
    std::string name;
    CivGenome   genome;

    float   population    = 0.1f;   // billions
    float   techLevel     = 1.0f;   // 1=stone age, 10=Kardashev III
    float   resources     = 100.f;
    float   warWeariness  = 0.f;

    std::vector<int> controlledBodyIndices;   // indices into PhysicsEngine::bodies

    CivState state        = CivState::Emerging;
    float    age          = 0.f;    // Myr
    bool     isAlive      = true;

    // Colour for rendering
    Color    color        {};
};

// ─── Diplomacy ───────────────────────────────────────────────
enum class DiplomaticStatus { Neutral, Allied, AtWar };
struct DiplomaticRelation {
    uint32_t civA, civB;
    DiplomaticStatus status = DiplomaticStatus::Neutral;
    float trustLevel = 0.5f;
};

// ─── AI Engine ───────────────────────────────────────────────
class AIEngine {
public:
    std::vector<Civilisation> civs;
    std::vector<DiplomaticRelation> relations;

    // ── Lifecycle ─────────────────────────────────────────────
    void init();
    void step(std::vector<Body>& bodies, float dtMyr);

    // ── Spawn a new civ on a habitable body ───────────────────
    void spawnCiv(int bodyIndex, std::vector<Body>& bodies);

    // ── Queries ───────────────────────────────────────────────
    Civilisation*   findCiv(uint32_t id);
    DiplomaticStatus getRelation(uint32_t a, uint32_t b) const;

    // ── GA ────────────────────────────────────────────────────
    void runGAGeneration();

    // Callbacks
    std::function<void(const std::string&)> onEvent;

private:
    uint32_t nextCivID_ = 1;
    float    gaTimer_   = 0.f;
    float    gaInterval_= 100.f;   // Myr between GA generations

    void updateCiv(Civilisation& c, std::vector<Body>& bodies, float dtMyr);
    void tryExpand(Civilisation& c, std::vector<Body>& bodies);
    void tryWar(Civilisation& c, std::vector<Body>& bodies);
    void resolveCombat(Civilisation& attacker, Civilisation& defender);
    void checkExtinction(Civilisation& c, std::vector<Body>& bodies);

    void setRelation(uint32_t a, uint32_t b, DiplomaticStatus s);
    Color randomCivColor(uint32_t id) const;
    std::string generateName(uint32_t id) const;
};

} // namespace CosmosEngine
