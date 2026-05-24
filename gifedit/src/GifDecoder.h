#pragma once

#include "Frame.h"
#include <string>
#include <functional>
#include <wincodec.h>

#pragma comment(lib, "windowscodecs.lib")

class GifDecoder {
public:
    GifDecoder();
    ~GifDecoder();

    bool Load(const std::wstring& filePath);
    void Clear();

    const FrameList& GetFrames() const { return frames_; }
    FrameList& GetFrames() { return frames_; }
    const GifMetadata& GetMetadata() const { return metadata_; }
    size_t GetFrameCount() const { return frames_.size(); }

    Gdiplus::Bitmap* GetFullFrame(size_t index);
    Gdiplus::Bitmap* GetCanvas() const { return canvas_.get(); }

    bool IsLoaded() const { return loaded_; }

private:
    bool ExtractMetadata(IWICImagingFactory* factory, IWICBitmapDecoder* decoder);
    bool ExtractFrames(IWICImagingFactory* factory, IWICBitmapDecoder* decoder);
    void RenderFrameToCanvas(size_t index);

    FrameList frames_;
    GifMetadata metadata_;
    std::unique_ptr<Gdiplus::Bitmap> canvas_;
    bool loaded_;
};
