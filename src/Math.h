#pragma once
#include <cmath>

struct Vec2 { float x, y; };
struct Vec3 {
    float x, y, z;
    Vec3 operator-(const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    float len() const { return std::sqrt(x * x + y * y + z * z); }
    bool finite() const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
};

struct Cam {
    Vec3 pos{}, fwd{}, right{}, up{};
    float fov = 90.f;
    int w = 1920, h = 1080;
    bool w2s(const Vec3& p, Vec2& out) const {
        Vec3 d = p - pos;
        float z = d.dot(fwd);
        if (z < 0.15f) return false;
        float th = std::tan(fov * 0.5f * 3.14159265f / 180.f);
        float asp = (float)w / (float)h;
        float nx = d.dot(right) / (z * th * asp);
        float ny = d.dot(up) / (z * th);
        out.x = (nx * 0.5f + 0.5f) * (float)w;
        out.y = (0.5f - ny * 0.5f) * (float)h;
        return true;
    }
};

inline float dist2d(const Vec2& a, const Vec2& b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}