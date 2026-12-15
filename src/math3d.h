#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace math3d {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

inline float clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

inline float smoothstep(float edge0, float edge1, float x) {
    float t = clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline float radians(float deg) {
    return deg * (kPi / 180.0f);
}

struct Vec2 {
    float x = 0.0f, y = 0.0f;
    Vec2() = default;
    Vec2(float x_, float y_) : x(x_), y(y_) {}
    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
};

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vec3() = default;
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
};

struct Vec4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
    Vec4() = default;
    Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
};

inline Vec3 evalPalette4(float t, const Vec3& c0, const Vec3& c1, const Vec3& c2, const Vec3& c3) {
    float fPart = t - std::floor(t);
    float p = fPart * 4.0f;
    float frac = p - std::floor(p);
    float s = frac * frac * (3.0f - 2.0f * frac);
    Vec3 col;
    if (p < 1.0f)      col = {lerp(c0.x, c1.x, s), lerp(c0.y, c1.y, s), lerp(c0.z, c1.z, s)};
    else if (p < 2.0f) col = {lerp(c1.x, c2.x, s), lerp(c1.y, c2.y, s), lerp(c1.z, c2.z, s)};
    else if (p < 3.0f) col = {lerp(c2.x, c3.x, s), lerp(c2.y, c3.y, s), lerp(c2.z, c3.z, s)};
    else               col = {lerp(c3.x, c0.x, s), lerp(c3.y, c0.y, s), lerp(c3.z, c0.z, s)};
    float mn = std::min(col.x, std::min(col.y, col.z));
    float mx = std::max(col.x, std::max(col.y, col.z));
    col.x = std::max(col.x - mn * 0.85f, 0.0f);
    col.y = std::max(col.y - mn * 0.85f, 0.0f);
    col.z = std::max(col.z - mn * 0.85f, 0.0f);
    float newMx = std::max(col.x, std::max(col.y, col.z));
    if (newMx > 1e-4f) {
        float k = mx / newMx;
        col.x *= k; col.y *= k; col.z *= k;
    }
    return {clamp(col.x * 1.18f, 0.0f, 1.30f), clamp(col.y * 1.18f, 0.0f, 1.30f), clamp(col.z * 1.18f, 0.0f, 1.30f)};
}

inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline float length(const Vec3& v) {
    return std::sqrt(dot(v, v));
}

inline Vec3 normalize(const Vec3& v) {
    float len = length(v);
    if (len < 1e-6f) return {0.0f, 0.0f, 1.0f};
    return v / len;
}

inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t)};
}

// Column-major 4x4 matrix matching OpenGL conventions
struct Mat4 {
    float m[16] = {};

    static Mat4 identity() {
        Mat4 r{};
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    static Mat4 perspective(float fovYRad, float aspect, float zNear, float zFar) {
        Mat4 r{};
        float tanHalf = std::tan(fovYRad * 0.5f);
        if (tanHalf < 1e-5f) tanHalf = 1e-5f;
        if (aspect < 1e-4f) aspect = 1.0f;
        r.m[0] = 1.0f / (aspect * tanHalf);
        r.m[5] = 1.0f / tanHalf;
        r.m[10] = -(zFar + zNear) / (zFar - zNear);
        r.m[11] = -1.0f;
        r.m[14] = -(2.0f * zFar * zNear) / (zFar - zNear);
        return r;
    }

    // DirectX 11 NDC Z in [0, 1] with OpenGL-style right-handed view coordinates
    static Mat4 perspectiveDX(float fovYRad, float aspect, float zNear, float zFar) {
        Mat4 r{};
        float tanHalf = std::tan(fovYRad * 0.5f);
        if (tanHalf < 1e-5f) tanHalf = 1e-5f;
        if (aspect < 1e-4f) aspect = 1.0f;
        r.m[0] = 1.0f / (aspect * tanHalf);
        r.m[5] = 1.0f / tanHalf;
        r.m[10] = -zFar / (zFar - zNear);
        r.m[11] = -1.0f;
        r.m[14] = -(zFar * zNear) / (zFar - zNear);
        return r;
    }

    static Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
        Vec3 f = normalize(target - eye);
        Vec3 s = normalize(cross(f, up));
        Vec3 u = cross(s, f);

        Mat4 r = identity();
        r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;
        r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -dot(s, eye);
        r.m[13] = -dot(u, eye);
        r.m[14] =  dot(f, eye);
        return r;
    }

    static Mat4 rotateX(float angle) {
        Mat4 r = identity();
        float c = std::cos(angle), s = std::sin(angle);
        r.m[5] = c;  r.m[9]  = -s;
        r.m[6] = s;  r.m[10] = c;
        return r;
    }

    static Mat4 rotateY(float angle) {
        Mat4 r = identity();
        float c = std::cos(angle), s = std::sin(angle);
        r.m[0] = c;  r.m[8]  = s;
        r.m[2] = -s; r.m[10] = c;
        return r;
    }

    static Mat4 rotateZ(float angle) {
        Mat4 r = identity();
        float c = std::cos(angle), s = std::sin(angle);
        r.m[0] = c; r.m[4] = -s;
        r.m[1] = s; r.m[5] = c;
        return r;
    }

    Mat4 operator*(const Mat4& b) const {
        Mat4 out{};
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += m[k * 4 + row] * b.m[col * 4 + k];
                }
                out.m[col * 4 + row] = sum;
            }
        }
        return out;
    }
};

struct Rng {
    uint32_t state = 0x9E3779B9u;
    explicit Rng(uint32_t seed = 0x9E3779B9u) : state(seed ? seed : 0x9E3779B9u) {}

    uint32_t nextU32() {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }

    float nextFloat() {
        return static_cast<float>(nextU32() >> 8) * (1.0f / 16777216.0f);
    }

    float range(float lo, float hi) {
        return lo + (hi - lo) * nextFloat();
    }
};

} // namespace math3d
