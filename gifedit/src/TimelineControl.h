#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <functional>

#pragma comment(lib, "gdiplus.lib")

class TimelineControl {
public:
    struct ThumbnailInfo {
        size_t index;
        Gdiplus::Bitmap* thumbnail;
        UINT delay;
        bool selected;
        RECT rect;
    };

    using SelectionCallback = std::function<void(size_t index)>;
    using ContextMenuCallback = std::function<void(size_t index, POINT pt)>;
    using DragDropCallback = std::function<void(size_t from, size_t to)>;

    TimelineControl();
    ~TimelineControl();

    bool Create(HWND parentHwnd, int x, int y, int width, int height, int controlId);
    void Destroy();

    void SetFrames(class GifDecoder* decoder);
    void RefreshThumbnails();
    void ClearThumbnails();

    void SelectFrame(size_t index);
    size_t GetSelectedFrame() const { return selectedIndex_; }

    void SetSelectionCallback(SelectionCallback callback) { selectionCallback_ = callback; }
    void SetContextMenuCallback(ContextMenuCallback callback) { contextMenuCallback_ = callback; }
    void SetDragDropCallback(DragDropCallback callback) { dragDropCallback_ = callback; }

    HWND GetHwnd() const { return hwnd_; }

    static const wchar_t* GetWindowClassName() { return L"GifEditTimelineControl"; }

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    void OnPaint(HWND hwnd);
    void OnMouseMove(WPARAM wParam, int x, int y);
    void OnLButtonDown(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnRButtonUp(int x, int y);
    void OnMouseLeave();
    void OnTimer();

    void RenderThumbnails();
    Gdiplus::Bitmap* CreateThumbnail(Gdiplus::Bitmap* source, int thumbWidth, int thumbHeight);
    int HitTest(int x, int y) const;
    void UpdateScrollInfo();

    HWND hwnd_;
    HWND parentHwnd_;
    int controlId_;
    std::vector<ThumbnailInfo> thumbnails_;
    size_t selectedIndex_;
    int hoverIndex_;
    int dragIndex_;
    POINT dragStartPoint_;
    bool isDragging_;
    int scrollPos_;
    int thumbWidth_;
    int thumbHeight_;
    int thumbSpacing_;
    bool isPlaying_;
    UINT playTimerId_;
    size_t playIndex_;

    class GifDecoder* decoder_;

    SelectionCallback selectionCallback_;
    ContextMenuCallback contextMenuCallback_;
    DragDropCallback dragDropCallback_;

    static const int TIMER_PLAY = 1;
    static const int DEFAULT_THUMB_WIDTH = 100;
    static const int DEFAULT_THUMB_HEIGHT = 75;
    static const int DEFAULT_THUMB_SPACING = 8;
};
