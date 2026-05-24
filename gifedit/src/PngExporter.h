#pragma once

#include "Frame.h"
#include <string>
#include <functional>

class PngExporter {
public:
    PngExporter();
    ~PngExporter();

    bool ExportFrame(const std::wstring& filePath, const Frame& frame);
    bool ExportFrame(const std::wstring& filePath, Gdiplus::Bitmap* bitmap);

    bool ExportAllFrames(const std::wstring& directory,
                         const FrameList& frames,
                         const std::wstring& prefix = L"frame");

    void SetProgressCallback(std::function<void(int, int)> callback) {
        progressCallback_ = callback;
    }

private:
    CLSID GetEncoderClsid(const WCHAR* mimeType);
    std::function<void(int, int)> progressCallback_;
};
