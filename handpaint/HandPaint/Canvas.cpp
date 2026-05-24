#include "Canvas.h"
#include "Smoothing.h"
#include "Brush.h"

namespace hp {

Canvas::Canvas() = default;
Canvas::~Canvas() { destroy(); }

bool Canvas::create(int width, int height) {
    destroy();
    return m_renderer.create(width, height);
}

void Canvas::destroy() {
    m_renderer.destroy();
    m_strokes.clear();
    m_undoStack.clear();
    m_current = nullptr;
}

void Canvas::zoomAt(float factor, Vec2f screenPt) {
    Vec2f canvasPt = screenToCanvas(screenPt);
    float newZoom = clampf(m_zoom * factor, 0.1f, 16.f);
    Vec2f newScreen = canvasPt * newZoom;
    m_offset = screenPt - newScreen;
    m_zoom = newZoom;
}

void Canvas::panBy(Vec2f delta) {
    m_offset = m_offset + delta;
}

Vec2f Canvas::screenToCanvas(Vec2f screenPt) const {
    return (screenPt - m_offset) / m_zoom;
}

Vec2f Canvas::canvasToScreen(Vec2f canvasPt) const {
    return canvasPt * m_zoom + m_offset;
}

void Canvas::beginStroke(const StrokeStyle& style) {
    m_current = std::make_shared<Stroke>();
    m_current->style = style;
}

void Canvas::addPointToCurrentStroke(const InputPoint& pt) {
    if (!m_current) return;
    m_current->addPoint(pt);
    // 使用当前平滑方法重新构建
    m_current->rebuildSamples(smoothingMethod);
    // 实时增量渲染：重绘当前已存储的笔迹 + 当前正在绘制的
    renderCurrentStroke();
}

void Canvas::endStroke() {
    if (m_current) {
        m_current->finalize();
        // 最终再重建一次，确保最终效果
        m_current->rebuildSamples(smoothingMethod);
        m_strokes.push_back(m_current);
        m_undoStack.clear();
        m_current = nullptr;
        renderAll();
    }
}

void Canvas::cancelStroke() {
    m_current = nullptr;
    renderAll();
}

void Canvas::undo() {
    if (m_strokes.empty()) return;
    m_undoStack.push_back(m_strokes.back());
    m_strokes.pop_back();
    renderAll();
}

void Canvas::redo() {
    if (m_undoStack.empty()) return;
    m_strokes.push_back(m_undoStack.back());
    m_undoStack.pop_back();
    renderAll();
}

void Canvas::clear() {
    m_strokes.clear();
    m_undoStack.clear();
    m_current = nullptr;
    renderAll();
}

void Canvas::renderAll() {
    m_renderer.clear({255, 245, 245, 245});
    for (auto& s : m_strokes) {
        if (s) m_renderer.drawStroke(*s);
    }
}

void Canvas::renderCurrentStroke() {
    // 先清屏再重绘所有已完成的 + 当前正在画的
    m_renderer.clear({255, 245, 245, 245});
    for (auto& s : m_strokes) {
        if (s) m_renderer.drawStroke(*s);
    }
    if (m_current) {
        m_renderer.drawStroke(*m_current);
    }
}

void Canvas::blit(HDC hdc) {
    COLORREF bk = RGB(245, 245, 245);
    m_renderer.blitTo(hdc, m_viewport, m_zoom, m_offset, bk);
}

} // namespace hp
