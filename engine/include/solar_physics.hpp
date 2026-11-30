#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <string>

class Object {
public:
    static constexpr double G = 6.67430e-11;

    // sun mass (kg)
    static constexpr double MASS = 1.9885e30;

    glm::dvec3 r{0.0, 0.0, 0.0};     // centre -> body, metres
    glm::dvec3 vel{0.0, 0.0, 0.0};   // m/s
    double centralMass = MASS;       // kg
    bool initialized = false;

    // call once: circular speed perpendicular to r (in XZ plane by default)
    void initCircularVelocity(const glm::dvec3& startPos,
                              const glm::dvec3& secondBodyPos = glm::dvec3(0.0),
                              double massSolarUnit = 1.0,
                              const std::string& /*name*/ = "") {
        centralMass = massSolarUnit * MASS;
        r = startPos - secondBodyPos;
        double rmag = glm::length(r);

        if (rmag <= 0.0 || centralMass <= 0.0) {
            vel = glm::dvec3(0.0);
            initialized = true;
            return;
        }

        double speed = std::sqrt((G * centralMass) / rmag);

        glm::dvec3 up(0.0, 1.0, 0.0);
        glm::dvec3 tangent = glm::cross(up, r);
        if (glm::dot(tangent, tangent) < 1e-12) {
            tangent = glm::cross(glm::dvec3(1.0, 0.0, 0.0), r);
        }

        vel = glm::normalize(tangent) * speed;
        initialized = true;
    }

    // advance by deltaTime seconds, return the new position
    glm::dvec3 getRotationalPosition(const glm::dvec3& currPos,
                                     double deltaTime,
                                     const glm::dvec3& secondBodyPos = glm::dvec3(0.0),
                                     double massSolarUnit = 1.0) {
        if (!initialized) {
            initCircularVelocity(currPos, secondBodyPos, massSolarUnit);
        }

        if (deltaTime <= 0.0) return currPos;

        r = currPos - secondBodyPos;
        double rmagSq = glm::dot(r, r);
        double rmag = std::sqrt(rmagSq);
        if (rmag <= 0.0) return currPos;

        centralMass = massSolarUnit * MASS;

        // inward acceleration: a = -(G*M / r^3) * r
        glm::dvec3 acc = (-(G * centralMass) / (rmagSq * rmag)) * r;

        // semi-implicit Euler
        vel += acc * deltaTime;
        r += vel * deltaTime ;
        return r ;
    }
};