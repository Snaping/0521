#pragma once

#include "Frame.h"
#include <string>

class FrameEditor {
public:
    FrameEditor();
    ~FrameEditor();

    void SetFrames(FrameList* frames, GifMetadata* metadata);

    bool AddFrame(size_t index, Frame&& frame);
    bool AddFrameFromFile(size_t index, const std::wstring& filePath);
    bool RemoveFrame(size_t index);
    bool ReplaceFrame(size_t index, Frame&& frame);
    bool ReplaceFrameFromFile(size_t index, const std::wstring& filePath);
    bool MoveFrame(size_t fromIndex, size_t toIndex);
    bool SwapFrames(size_t index1, size_t index2);

    bool SetFrameDelay(size_t index, UINT delayMs);
    bool SetFrameOffset(size_t index, UINT offsetX, UINT offsetY);
    bool SetFrameDisposeMethod(size_t index, BYTE method);

    Frame* GetFrame(size_t index);
    size_t GetFrameCount() const;

    FrameList* GetFrames() { return frames_; }
    GifMetadata* GetMetadata() { return metadata_; }

private:
    FrameList* frames_;
    GifMetadata* metadata_;
};
