#include "Brush.h"
#include <cmath>
#include <cstring>

namespace hp {

void BrushStamp::init(int sz) {
    size = std::max(1, sz);
    mask.resize(size * size, 0.f);
}

void Brush::buildRound(BrushStamp& s, float softness) {
    int cx = s.size / 2;
    int cy = s.size / 2;
    float radius = s.size * 0.5f;
    float softRadius = radius * softness;
    float hardRadius = radius - softRadius;
    if (hardRadius < 0.f) hardRadius = 0.f;

    for (int y = 0; y < s.size; y++) {
        for (int x = 0; x < s.size; x++) {
            float dx = (float)(x - cx);
            float dy = (float)(y - cy);
            float d = std::sqrt(dx * dx + dy * dy);
            if (d <= hardRadius) {
                s.at(x, y) = 1.0f;
            } else if (d <= radius) {
                float t = (d - hardRadius) / std::max(1e-6f, softRadius);
                s.at(x, y) = 1.0f - t;
            } else {
                s.at(x, y) = 0.f;
            }
        }
    }
}

void Brush::buildSquare(BrushStamp& s, float softness) {
    float half = s.size * 0.5f;
    float soft = half * softness;
    float hard = half - soft;
    if (hard < 0.f) hard = 0.f;

    for (int y = 0; y < s.size; y++) {
        for (int x = 0; x < s.size; x++) {
            float dx = std::abs((float)x - half + 0.5f);
            float dy = std::abs((float)y - half + 0.5f);
            float maxd = std::max(dx, dy);
            if (maxd <= hard) {
                s.at(x, y) = 1.0f;
            } else if (maxd <= half) {
                float t = (maxd - hard) / std::max(1e-6f, soft);
                s.at(x, y) = 1.0f - t;
            } else {
                s.at(x, y) = 0.f;
            }
        }
    }
}

// 简易伪随机噪声
static uint32_t hashSeed(uint32_t seed, int x, int y) {
    uint32_t h = seed;
    h ^= (uint32_t)x * 2654435761u;
    h ^= (uint32_t)y * 40503u;
    h = (h ^ (h >> 16)) * 0x45d9f3bu;
    h = (h ^ (h >> 16)) * 0x45d9f3bu;
    return h ^ (h >> 16);
}

void Brush::buildTextured(BrushStamp& s, int seed) {
    int cx = s.size / 2;
    int cy = s.size / 2;
    float radius = s.size * 0.5f;

    for (int y = 0; y < s.size; y++) {
        for (int x = 0; x < s.size; x++) {
            float dx = (float)(x - cx);
            float dy = (float)(y - cy);
            float d = std::sqrt(dx * dx + dy * dy);
            if (d > radius) {
                s.at(x, y) = 0.f;
                continue;
            }
            // 基础圆形软边
            float base = 1.0f - d / radius;
            base = base * base;
            // 颗粒噪声
            uint32_t h = hashSeed((uint32_t)seed, x, y);
            float noise = (float)(h & 0xFFFF) / 65535.0f; // 0..1
            noise = noise * 0.8f + 0.2f; // 让它不至于完全透明
            s.at(x, y) = base * noise;
        }
    }
}

BrushStamp Brush::makeStamp(const StrokeStyle& style, float size) {
    int sz = std::max(1, (int)std::ceil(size));
    if (sz % 2 == 0) sz++; // 奇数便于中心对齐
    BrushStamp stamp;
    stamp.init(sz);
    float softness = clampf(style.softness, 0.f, 1.f);
    switch (style.brushType) {
        case BrushType::Round:
            buildRound(stamp, softness);
            break;
        case BrushType::Square:
            buildSquare(stamp, softness);
            break;
        case BrushType::Textured:
            buildTextured(stamp, style.textureSeed);
            break;
    }
    return stamp;
}

void Brush::stampToSurface(BYTE* pixels, int stride, int bpp,
                            int width, int height,
                            const BrushStamp& stamp,
                            Vec2f center,
                            const ColorARGB& color,
                            float alpha,
                            bool alphaBlend) {
    if (bpp != 4) return; // 仅支持 BGRA

    int stampSize = stamp.size;
    int half = stampSize / 2;
    int cx = (int)std::round(center.x) - half;
    int cy = (int)std::round(center.y) - half;

    int xStart = std::max(0, cx);
    int yStart = std::max(0, cy);
    int xEnd = std::min(width, cx + stampSize);
    int yEnd = std::min(height, cy + stampSize);

    if (xStart >= xEnd || yStart >= yEnd) return;

    for (int y = yStart; y < yEnd; y++) {
        BYTE* row = pixels + y * stride;
        int sy = y - cy;
        for (int x = xStart; x < xEnd; x++) {
            int sx = x - cx;
            float mask = stamp.at(sx, sy);
            if (mask <= 0.001f) continue;
            float a = mask * alpha * (color.a / 255.f);
            if (a <= 0.001f) continue;
            if (a > 1.f) a = 1.f;

            BYTE* dst = row + x * 4;
            // BGRA 格式: B, G, R, A
            uint8_t srcB = color.b;
            uint8_t srcG = color.g;
            uint8_t srcR = color.r;
            uint8_t srcA = (uint8_t)(a * 255.f);

            if (alphaBlend) {
                // 已有像素
                uint8_t dstB = dst[0];
                uint8_t dstG = dst[1];
                uint8_t dstR = dst[2];
                uint8_t dstA = dst[3];

                float srcAlpha = a;
                float dstAlpha = dstA / 255.f;
                float outAlpha = srcAlpha + dstAlpha * (1.f - srcAlpha);
                if (outAlpha <= 0.001f) continue;

                float invOut = 1.f / outAlpha;
                float rB = (srcB * srcAlpha + dstB * dstAlpha * (1.f - srcAlpha)) * invOut;
                float rG = (srcG * srcAlpha + dstG * dstAlpha * (1.f - srcAlpha)) * invOut;
                float rR = (srcR * srcAlpha + dstR * dstAlpha * (1.f - srcAlpha)) * invOut;

                dst[0] = (uint8_t)clampf(rB, 0.f, 255.f);
                dst[1] = (uint8_t)clampf(rG, 0.f, 255.f);
                dst[2] = (uint8_t)clampf(rR, 0.f, 255.f);
                dst[3] = (uint8_t)clampf(outAlpha * 255.f, 0.f, 255.f);
            } else {
                dst[0] = srcB;
                dst[1] = srcG;
                dst[2] = srcR;
                dst[3] = srcA;
            }
        }
    }
}

} // namespace hp
