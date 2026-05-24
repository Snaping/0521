#include "Smoothing.h"
#include <cmath>

namespace hp {

// 速度感压模拟：速度越快，压力越小
float computeSpeedPressure(float distancePx, uint32_t dtMs, float basePressure) {
    if (dtMs == 0) return basePressure;
    float speed = distancePx / (dtMs / 1000.0f); // 像素/秒
    // 速度映射: 0 px/s -> 1.0 (最大压力), 3000 px/s -> 0.15 (最小)
    float normalized = clampf(speed / 3000.0f, 0.f, 1.f);
    float speedPressure = 1.0f - normalized * 0.85f; // 1.0 -> 0.15
    // 与基础压力混合
    return clampf(basePressure * 0.3f + speedPressure * 0.7f, 0.05f, 1.0f);
}

static float computeSize(const StrokeStyle& style, float pressure) {
    float variation = style.sizeVariation;
    return style.baseSize * (1.0f - variation + variation * pressure);
}

// ============ Catmull-Rom 样条 ============
static Vec2f catmullRomPoint(const Vec2f& p0, const Vec2f& p1,
                              const Vec2f& p2, const Vec2f& p3, float t) {
    float t2 = t * t;
    float t3 = t2 * t;
    float c0 = 0.5f * (2.0f * p1.x);
    float c1 = 0.5f * (-p0.x + p2.x);
    float c2 = 0.5f * (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x);
    float c3 = 0.5f * (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x);
    float x = c0 + c1 * t + c2 * t2 + c3 * t3;
    c0 = 0.5f * (2.0f * p1.y);
    c1 = 0.5f * (-p0.y + p2.y);
    c2 = 0.5f * (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y);
    c3 = 0.5f * (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y);
    float y = c0 + c1 * t + c2 * t2 + c3 * t3;
    return Vec2f(x, y);
}

static float catmullRomPressure(float p0, float p1, float p2, float p3, float t) {
    float t2 = t * t;
    float t3 = t2 * t;
    float c0 = 0.5f * (2.0f * p1);
    float c1 = 0.5f * (-p0 + p2);
    float c2 = 0.5f * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3);
    float c3 = 0.5f * (-p0 + 3.0f * p1 - 3.0f * p2 + p3);
    return c0 + c1 * t + c2 * t2 + c3 * t3;
}

void Smoothing::catmullRom(const std::vector<InputPoint>& input,
                            std::vector<RenderedSample>& out,
                            const StrokeStyle& style,
                            int subdivisions) {
    int n = (int)input.size();
    if (n < 2) return;

    float totalSpacing = style.baseSize * style.spacing;
    float minStep = std::max(1.0f, totalSpacing * 0.5f);

    for (int i = 0; i < n - 1; i++) {
        Vec2f p0 = (i > 0) ? input[i - 1].pos : input[i].pos;
        Vec2f p1 = input[i].pos;
        Vec2f p2 = input[i + 1].pos;
        Vec2f p3 = (i + 2 < n) ? input[i + 2].pos : input[i + 1].pos;

        float pr0 = (i > 0) ? input[i - 1].pressure : input[i].pressure;
        float pr1 = input[i].pressure;
        float pr2 = input[i + 1].pressure;
        float pr3 = (i + 2 < n) ? input[i + 2].pressure : input[i + 1].pressure;

        int steps = subdivisions;
        for (int s = 0; s <= steps; s++) {
            float t = (float)s / (float)steps;
            Vec2f pt = catmullRomPoint(p0, p1, p2, p3, t);
            float pressure = catmullRomPressure(pr0, pr1, pr2, pr3, t);
            pressure = clampf(pressure, 0.05f, 1.0f);

            // 间距检查：避免过度采样
            if (!out.empty()) {
                float d = (out.back().pos - pt).length();
                if (d < minStep && s < steps) continue;
            }

            RenderedSample sample;
            sample.pos = pt;
            sample.pressure = pressure;
            sample.size = computeSize(style, pressure);
            out.push_back(sample);
        }
    }
}

// ============ Chaikin 角点切割 ============
void Smoothing::chaikin(const std::vector<InputPoint>& input,
                          std::vector<RenderedSample>& out,
                          const StrokeStyle& style,
                          int iterations) {
    std::vector<Vec2f> points;
    std::vector<float> pressures;
    for (auto& p : input) {
        points.push_back(p.pos);
        pressures.push_back(p.pressure);
    }

    for (int iter = 0; iter < iterations; iter++) {
        if ((int)points.size() < 3) break;
        std::vector<Vec2f> newPts;
        std::vector<float> newPr;
        newPts.push_back(points[0]);
        newPr.push_back(pressures[0]);
        for (size_t i = 0; i + 1 < points.size(); i++) {
            Vec2f p0 = points[i];
            Vec2f p1 = points[i + 1];
            float pr0 = pressures[i];
            float pr1 = pressures[i + 1];
            Vec2f q = p0 * 0.75f + p1 * 0.25f;
            Vec2f r = p0 * 0.25f + p1 * 0.75f;
            float qpr = pr0 * 0.75f + pr1 * 0.25f;
            float rpr = pr0 * 0.25f + pr1 * 0.75f;
            newPts.push_back(q);
            newPts.push_back(r);
            newPr.push_back(qpr);
            newPr.push_back(rpr);
        }
        newPts.push_back(points.back());
        newPr.push_back(pressures.back());
        points.swap(newPts);
        pressures.swap(newPr);
    }

    float spacing = std::max(1.0f, style.baseSize * style.spacing);
    for (size_t i = 0; i < points.size(); i++) {
        if (!out.empty()) {
            float d = (out.back().pos - points[i]).length();
            if (d < spacing * 0.5f && i + 1 < points.size()) continue;
        }
        RenderedSample s;
        s.pos = points[i];
        s.pressure = clampf(pressures[i], 0.05f, 1.0f);
        s.size = computeSize(style, s.pressure);
        out.push_back(s);
    }
}

// ============ Schmidt 低通 (指数移动平均) ============
void Smoothing::schmidtLowPass(const std::vector<InputPoint>& input,
                                 std::vector<RenderedSample>& out,
                                 const StrokeStyle& style,
                                 float alpha) {
    if (input.empty()) return;
    Vec2f smoothed = input[0].pos;
    float smoothedPr = input[0].pressure;
    float spacing = std::max(1.0f, style.baseSize * style.spacing);

    for (size_t i = 0; i < input.size(); i++) {
        smoothed = smoothed * (1.f - alpha) + input[i].pos * alpha;
        smoothedPr = smoothedPr * (1.f - alpha) + input[i].pressure * alpha;

        if (!out.empty()) {
            float d = (out.back().pos - smoothed).length();
            if (d < spacing * 0.5f && i + 1 < input.size()) continue;
        }

        RenderedSample s;
        s.pos = smoothed;
        s.pressure = clampf(smoothedPr, 0.05f, 1.0f);
        s.size = computeSize(style, s.pressure);
        out.push_back(s);
    }
}

// ============ 线性 (无平滑) ============
void Smoothing::linear(const std::vector<InputPoint>& input,
                         std::vector<RenderedSample>& out,
                         const StrokeStyle& style,
                         float stepPx) {
    if (input.empty()) return;
    for (size_t i = 0; i < input.size(); i++) {
        const auto& p = input[i];
        float pressure = p.pressure;
        if (i > 0) {
            float d = (p.pos - input[i - 1].pos).length();
            uint32_t dt = p.timestampMs - input[i - 1].timestampMs;
            pressure = computeSpeedPressure(d, dt, p.pressure);
        }
        RenderedSample s;
        s.pos = p.pos;
        s.pressure = clampf(pressure, 0.05f, 1.0f);
        s.size = computeSize(style, s.pressure);
        out.push_back(s);
    }
}

} // namespace hp
