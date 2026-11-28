// ============================================================
//  CosmosEngine — Octree.cpp
// ============================================================
#include "physics/Octree.hpp"
#include <stdexcept>
#include <cassert>

namespace CosmosEngine {

// ─── Build ────────────────────────────────────────────────────
void BarnesHutTree::build(const std::vector<Body>& bodies,
                          float universeHalfSize)
{
    AABB rootBounds { Vec3{0,0,0}, universeHalfSize };
    root_ = std::make_unique<OctreeNode>(rootBounds);

    for (int i = 0; i < (int)bodies.size(); ++i) {
        if (!bodies[i].isAlive) continue;
        insert(root_.get(), i, bodies, 0);
    }
}

// ─── Insert ───────────────────────────────────────────────────
void BarnesHutTree::insert(OctreeNode* node, int bodyIndex,
                           const std::vector<Body>& bodies,
                           int depth)
{
    const Body& b = bodies[bodyIndex];
    if (!node->bounds.contains(b.position)) return;
    if (depth > 64) return; // safety cap

    // Update center of mass
    float newMass  = node->totalMass + b.mass;
    node->centerOfMass = (node->centerOfMass * node->totalMass +
                          b.position          * b.mass) * (1.f / newMass);
    node->totalMass = newMass;

    if (node->isLeaf) {
        if (node->bodyIndex == -1) {
            // Empty leaf → store body
            node->bodyIndex = bodyIndex;
        } else {
            // Occupied leaf → subdivide, re-insert old body + new body
            subdivide(node);
            int oldIdx = node->bodyIndex;
            node->bodyIndex = -1;
            node->isLeaf    = false;
            insert(node, oldIdx,    bodies, depth+1);
            insert(node, bodyIndex, bodies, depth+1);
        }
    } else {
        // Internal node
        int oct = octant(b.position, node->bounds.center);
        if (node->children[oct])
            insert(node->children[oct].get(), bodyIndex, bodies, depth+1);
    }
}

// ─── Subdivide ────────────────────────────────────────────────
void BarnesHutTree::subdivide(OctreeNode* node)
{
    for (int i = 0; i < 8; ++i)
        node->children[i] = std::make_unique<OctreeNode>(
                                childBounds(node->bounds, i));
}

// ─── Acceleration ─────────────────────────────────────────────
Vec3 BarnesHutTree::computeAcceleration(int idx,
                                        const std::vector<Body>& bodies,
                                        float G, float softening) const
{
    if (!root_) return {};
    return forceFrom(root_.get(), bodies[idx], G, softening) * (1.f / bodies[idx].mass);
}

// ─── Recursive force walk ─────────────────────────────────────
Vec3 BarnesHutTree::forceFrom(const OctreeNode* node,
                              const Body& target,
                              float G, float softening) const
{
    if (!node || node->totalMass == 0.f) return {};

    Vec3  d   = node->centerOfMass - target.position;
    float r2  = d.lengthSq() + softening * softening;
    float r   = std::sqrt(r2);

    // Barnes–Hut opening criterion: s/d < theta
    float s   = node->bounds.halfSize * 2.f;
    if (node->isLeaf || (s / r) < theta_) {
        if (node->bodyIndex >= 0) {
            // Don't self-interact (same position)
            if (d.lengthSq() < 1e-8f) return {};
        }
        float mag = G * node->totalMass / r2;
        return d.normalized() * mag * target.mass;
    }

    // Recurse into children
    Vec3 total{};
    for (const auto& child : node->children)
        if (child) total += forceFrom(child.get(), target, G, softening);
    return total;
}

// ─── Helpers ─────────────────────────────────────────────────
int BarnesHutTree::octant(const Vec3& p, const Vec3& c)
{
    int o = 0;
    if (p.x >= c.x) o |= 1;
    if (p.y >= c.y) o |= 2;
    if (p.z >= c.z) o |= 4;
    return o;
}

AABB BarnesHutTree::childBounds(const AABB& parent, int oct)
{
    float h = parent.halfSize * 0.5f;
    Vec3 c = parent.center;
    c.x += (oct & 1) ? h : -h;
    c.y += (oct & 2) ? h : -h;
    c.z += (oct & 4) ? h : -h;
    return { c, h };
}

} // namespace CosmosEngine
