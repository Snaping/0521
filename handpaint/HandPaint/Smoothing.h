#pragma once
#ifndef HANDPAINT_SMOOTHING_H
#define HANDPAINT_SMOOTHING_H

#include "Common.h"
#include "Stroke.h"
#include <vector>

namespace hp {

class Smoothing {
public:
    // 基于原始输入点，输出均匀采样点（不含粗细/压感点
    static void catmullRom(const std::vector<InputPoint>& input,
                           std::vector<RenderedSample>& out,
                           const StrokeStyle& style,
                           int subdivisions = 8);

    // Chaikin 角点切割（可迭代平滑（Chaikin's corner-cutting algorithm
    static void chaikin(const std::vector<InputPoint>& input,
                          std::vector<RenderedSample>& out,
                          const StrokeStyle& style,
                          int iterations = 3);

    // Schmidt 低通（指数移动平均平滑原始点)
    static void schmidtLowPass(const std::vector<InputPoint>& input,
                                std::vector<RenderedSample>& out,
                                const StrokeStyle& style,
                                float alpha = 0.35f);

    // 速度->压力，无平滑，直接输出 (for SmoothingMethod::None
    static void linear(const std::vector<InputPoint>& input,
                         std::vector<RenderedSample>& out,
                         const StrokeStyle& style,
                         float stepPx = 1.5f);
};

// 速度感压模拟工具：根据两点间的时间/像素 -> 压力值
float computeSpeedPressure(float distancePx, uint32_t dtMs, float basePressure);

} // namespace hp

#endif
