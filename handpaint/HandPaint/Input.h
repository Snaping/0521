#pragma once
#ifndef HANDPAINT_INPUT_H
#define HANDPAINT_INPUT_H

#include "Common.h"
#include "Stroke.h"

namespace hp {

enum class InputDevice {
    Mouse = 0,
    Touch,
    Stylus,
};

struct InputState {
    InputDevice device = InputDevice::Mouse;
    bool isDown = false;
    uint32_t lastTimestamp = 0;
    Vec2f lastPos = { 0, 0 };
    float lastPressure = 0.5f;
    POINTER_INPUT_TYPE pointerType = PT_MOUSE;
    UINT32 pointerId = 0;
};

class InputHandler {
public:
    // 处理 WM_POINTERDOWN / WM_POINTERUPDATE / WM_POINTERUP
    static bool handlePointerMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                     InputState& state,
                                     std::function<void(const InputPoint&)> onDown,
                                     std::function<void(const InputPoint&)> onMove,
                                     std::function<void(const InputPoint&)> onUp);

    // 处理旧鼠标消息 (当指针消息不可用时
    static bool handleMouseMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                   InputState& state,
                                   std::function<void(const InputPoint&)> onDown,
                                   std::function<void(const InputPoint&)> onMove,
                                   std::function<void(const InputPoint&)> onUp);

    // 判断是否支持 WM_POINTER 消息
    static bool supportsPointerMessages();
};

} // namespace hp

#endif
