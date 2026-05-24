#include "Render.h"
#include "Brush.h"

namespace hp {

Renderer::Renderer() = default;

Renderer::~Renderer() {
    destroy();
}

bool Renderer::create(int width, int height) {
    destroy();
    if (width <= 0 || height <= 0) return false;

    m_width = width;
    m_height = height;
    m_stride = ((width * 4 + 3) / 4) * 4; // 4字节对齐

    HDC hdcScreen = GetDC(nullptr);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height; // 顶向下 DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    m_hBmp = CreateDIBSection(hdcScreen, &bmi, DIB_RGB_COLORS, (void**)&m_pBits, nullptr, 0);
    ReleaseDC(nullptr, hdcScreen);

    if (!m_hBmp) {
        m_width = m_height = m_stride = 0;
        m_pBits = nullptr;
        return false;
    }
    clear();
    return true;
}

void Renderer::destroy() {
    if (m_hBmp) {
        DeleteObject(m_hBmp);
        m_hBmp = nullptr;
    }
    m_pBits = nullptr;
    m_width = m_height = m_stride = 0;
}

void Renderer::clear(ColorARGB color) {
    if (!m_pBits) return;
    uint32_t pixel = ((uint32_t)color.a << 24) | ((uint32_t)color.r << 16) | ((uint32_t)color.g << 8) | (uint32_t)color.b;
    // BGRA 顺序: B, G, R, A
    uint8_t b = color.b, g = color.g, r = color.r, a = color.a;
    for (int y = 0; y < m_height; y++) {
        BYTE* row = m_pBits + y * m_stride;
        for (int x = 0; x < m_width; x++) {
            row[x * 4 + 0] = b;
            row[x * 4 + 1] = g;
            row[x * 4 + 2] = r;
            row[x * 4 + 3] = a;
        }
    }
}

void Renderer::drawStroke(const Stroke& stroke) {
    if (!m_pBits) return;
    const auto& samples = stroke.samples;
    if (samples.empty()) return;

    const StrokeStyle& style = stroke.style;

    for (size_t i = 0; i < samples.size(); i++) {
        const RenderedSample& s = samples[i];
        float size = s.size;
        float pressure = s.pressure;
        float alpha = style.flow * pressure;

        BrushStamp stamp = Brush::makeStamp(style, size);
        Brush::stampToSurface(m_pBits, m_stride, 4, m_width, m_height,
                               stamp, s.pos, style.color, alpha, style.alphaBlend);
    }
}

void Renderer::redrawAll(const std::vector<std::shared_ptr<Stroke>>& strokes) {
    clear();
    for (auto& stk : strokes) {
        if (stk && stk->finalized) {
            drawStroke(*stk);
        }
    }
}

void Renderer::blitTo(HDC hdc, const RectF& viewport, float zoom, Vec2f offset, COLORREF bkColor) {
    if (!m_hBmp || !m_pBits) return;

    // 使用 GDI+ 做缩放抗锯齿
    // 先创建一个临时 HDC 来选入 DIB
    HDC hdcMem = CreateCompatibleDC(hdc);
    HGDIOBJ oldBmp = SelectObject(hdcMem, m_hBmp);

    // 背景填充
    RECT rc;
    rc.left = (LONG)viewport.x;
    rc.top = (LONG)viewport.y;
    rc.right = (LONG)(viewport.x + viewport.w);
    rc.bottom = (LONG)(viewport.y + viewport.h);
    HBRUSH hBk = CreateSolidBrush(bkColor);
    FillRect(hdc, &rc, hBk);
    DeleteObject(hBk);

    // 使用 GDI 的 StretchBlt (HALFTONE)
    int mode = SetStretchBltMode(hdc, HALFTONE);
    SetBrushOrgEx(hdc, 0, 0, nullptr);

    float srcX = -offset.x / zoom;
    float srcY = -offset.y / zoom;
    float srcW = viewport.w / zoom;
    float srcH = viewport.h / zoom;

    // 边界裁剪
    int sX = (int)srcX, sY = (int)srcY, sW = (int)srcW, sH = (int)srcH;
    int dX = (int)viewport.x, dY = (int)viewport.y, dW = (int)viewport.w, dH = (int)viewport.h;

    if (sX < 0) { dX += (int)((-sX) * zoom); dW -= (int)((-sX) * zoom); sW += sX; sX = 0; }
    if (sY < 0) { dY += (int)((-sY) * zoom); dH -= (int)((-sY) * zoom); sH += sY; sY = 0; }
    if (sX + sW > m_width)  { int extra = sX + sW - m_width;  sW -= extra; dW -= (int)(extra * zoom); }
    if (sY + sH > m_height) { int extra = sY + sH - m_height; sH -= extra; dH -= (int)(extra * zoom); }

    if (sW > 0 && sH > 0 && dW > 0 && dH > 0) {
        StretchBlt(hdc, dX, dY, dW, dH, hdcMem, sX, sY, sW, sH, SRCCOPY);
    }

    SetStretchBltMode(hdc, mode);
    SelectObject(hdcMem, oldBmp);
    DeleteDC(hdcMem);
}

} // namespace hp
