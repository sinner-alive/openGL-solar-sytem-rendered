// ============================================================
//  CosmosEngine — NBodyCompute.metal
//  Phase 7: GPU-accelerated N-body on Apple M2 Neural Engine
//  Uncomment metal target in CMakeLists.txt to enable
// ============================================================
//  Drop this file into the Xcode project and add it to the
//  Metal compile phase.  The C++ side should use MTKView.
// ============================================================

#include <metal_stdlib>
using namespace metal;

// ── Body mirroring the C++ struct (std140 layout) ──────────
struct GPUBody {
    float3 position;
    float  pad0;
    float3 velocity;
    float  pad1;
    float3 accel;
    float  mass;
};

// ── Params uniform ──────────────────────────────────────────
struct NBodyParams {
    float G;
    float softening;
    float dt;
    uint  numBodies;
};

// ═══════════════════════════════════════════════════════════
//  Direct N-body force kernel  O(n²) — use for < 4096 bodies
//  For larger counts, use the Barnes-Hut CPU path.
// ═══════════════════════════════════════════════════════════
kernel void computeForces(
    device GPUBody*          bodies   [[ buffer(0) ]],
    constant NBodyParams&    params   [[ buffer(1) ]],
    uint                     gid      [[ thread_position_in_grid ]],
    uint                     localID  [[ thread_position_in_threadgroup ]],
    threadgroup GPUBody*     cache    [[ threadgroup(0) ]],
    uint                     tgSize   [[ threads_per_threadgroup ]])
{
    if (gid >= params.numBodies) return;

    GPUBody self = bodies[gid];
    float3  acc  = float3(0.0f);

    // Tiled loop: cache a tile into threadgroup memory each pass
    uint numTiles = (params.numBodies + tgSize - 1) / tgSize;

    for (uint tile = 0; tile < numTiles; ++tile) {
        uint src = tile * tgSize + localID;
        cache[localID] = (src < params.numBodies) ? bodies[src] : GPUBody{};
        threadgroup_barrier(mem_flags::mem_threadgroup);

        for (uint j = 0; j < tgSize; ++j) {
            float3 d  = cache[j].position - self.position;
            float  r2 = dot(d, d) + params.softening * params.softening;
            float  r  = sqrt(r2);
            float  f  = params.G * cache[j].mass / r2;
            acc      += normalize(d) * f;
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
    }

    bodies[gid].accel = acc;
}

// ═══════════════════════════════════════════════════════════
//  Leapfrog integration kernel
// ═══════════════════════════════════════════════════════════
kernel void integrate(
    device GPUBody*       bodies [[ buffer(0) ]],
    constant NBodyParams& params [[ buffer(1) ]],
    uint                  gid    [[ thread_position_in_grid ]])
{
    if (gid >= params.numBodies) return;

    device GPUBody& b = bodies[gid];
    float dt = params.dt;

    // Kick → drift → (forces computed externally) → kick
    b.velocity += b.accel * (dt * 0.5f);
    b.position += b.velocity * dt;
    b.velocity += b.accel * (dt * 0.5f);
}

// ═══════════════════════════════════════════════════════════
//  Particle render kernel — write positions to vertex buffer
//  so the GPU never has to round-trip to CPU
// ═══════════════════════════════════════════════════════════
struct RenderVertex {
    float4 position;
    float4 color;
    float  size;
};

kernel void buildRenderBatch(
    device const GPUBody*  bodies   [[ buffer(0) ]],
    device RenderVertex*   vertices [[ buffer(1) ]],
    constant float4x4&     mvp      [[ buffer(2) ]],
    uint                   gid      [[ thread_position_in_grid ]],
    constant uint&         count    [[ buffer(3) ]])
{
    if (gid >= count) return;

    const device GPUBody& b = bodies[gid];
    float4 clip = mvp * float4(b.position, 1.0f);

    RenderVertex v;
    v.position = clip;
    // Colour from temperature: simplified blackbody
    float t    = b.mass;   // proxy; replace with temperature field
    v.color    = float4(clamp(1.0f - t*0.1f, 0.3f, 1.0f),
                        clamp(t * 0.05f,      0.2f, 1.0f),
                        clamp(t * 0.02f,      0.1f, 0.8f),
                        1.0f);
    v.size     = clamp(b.mass * 2.0f, 1.0f, 24.0f);

    vertices[gid] = v;
}
