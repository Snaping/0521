#pragma once
#ifndef HANDPAINT_RENDER_H
#define HANDPAINT_RENDER_H

#include "Common.h"
#include "Stroke.h"
#include <vector>
#include <memory>

namespace hp {

class Renderer {
public:
    Renderer();
    ~Renderer();

    // 重新分配画布 (DIB section)
    bool create(int width, int height);
    void destroy();

    int width()  const { return m_width; }
    int height() const { return m_height; }
    HBITMAP bitmap() const { return m_hBmp; }
    BYTE* bits() const { return m_pBits; }
    int stride() const { return m_stride; }

    void clear(ColorARGB color = { 255, 245, 245, 245 });

    // 绘制一条已经完成的笔迹 (使用印章)
    void drawStroke(const Stroke& stroke);

    // 重绘全部笔触 (在DIB 上完全重绘
    void redrawAll(const std::vector<std::shared_ptr<Stroke>>& strokes);

    // 绘制到HDC (支持缩放/平移 (world transform)
    void blitTo(HDC hdc, const RectF& viewport, float zoom, Vec2f offset, COLORREF bkColor);

    // 返回受影响的脏矩形 (像素空间)
    RectF dirtyRect() const { return m_dirty; }
    void resetDirty() { m_dirty = RectF(0, 0, 0, 0); }

private:
    int    m_width  = 0;
    int    m_height = 0;
    int    m_stride = 0;
    HBITMAP m_hBmp  = nullptr;
    BYTE*  m_pBits  = nullptr;
    RectF  m_dirty;
};

} // namespace hp

#endif
