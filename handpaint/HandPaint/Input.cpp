#include "Input.h"
#include "Smoothing.h"
#include <windowsx.h>

namespace hp {

bool InputHandler::supportsPointerMessages() {
    return true; // Windows 8+ 均支持
}

static Vec2f getPointPos(LPARAM lParam) {
    return Vec2f((float)(short)GET_X_LPARAM(lParam), (float)(short)GET_Y_LPARAM(lParam));
}

bool InputHandler::handlePointerMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                        InputState& state,
                                        std::function<void(const InputPoint&)> onDown,
                                        std::function<void(const InputPoint&)> onMove,
                                        std::function<void(const InputPoint&)> onUp) {
    POINTER_INFO pi = {};
    if (!GetPointerInfo(GET_POINTERID_WPARAM(wParam), &pi)) return false;

    POINTER_INPUT_TYPE pt = pi.pointerType;
    state.pointerType = pt;
    state.pointerId = GET_POINTERID_WPARAM(wParam);

    switch (pt) {
        case PT_TOUCH:  state.device = InputDevice::Touch;  break;
        case PT_PEN:    state.device = InputDevice::Stylus; break;
        default:        state.device = InputDevice::Mouse;  break;
    }

    Vec2f pos = getPointPos(lParam);
    uint32_t ts = GetMessageTime();

    float pressure = 0.5f;
    if (pt == PT_PEN) {
        POINTER_PEN_INFO penInfo = {};
        if (GetPointerPenInfo(GET_POINTERID_WPARAM(wParam), &penInfo)) {
            pressure = penInfo.pressure / 32767.0f;
            if (pressure < 0.001f) pressure = 0.5f;
        }
    } else if (pt == PT_TOUCH) {
        // 触摸没有压力, 模拟
        pressure = 0.6f;
    }

    // 速度感压模拟
    if (state.isDown) {
        float dist = (pos - state.lastPos).length();
        uint32_t dt = ts - state.lastTimestamp;
        pressure = computeSpeedPressure(dist, dt, pressure);
    }

    InputPoint ip(pos, pressure, ts);

    switch (msg) {
        case WM_POINTERDOWN:
            state.isDown = true;
            state.lastPos = pos;
            state.lastTimestamp = ts;
            state.lastPressure = pressure;
            if (onDown) onDown(ip);
            return true;

        case WM_POINTERUPDATE:
            if (state.isDown) {
                state.lastPos = pos;
                state.lastTimestamp = ts;
                state.lastPressure = pressure;
                if (onMove) onMove(ip);
            }
            return true;

        case WM_POINTERUP:
            if (state.isDown) {
                state.isDown = false;
                if (onUp) onUp(ip);
            }
            return true;
    }
    return false;
}

bool InputHandler::handleMouseMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                       InputState& state,
                                       std::function<void(const InputPoint&)> onDown,
                                       std::function<void(const InputPoint&)> onMove,
                                       std::function<void(const InputPoint&)> onUp) {
    state.device = InputDevice::Mouse;
    state.pointerType = PT_MOUSE;
    Vec2f pos = getPointPos(lParam);
    uint32_t ts = GetMessageTime();
    float pressure = 0.5f;

    if (state.isDown) {
        float dist = (pos - state.lastPos).length();
        uint32_t dt = ts - state.lastTimestamp;
        pressure = computeSpeedPressure(dist, dt, pressure);
    }

    InputPoint ip(pos, pressure, ts);

    switch (msg) {
        case WM_LBUTTONDOWN:
            SetCapture(hWnd);
            state.isDown = true;
            state.lastPos = pos;
            state.lastTimestamp = ts;
            state.lastPressure = pressure;
            if (onDown) onDown(ip);
            return true;

        case WM_MOUSEMOVE:
            if (state.isDown) {
                state.lastPos = pos;
                state.lastTimestamp = ts;
                state.lastPressure = pressure;
                if (onMove) onMove(ip);
            }
            return true;

        case WM_LBUTTONUP:
            if (state.isDown) {
                state.isDown = false;
                ReleaseCapture();
                if (onUp) onUp(ip);
            }
            return true;
    }
    return false;
}

} // namespace hp
