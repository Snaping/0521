#pragma once
#ifndef HANDPAINT_STROKE_H
#define HANDPAINT_STROKE_H

#include "Common.h"
#include <vector>

namespace hp {

struct InputPoint {
    Vec2f pos;
    float pressure;  // 0..1
    uint32_t timestampMs;
    InputPoint() : pressure(0.f), timestampMs(0) {}
    InputPoint(Vec2f p, float pr, uint32_t t)
        : pos(p), pressure(pr), timestampMs(t) {}
};

enum class SmoothingMethod {
    None = 0,
    CatmullRom,
    Chaikin,
    SchmidtLowPass,
};

enum class BrushType {
    Round = 0,
    Square,
    Textured,
};

struct StrokeStyle {
    BrushType brushType = BrushType::Round;
    float baseSize = 6.f;           // 基础尺寸 (像素)
    float sizeVariation = 0.65f;    // 压感引起的粗细变化 0..1
    ColorARGB color = { 255, 30, 30, 30 };
    float flow = 0.85f;             // 笔刷叠加流量 0..1
    float spacing = 0.25f;          // 笔触间距 (相对于尺寸)
    bool  alphaBlend = true;        // 启用透明压力叠加
    float softness = 0.55f;         // 软边 0..1 (仅圆头/方头)
    int   textureSeed = 0;          // 纹理笔刷的随机种子
};

struct RenderedSample {
    Vec2f pos;
    float pressure;
    float size;       // 根据压感/速度计算的最终尺寸
};

class Stroke {
public:
    StrokeStyle style;
    std::vector<InputPoint> rawPoints;
    std::vector<RenderedSample> samples;    // 平滑后采样
    bool finalized = false;

    void addPoint(const InputPoint& p);
    void finalize();
    void rebuildSamples(SmoothingMethod method);
    RectF bounds() const;

private:
    void computeSamplesFromRaw();
};

} // namespace hp

#endif
