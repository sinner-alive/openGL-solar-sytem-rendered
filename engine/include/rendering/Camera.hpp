#pragma once
// ============================================================
//  CosmosEngine — Camera.hpp
//  Arcball + fly-through camera with smooth zoom
// ============================================================
#include "utils/MathUtils.hpp"

namespace CosmosEngine {

class Camera {
public:
    Vec3  position  { 0, 200, 600 };
    Vec3  target    { 0, 0, 0 };
    Vec3  up        { 0, 1, 0 };

    float fovY      = PI / 4.f;
    float nearPlane = 0.1f;
    float farPlane  = 100000.f;

    float moveSpeed   = 50.f;
    float zoomSpeed   = 0.1f;
    float rotateSpeed = 0.005f;

    // ── Build matrices ────────────────────────────────────────
    Mat4 viewMatrix()  const { return Mat4::lookAt(position, target, up); }
    Mat4 projMatrix(float aspect) const {
        return Mat4::perspective(fovY, aspect, nearPlane, farPlane);
    }

    // ── Controls ─────────────────────────────────────────────
    void orbit(float dYaw, float dPitch);   // arcball around target
    void zoom(float delta);                  // dolly along view axis
    void pan(float dx, float dy);            // strafe target + position
    void flyTo(Vec3 destination, float seconds = 1.f);   // smooth travel
    void update(float dt);                   // for smooth fly-to

    // ── Quick teleport ─────────────────────────────────────────
    void lookAt(Vec3 center, float distance) {
        target   = center;
        Vec3 dir = (position - target).normalized();
        if (dir.lengthSq() < 1e-6f) dir = {0,0,1};
        position = target + dir * distance;
    }

private:
    // Fly-to animation
    Vec3  flyStart_   {};
    Vec3  flyEnd_     {};
    float flyTime_    = 0.f;
    float flyDur_     = 1.f;
    bool  flying_     = false;
};

} // namespace CosmosEngine
