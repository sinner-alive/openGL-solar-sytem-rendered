#pragma once
// ============================================================
//  CosmosEngine — Octree.hpp
//  Barnes–Hut Octree  O(n log n) gravity
// ============================================================
#include "Body.hpp"
#include <vector>
#include <memory>
#include <array>

namespace CosmosEngine {

// ─── Axis-aligned bounding cube ──────────────────────────────
struct AABB {
    Vec3  center;
    float halfSize;

    bool contains(const Vec3& p) const {
        return std::abs(p.x - center.x) <= halfSize &&
               std::abs(p.y - center.y) <= halfSize &&
               std::abs(p.z - center.z) <= halfSize;
    }
};

// ─── Octree node ─────────────────────────────────────────────
struct OctreeNode {
    AABB  bounds;
    Vec3  centerOfMass {};
    float totalMass    = 0.f;
    int   bodyIndex    = -1;   // leaf: index into bodies array; -1 = empty
    bool  isLeaf       = true;

    std::array<std::unique_ptr<OctreeNode>, 8> children;

    OctreeNode(const AABB& b) : bounds(b) {}
};

// ─── Barnes–Hut Tree ─────────────────────────────────────────
class BarnesHutTree {
public:
    // theta: opening-angle criterion  (0.5–0.9 typical)
    explicit BarnesHutTree(float theta = 0.7f) : theta_(theta) {}

    // Build tree from a flat body list
    void build(const std::vector<Body>& bodies, float universeHalfSize);

    // Compute gravitational acceleration on body[i]
    Vec3 computeAcceleration(int i,
                             const std::vector<Body>& bodies,
                             float G, float softening) const;

private:
    float theta_ = 0.7f;
    std::unique_ptr<OctreeNode> root_;

    void insert(OctreeNode* node, int bodyIndex,
                const std::vector<Body>& bodies, int depth);

    void subdivide(OctreeNode* node);

    Vec3 forceFrom(const OctreeNode* node,
                   const Body& target,
                   float G, float softening) const;

    static int octant(const Vec3& p, const Vec3& center);
    static AABB childBounds(const AABB& parent, int oct);
};

} // namespace CosmosEngine
