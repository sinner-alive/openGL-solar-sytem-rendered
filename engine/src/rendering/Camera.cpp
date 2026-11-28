// ============================================================
//  CosmosEngine — Camera.cpp
// ============================================================
#include "rendering/Camera.hpp"
#include <cmath>

namespace CosmosEngine {

void Camera::orbit(float dYaw, float dPitch) {
    Vec3 offset = position - target;
    float radius = offset.length();
    if (radius < 0.001f) return;

    // Spherical coordinates
    float yaw   = std::atan2(offset.x, offset.z) + dYaw   * rotateSpeed;
    float pitch = std::asin(std::clamp(offset.y / radius, -1.f, 1.f))
                  + dPitch * rotateSpeed;
    pitch = std::clamp(pitch, -PI*0.49f, PI*0.49f);

    position = target + Vec3{
        radius * std::cos(pitch) * std::sin(yaw),
        radius * std::sin(pitch),
        radius * std::cos(pitch) * std::cos(yaw)
    };
}

void Camera::zoom(float delta) {
    Vec3 dir = (target - position);
    float d  = dir.length();
    if (d < 0.001f) return;
    float step = d * zoomSpeed * delta;
    if (d - step < nearPlane * 2.f) return;
    position += dir.normalized() * step;
}

void Camera::pan(float dx, float dy) {
    Vec3 fwd   = (target - position).normalized();
    Vec3 right = fwd.cross(up).normalized();
    Vec3 u     = right.cross(fwd).normalized();
    float d    = (target - position).length();
    Vec3  delta= (right * (-dx) + u * dy) * d * 0.001f;
    position += delta;
    target   += delta;
}

void Camera::flyTo(Vec3 destination, float seconds) {
    flyStart_ = position;
    flyEnd_   = destination;
    flyTime_  = 0.f;
    flyDur_   = seconds;
    flying_   = true;
}

void Camera::update(float dt) {
    if (!flying_) return;
    flyTime_ += dt;
    float t = std::min(flyTime_ / flyDur_, 1.f);
    // Smooth-step
    t = t * t * (3.f - 2.f * t);
    position = Vec3::lerp(flyStart_, flyEnd_, t);
    if (flyTime_ >= flyDur_) flying_ = false;
}

} // namespace CosmosEngine
