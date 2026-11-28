#pragma once
// ============================================================
//  CosmosEngine — MathUtils.hpp
//  Lightweight Vec3 / Mat4 / helpers (no external deps)
// ============================================================
#include <cmath>
#include <array>
#include <algorithm>

namespace CosmosEngine {

// ─────────────────────────────────────────
//  Vec3
// ─────────────────────────────────────────
struct Vec3 {
    float x = 0, y = 0, z = 0;

    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vec3 operator*(float s)       const { return {x*s,   y*s,   z*s};   }
    Vec3 operator/(float s)       const { return {x/s,   y/s,   z/s};   }
    Vec3& operator+=(const Vec3& o){ x+=o.x; y+=o.y; z+=o.z; return *this; }
    Vec3& operator-=(const Vec3& o){ x-=o.x; y-=o.y; z-=o.z; return *this; }
    Vec3& operator*=(float s)      { x*=s;   y*=s;   z*=s;   return *this; }

    float dot(const Vec3& o)  const { return x*o.x + y*o.y + z*o.z; }
    Vec3  cross(const Vec3& o)const {
        return { y*o.z - z*o.y,
                 z*o.x - x*o.z,
                 x*o.y - y*o.x };
    }
    float lengthSq() const { return x*x + y*y + z*z; }
    float length()   const { return std::sqrt(lengthSq()); }
    Vec3  normalized()const {
        float l = length();
        return l > 1e-10f ? *this / l : Vec3{};
    }
    static Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
        return a + (b - a) * t;
    }
    static float distance(const Vec3& a, const Vec3& b) {
        return (b - a).length();
    }
};

inline Vec3 operator*(float s, const Vec3& v) { return v * s; }

// ─────────────────────────────────────────
//  Vec2  (for 2-D phase)
// ─────────────────────────────────────────
struct Vec2 {
    float x = 0, y = 0;
    Vec2() = default;
    Vec2(float x, float y) : x(x), y(y) {}
    Vec2 operator+(const Vec2& o) const { return {x+o.x, y+o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x-o.x, y-o.y}; }
    Vec2 operator*(float s)       const { return {x*s,   y*s};   }
    Vec2& operator+=(const Vec2& o){ x+=o.x; y+=o.y; return *this; }
    float length() const { return std::sqrt(x*x + y*y); }
    Vec2  normalized() const {
        float l = length();
        return l > 1e-10f ? *this * (1.f/l) : Vec2{};
    }
};

// ─────────────────────────────────────────
//  Color (HDR-capable)
// ─────────────────────────────────────────
struct Color {
    float r = 1, g = 1, b = 1, a = 1;
    Color() = default;
    Color(float r, float g, float b, float a = 1.f) : r(r), g(g), b(b), a(a) {}
    static Color lerp(const Color& A, const Color& B, float t) {
        return { A.r+(B.r-A.r)*t, A.g+(B.g-A.g)*t,
                 A.b+(B.b-A.b)*t, A.a+(B.a-A.a)*t };
    }
    // Temperature → approximate blackbody color
    static Color fromTemperature(float kelvin) {
        // Simplified Planckian locus
        float t = kelvin / 1000.f;
        float r = std::clamp(1.292f - 0.1066f*t + 0.0032f*t*t, 0.f, 1.f);
        float g = std::clamp(0.1f   + 0.306f *t - 0.0108f*t*t, 0.f, 1.f);
        float b = std::clamp(-0.5f  + 0.25f *t,                0.f, 1.f);
        return {r, g, b};
    }
};

// ─────────────────────────────────────────
//  4×4 column-major matrix (OpenGL style)
// ─────────────────────────────────────────
struct Mat4 {
    std::array<float, 16> m{};          // identity by default
    Mat4() { m[0]=m[5]=m[10]=m[15]=1.f; }

    static Mat4 identity() { return Mat4{}; }

    static Mat4 perspective(float fovY, float aspect, float zNear, float zFar) {
        Mat4 r{};
        r.m = {};
        float f = 1.f / std::tan(fovY * 0.5f);
        r.m[0]  =  f / aspect;
        r.m[5]  =  f;
        r.m[10] = (zFar + zNear) / (zNear - zFar);
        r.m[11] = -1.f;
        r.m[14] = (2.f * zFar * zNear) / (zNear - zFar);
        return r;
    }

    static Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up) {
        Vec3 f = (center - eye).normalized();
        Vec3 s = f.cross(up).normalized();
        Vec3 u = s.cross(f);
        Mat4 r{};
        r.m[0]=s.x; r.m[4]=s.y; r.m[8] =s.z;
        r.m[1]=u.x; r.m[5]=u.y; r.m[9] =u.z;
        r.m[2]=-f.x;r.m[6]=-f.y;r.m[10]=-f.z;
        r.m[12]=-s.dot(eye); r.m[13]=-u.dot(eye); r.m[14]=f.dot(eye);
        return r;
    }

    Mat4 operator*(const Mat4& o) const {
        Mat4 res; res.m = {};
        for (int row=0;row<4;++row)
            for (int col=0;col<4;++col)
                for (int k=0;k<4;++k)
                    res.m[col*4+row] += m[k*4+row] * o.m[col*4+k];
        return res;
    }
    const float* ptr() const { return m.data(); }
};

// ─────────────────────────────────────────
//  Misc helpers
// ─────────────────────────────────────────
constexpr float PI      = 3.14159265358979f;
constexpr float TWO_PI  = 2.f * PI;
constexpr float G_CONST = 6.674e-11f;   // N m² kg⁻²  (scaled in sim)

inline float randFloat(float lo = 0.f, float hi = 1.f) {
    return lo + (hi - lo) * (static_cast<float>(rand()) / RAND_MAX);
}

inline Vec3 randOnSphere(float radius = 1.f) {
    float theta = randFloat(0.f, TWO_PI);
    float phi   = std::acos(randFloat(-1.f, 1.f));
    return { radius * std::sin(phi) * std::cos(theta),
             radius * std::sin(phi) * std::sin(theta),
             radius * std::cos(phi) };
}

inline Vec3 randInDisk(float radius = 1.f) {
    float r   = radius * std::sqrt(randFloat());
    float ang = randFloat(0.f, TWO_PI);
    return { r * std::cos(ang), r * std::sin(ang), 0.f };
}

} // namespace CosmosEngine
