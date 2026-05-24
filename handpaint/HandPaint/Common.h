#pragma once
#ifndef HANDPAINT_COMMON_H
#define HANDPAINT_COMMON_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <windowsx.h>

#include <cmath>
#include <cstdint>
#include <cassert>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>
#include <functional>
#include <mutex>

#ifndef PI
#define PI 3.14159265358979323846
#endif

namespace hp {

struct Vec2f {
    float x = 0.f;
    float y = 0.f;
    Vec2f() = default;
    Vec2f(float _x, float _y) : x(_x), y(_y) {}
    Vec2f operator+(const Vec2f& o) const { return { x + o.x, y + o.y }; }
    Vec2f operator-(const Vec2f& o) const { return { x - o.x, y - o.y }; }
    Vec2f operator*(float s) const { return { x * s, y * s }; }
    Vec2f operator/(float s) const { return { x / s, y / s }; }
    float length() const { return std::sqrt(x * x + y * y); }
    float lengthSq() const { return x * x + y * y; }
    Vec2f normalized() const {
        float l = length();
        return (l > 1e-6f) ? Vec2f{ x / l, y / l } : Vec2f{ 0.f, 0.f };
    }
    float dot(const Vec2f& o) const { return x * o.x + y * o.y; }
};

struct ColorARGB {
    uint8_t a = 255, r = 0, g = 0, b = 0;
    ColorARGB() = default;
    ColorARGB(uint8_t _a, uint8_t _r, uint8_t _g, uint8_t _b)
        : a(_a), r(_r), g(_g), b(_b) {}
    static ColorARGB fromRGB(COLORREF c, uint8_t a = 255) {
        return { a, (uint8_t)GetRValue(c), (uint8_t)GetGValue(c), (uint8_t)GetBValue(c) };
    }
    COLORREF toRGB() const { return RGB(r, g, b); }
    uint32_t toBGRAPacked() const {
        return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }
};

struct RectF {
    float x, y, w, h;
    RectF() : x(0), y(0), w(0), h(0) {}
    RectF(float _x, float _y, float _w, float _h) : x(_x), y(_y), w(_w), h(_h) {}
    float left()   const { return x; }
    float top()    const { return y; }
    float right()  const { return x + w; }
    float bottom() const { return y + h; }
    bool contains(float px, float py) const {
        return px >= left() && px < right() && py >= top() && py < bottom();
    }
    void inflate(float pad) { x -= pad; y -= pad; w += 2 * pad; h += 2 * pad; }
    void expandToInclude(float px, float py) {
        if (w <= 0.f || h <= 0.f) { x = px; y = py; w = 1; h = 1; return; }
        float r0 = right(), b0 = bottom();
        x = std::min(x, px);
        y = std::min(y, py);
        w = std::max(r0, px) - x;
        h = std::max(b0, py) - y;
    }
};

inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

} // namespace hp

#endif
