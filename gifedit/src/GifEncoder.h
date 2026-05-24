#pragma once

#include "Frame.h"
#include <string>
#include <functional>

class GifEncoder {
public:
    GifEncoder();
    ~GifEncoder();

    bool Save(const std::wstring& filePath,
              const FrameList& frames,
              const GifMetadata& metadata);

    bool SaveOptimized(const std::wstring& filePath,
                       const FrameList& frames,
                       const GifMetadata& metadata,
                       const std::vector<bool>& optimizedMask);

    void SetProgressCallback(std::function<void(int, int)> callback) {
        progressCallback_ = callback;
    }

private:
    bool WriteUsingGdiPlus(const std::wstring& filePath,
                           const FrameList& frames,
                           const GifMetadata& metadata);

    CLSID GetEncoderClsid(const WCHAR* mimeType);

    std::function<void(int, int)> progressCallback_;
};
