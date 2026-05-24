#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <memory>
#include <vector>
#include <cstdint>

#pragma comment(lib, "gdiplus.lib")

struct Frame {
    std::unique_ptr<Gdiplus::Bitmap> bitmap;
    UINT delay;
    BYTE transparentIndex;
    bool hasTransparency;
    UINT offsetX;
    UINT offsetY;
    BYTE disposeMethod;
    UINT width;
    UINT height;

    Frame()
        : delay(100)
        , transparentIndex(0)
        , hasTransparency(false)
        , offsetX(0)
        , offsetY(0)
        , disposeMethod(2)
        , width(0)
        , height(0)
    {
    }

    Frame(const Frame&) = delete;
    Frame& operator=(const Frame&) = delete;

    Frame(Frame&& other) noexcept
        : bitmap(std::move(other.bitmap))
        , delay(other.delay)
        , transparentIndex(other.transparentIndex)
        , hasTransparency(other.hasTransparency)
        , offsetX(other.offsetX)
        , offsetY(other.offsetY)
        , disposeMethod(other.disposeMethod)
        , width(other.width)
        , height(other.height)
    {
    }

    Frame& operator=(Frame&& other) noexcept {
        if (this != &other) {
            bitmap = std::move(other.bitmap);
            delay = other.delay;
            transparentIndex = other.transparentIndex;
            hasTransparency = other.hasTransparency;
            offsetX = other.offsetX;
            offsetY = other.offsetY;
            disposeMethod = other.disposeMethod;
            width = other.width;
            height = other.height;
        }
        return *this;
    }
};

struct GifMetadata {
    UINT width;
    UINT height;
    UINT loopCount;
    UINT frameCount;
    UINT globalColorTableSize;
    bool hasGlobalColorTable;
    BYTE backgroundColorIndex;
    UINT pixelAspectRatio;

    GifMetadata()
        : width(0)
        , height(0)
        , loopCount(0)
        , frameCount(0)
        , globalColorTableSize(0)
        , hasGlobalColorTable(false)
        , backgroundColorIndex(0)
        , pixelAspectRatio(0)
    {
    }
};

using FrameList = std::vector<Frame>;
