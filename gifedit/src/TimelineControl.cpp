#include "TimelineControl.h"
#include "GifDecoder.h"
#include <windowsx.h>

static const int TIMELINE_HEIGHT = 120;
static const int CONTROL_HEIGHT = 30;

TimelineControl::TimelineControl()
    : hwnd_(nullptr)
    , parentHwnd_(nullptr)
    , controlId_(0)
    , selectedIndex_(0)
    , hoverIndex_(-1)
    , dragIndex_(-1)
    , isDragging_(false)
    , scrollPos_(0)
    , thumbWidth_(DEFAULT_THUMB_WIDTH)
    , thumbHeight_(DEFAULT_THUMB_HEIGHT)
    , thumbSpacing_(DEFAULT_THUMB_SPACING)
    , isPlaying_(false)
    , playTimerId_(0)
    , playIndex_(0)
    , decoder_(nullptr)
{
}

TimelineControl::~TimelineControl() {
    ClearThumbnails();
}

bool TimelineControl::Create(HWND parentHwnd, int x, int y, int width, int height, int controlId) {
    parentHwnd_ = parentHwnd;
    controlId_ = controlId;

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = GetWindowClassName();
    wc.hCursor = LoadCursor(nullptr, IDC_HAND);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    RegisterClassW(&wc);

    hwnd_ = CreateWindowExW(
        0,
        GetWindowClassName(),
        L"",
        WS_CHILD | WS_VISIBLE | WS_HSCROLL,
        x, y, width, height,
        parentHwnd,
        (HMENU)controlId,
        GetModuleHandleW(nullptr),
        this);

    return hwnd_ != nullptr;
}

void TimelineControl::Destroy() {
    if (hwnd_) {
        if (isPlaying_ && playTimerId_) {
            KillTimer(hwnd_, playTimerId_);
            isPlaying_ = false;
        }
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
}

LRESULT CALLBACK TimelineControl::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    TimelineControl* control = nullptr;

    if (msg == WM_NCCREATE) {
        CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
        control = (TimelineControl*)cs->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)control);
    } else {
        control = (TimelineControl*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    }

    if (control) {
        return control->HandleMessage(hwnd, msg, wParam, lParam);
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT TimelineControl::HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_PAINT:
            OnPaint(hwnd);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_MOUSEMOVE:
            OnMouseMove(wParam, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_LBUTTONDOWN:
            OnLButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_LBUTTONUP:
            OnLButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_RBUTTONUP:
            OnRButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_MOUSELEAVE:
            OnMouseLeave();
            return 0;

        case WM_TIMER:
            OnTimer();
            return 0;

        case WM_HSCROLL: {
            SCROLLINFO si = {0};
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_HORZ, &si);

            int pos = si.nPos;
            switch (LOWORD(wParam)) {
                case SB_LINELEFT:
                    pos -= 10;
                    break;
                case SB_LINERIGHT:
                    pos += 10;
                    break;
                case SB_PAGELEFT:
                    pos -= thumbWidth_ + thumbSpacing_;
                    break;
                case SB_PAGERIGHT:
                    pos += thumbWidth_ + thumbSpacing_;
                    break;
                case SB_THUMBTRACK:
                    pos = si.nTrackPos;
                    break;
            }

            si.nPos = pos;
            SetScrollInfo(hwnd, SB_HORZ, &si, TRUE);
            scrollPos_ = pos;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_DESTROY:
            ClearThumbnails();
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void TimelineControl::SetFrames(GifDecoder* decoder) {
    decoder_ = decoder;
    RefreshThumbnails();
}

void TimelineControl::RefreshThumbnails() {
    ClearThumbnails();

    if (!decoder_ || !decoder_->IsLoaded()) {
        InvalidateRect(hwnd_, nullptr, TRUE);
        return;
    }

    const FrameList& frames = decoder_->GetFrames();
    thumbnails_.reserve(frames.size());

    for (size_t i = 0; i < frames.size(); i++) {
        ThumbnailInfo info;
        info.index = i;
        info.delay = frames[i].delay;
        info.selected = (i == selectedIndex_);
        info.rect = {0, 0, thumbWidth_, thumbHeight_};

        if (frames[i].bitmap) {
            info.thumbnail = CreateThumbnail(frames[i].bitmap.get(), thumbWidth_, thumbHeight_);
        } else {
            info.thumbnail = new Gdiplus::Bitmap(thumbWidth_, thumbHeight_, PixelFormat32bppARGB);
            Gdiplus::Graphics g(info.thumbnail);
            g.Clear(Gdiplus::Color(200, 200, 200));
        }

        thumbnails_.push_back(info);
    }

    UpdateScrollInfo();
    InvalidateRect(hwnd_, nullptr, TRUE);
}

void TimelineControl::ClearThumbnails() {
    for (auto& thumb : thumbnails_) {
        delete thumb.thumbnail;
    }
    thumbnails_.clear();
}

Gdiplus::Bitmap* TimelineControl::CreateThumbnail(Gdiplus::Bitmap* source, int thumbWidth, int thumbHeight) {
    if (!source) return nullptr;

    Gdiplus::Bitmap* thumb = new Gdiplus::Bitmap(thumbWidth, thumbHeight, PixelFormat32bppARGB);
    Gdiplus::Graphics g(thumb);

    g.Clear(Gdiplus::Color(240, 240, 240));

    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);

    UINT srcWidth = source->GetWidth();
    UINT srcHeight = source->GetHeight();

    float scaleX = (float)thumbWidth / srcWidth;
    float scaleY = (float)thumbHeight / srcHeight;
    float scale = min(scaleX, scaleY);

    int drawWidth = (int)(srcWidth * scale);
    int drawHeight = (int)(srcHeight * scale);
    int offsetX = (thumbWidth - drawWidth) / 2;
    int offsetY = (thumbHeight - drawHeight) / 2;

    g.DrawImage(source, offsetX, offsetY, drawWidth, drawHeight);

    return thumb;
}

void TimelineControl::SelectFrame(size_t index) {
    if (index >= thumbnails_.size()) return;

    for (auto& thumb : thumbnails_) {
        thumb.selected = false;
    }
    thumbnails_[index].selected = true;
    selectedIndex_ = index;

    if (selectionCallback_) {
        selectionCallback_(index);
    }

    InvalidateRect(hwnd_, nullptr, FALSE);
}

void TimelineControl::OnPaint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    RECT clientRect;
    GetClientRect(hwnd, &clientRect);

    Gdiplus::Graphics graphics(hdc);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(30, 30, 30));
    graphics.FillRectangle(&bgBrush, 0, 0, clientRect.right, clientRect.bottom);

    Gdiplus::SolidBrush timelineBg(Gdiplus::Color(45, 45, 45));
    graphics.FillRectangle(&timelineBg, 0, 0, clientRect.right, TIMELINE_HEIGHT);

    if (thumbnails_.empty()) {
        Gdiplus::SolidBrush textBrush(Gdiplus::Color(150, 150, 150));
        Gdiplus::Font font(L"Segoe UI", 12);
        graphics.DrawString(L"Open a GIF file to see frames", -1, &font,
            Gdiplus::PointF(20, (TIMELINE_HEIGHT - 20) / 2), &textBrush);
    } else {
        int totalWidth = (int)(thumbnails_.size() * (thumbWidth_ + thumbSpacing_)) + thumbSpacing_;

        int x = thumbSpacing_ - scrollPos_;
        for (size_t i = 0; i < thumbnails_.size(); i++) {
            ThumbnailInfo& thumb = thumbnails_[i];

            thumb.rect.left = x;
            thumb.rect.right = x + thumbWidth_;
            thumb.rect.top = (TIMELINE_HEIGHT - thumbHeight_) / 2 - 10;
            thumb.rect.bottom = thumb.rect.top + thumbHeight_;

            if (thumb.rect.right < 0 || thumb.rect.left > clientRect.right) {
                x += thumbWidth_ + thumbSpacing_;
                continue;
            }

            if (thumb.selected) {
                Gdiplus::Pen selectPen(Gdiplus::Color(0, 120, 215), 3);
                graphics.DrawRectangle(&selectPen,
                    thumb.rect.left - 2, thumb.rect.top - 2,
                    thumbWidth_ + 4, thumbHeight_ + 4);
            } else if ((int)i == hoverIndex_) {
                Gdiplus::Pen hoverPen(Gdiplus::Color(100, 100, 100), 1);
                graphics.DrawRectangle(&hoverPen,
                    thumb.rect.left - 1, thumb.rect.top - 1,
                    thumbWidth_ + 2, thumbHeight_ + 2);
            }

            if (thumb.thumbnail) {
                graphics.DrawImage(thumb.thumbnail,
                    thumb.rect.left, thumb.rect.top,
                    thumbWidth_, thumbHeight_);
            }

            wchar_t label[64];
            swprintf_s(label, L"#%zu", i);
            Gdiplus::SolidBrush labelBrush(Gdiplus::Color(200, 200, 200));
            Gdiplus::Font labelFont(L"Segoe UI", 9);
            graphics.DrawString(label, -1, &labelFont,
                Gdiplus::PointF((Gdiplus::REAL)thumb.rect.left,
                    (Gdiplus::REAL)(thumb.rect.bottom + 2)),
                &labelBrush);

            wchar_t delayLabel[64];
            swprintf_s(delayLabel, L"%ums", thumb.delay);
            graphics.DrawString(delayLabel, -1, &labelFont,
                Gdiplus::PointF((Gdiplus::REAL)thumb.rect.left,
                    (Gdiplus::REAL)(thumb.rect.bottom + 14)),
                &labelBrush);

            x += thumbWidth_ + thumbSpacing_;
        }

        if (isDragging_ && dragIndex_ >= 0 && dragIndex_ < (int)thumbnails_.size()) {
            POINT cursorPos;
            GetCursorPos(&cursorPos);
            ScreenToClient(hwnd, &cursorPos);

            Gdiplus::Bitmap* dragThumb = thumbnails_[dragIndex_].thumbnail;
            if (dragThumb) {
                Gdiplus::Pen dragPen(Gdiplus::Color(255, 200, 0), 2);
                graphics.DrawRectangle(&dragPen,
                    cursorPos.x - thumbWidth_ / 2,
                    cursorPos.y - thumbHeight_ / 2,
                    thumbWidth_, thumbHeight_);

                Gdiplus::ColorMatrix matrix = {1.0f, 0, 0, 0, 0,
                                                0, 1.0f, 0, 0, 0,
                                                0, 0, 1.0f, 0, 0,
                                                0, 0, 0, 0.5f, 0,
                                                0, 0, 0, 0, 1.0f};
                Gdiplus::ImageAttributes attr;
                attr.SetColorMatrix(&matrix);

                graphics.DrawImage(dragThumb,
                    Gdiplus::Rect(cursorPos.x - thumbWidth_ / 2,
                                  cursorPos.y - thumbHeight_ / 2,
                                  thumbWidth_, thumbHeight_),
                    0, 0, thumbWidth_, thumbHeight_,
                    Gdiplus::UnitPixel, &attr);
            }
        }
    }

    Gdiplus::SolidBrush controlBg(Gdiplus::Color(35, 35, 35));
    graphics.FillRectangle(&controlBg, 0, TIMELINE_HEIGHT, clientRect.right, CONTROL_HEIGHT);

    EndPaint(hwnd, &ps);
}

void TimelineControl::OnMouseMove(WPARAM wParam, int x, int y) {
    if (isDragging_) {
        InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }

    int newHover = HitTest(x, y);
    if (newHover != hoverIndex_) {
        hoverIndex_ = newHover;
        InvalidateRect(hwnd_, nullptr, FALSE);

        TRACKMOUSEEVENT tme = {0};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd_;
        TrackMouseEvent(&tme);
    }
}

void TimelineControl::OnLButtonDown(int x, int y) {
    int hit = HitTest(x, y);
    if (hit >= 0) {
        dragIndex_ = hit;
        isDragging_ = true;
        dragStartPoint_ = {x, y};
        SetCapture(hwnd_);
    }
}

void TimelineControl::OnLButtonUp(int x, int y) {
    if (isDragging_ && dragIndex_ >= 0) {
        int target = HitTest(x, y);
        if (target >= 0 && target != dragIndex_) {
            if (dragDropCallback_) {
                dragDropCallback_(dragIndex_, target);
            }
        } else {
            SelectFrame(dragIndex_);
        }
    }

    isDragging_ = false;
    dragIndex_ = -1;
    ReleaseCapture();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void TimelineControl::OnRButtonUp(int x, int y) {
    int hit = HitTest(x, y);
    if (hit >= 0) {
        SelectFrame(hit);
        if (contextMenuCallback_) {
            POINT pt = {x, y};
            ClientToScreen(hwnd_, &pt);
            contextMenuCallback_(hit, pt);
        }
    }
}

void TimelineControl::OnMouseLeave() {
    hoverIndex_ = -1;
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void TimelineControl::OnTimer() {
    if (!isPlaying_) return;

    playIndex_++;
    if (playIndex_ >= thumbnails_.size()) {
        playIndex_ = 0;
    }

    SelectFrame(playIndex_);
}

int TimelineControl::HitTest(int x, int y) const {
    if (y > TIMELINE_HEIGHT) return -1;

    for (const auto& thumb : thumbnails_) {
        if (x >= thumb.rect.left && x <= thumb.rect.right &&
            y >= thumb.rect.top && y <= thumb.rect.bottom) {
            return (int)thumb.index;
        }
    }

    return -1;
}

void TimelineControl::UpdateScrollInfo() {
    RECT clientRect;
    GetClientRect(hwnd_, &clientRect);

    int totalWidth = (int)(thumbnails_.size() * (thumbWidth_ + thumbSpacing_)) + thumbSpacing_;

    SCROLLINFO si = {0};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = totalWidth;
    si.nPage = clientRect.right;
    si.nPos = scrollPos_;
    SetScrollInfo(hwnd_, SB_HORZ, &si, TRUE);
}
