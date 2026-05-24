#pragma once
#ifndef HANDPAINT_CANVAS_H
#define HANDPAINT_CANVAS_H

#include "Common.h"
#include "Stroke.h"
#include "Render.h"
#include <vector>
#include <memory>

namespace hp {

class Canvas {
public:
    Canvas();
    ~Canvas();

    bool create(int width, int height);
    void destroy();

    // 视图变换
    void setViewport(const RectF& vp) { m_viewport = vp; }
    RectF viewport() const { return m_viewport; }

    void setZoom(float z) { m_zoom = clampf(z, 0.1f, 16.f); }
    float zoom() const { return m_zoom; }

    void setOffset(Vec2f off) { m_offset = off; }
    Vec2f offset() const { return m_offset; }

    void zoomAt(float factor, Vec2f screenPt);
    void panBy(Vec2f delta);

    // 屏幕坐标 -> 画布坐标
    Vec2f screenToCanvas(Vec2f screenPt) const;
    // 画布坐标 -> 屏幕坐标
    Vec2f canvasToScreen(Vec2f canvasPt) const;

    // 笔触管理
    void beginStroke(const StrokeStyle& style);
    void addPointToCurrentStroke(const InputPoint& pt);
    void endStroke();
    void cancelStroke();
    bool hasCurrentStroke() const { return m_current != nullptr; }

    void undo();
    void redo();
    void clear();

    // 渲染
    void renderAll();
    void renderCurrentStroke();
    void blit(HDC hdc);

    Renderer& renderer() { return m_renderer; }

    int width()  const { return m_renderer.width(); }
    int height() const { return m_renderer.height(); }

    size_t strokeCount() const { return m_strokes.size(); }
    size_t undoStackSize() const { return m_undoStack.size(); }

    SmoothingMethod smoothingMethod = SmoothingMethod::CatmullRom;

private:
    Renderer m_renderer;
    std::vector<std::shared_ptr<Stroke>> m_strokes;
    std::vector<std::shared_ptr<Stroke>> m_undoStack;
    std::shared_ptr<Stroke> m_current = nullptr;

    RectF m_viewport;
    float m_zoom = 1.0f;
    Vec2f m_offset = { 0.f, 0.f };
};

} // namespace hp

#endif
