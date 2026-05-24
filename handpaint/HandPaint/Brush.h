#pragma once
#ifndef HANDPAINT_BRUSH_H
#define HANDPAINT_BRUSH_H

#include "Common.h"
#include "Stroke.h"
#include <vector>

namespace hp {

struct BrushStamp {
    int size;              // 像素宽度 (正方形)
    std::vector<float> mask; // 大小 size*size, 值 0..1 表示透明度
    BrushStamp() : size(0) {}
    void init(int sz);
    float at(int x, int y) const { return mask[y * size + x]; }
    float& at(int x, int y) { return mask[y * size + x]; }
};

class Brush {
public:
    // 根据样式生成一个固定大小的印章 (stamp)
    static BrushStamp makeStamp(const StrokeStyle& style, float size);

    // 圆头: 圆形高斯软边
    static void buildRound(BrushStamp& s, float softness);
    // 方头: 矩形带圆角
    static void buildSquare(BrushStamp& s, float softness);
    // 纹理: 基于随机噪声的颗粒印章
    static void buildTextured(BrushStamp& s, int seed);

    // 将印章以指定位置、透明度、颜色 打到画布上 (抗锯齿 & 透明叠加)
    static void stampToSurface(BYTE* pixels, int stride, int bpp,
                               int width, int height,
                               const BrushStamp& stamp,
                               Vec2f center,
                               const ColorARGB& color,
                               float alpha,
                               bool alphaBlend);
};

} // namespace hp

#endif
