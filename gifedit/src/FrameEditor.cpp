#include "FrameEditor.h"
#include <wincodec.h>
#include <algorithm>

#pragma comment(lib, "windowscodecs.lib")

FrameEditor::FrameEditor()
    : frames_(nullptr)
    , metadata_(nullptr)
{
}

FrameEditor::~FrameEditor() {
}

void FrameEditor::SetFrames(FrameList* frames, GifMetadata* metadata) {
    frames_ = frames;
    metadata_ = metadata;
}

bool FrameEditor::AddFrame(size_t index, Frame&& frame) {
    if (!frames_) return false;
    if (index > frames_->size()) return false;

    auto it = frames_->begin() + index;
    frames_->insert(it, std::move(frame));

    if (metadata_) {
        metadata_->frameCount = frames_->size();
    }
    return true;
}

bool FrameEditor::AddFrameFromFile(size_t index, const std::wstring& filePath) {
    if (!frames_) return false;
    if (index > frames_->size()) return false;

    IWICImagingFactory* factory = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) return false;

    IWICBitmapDecoder* decoder = nullptr;
    hr = factory->CreateDecoderFromFilename(
        filePath.c_str(),
        nullptr,
        GENERIC_READ,
        WICDecodeMetadataCacheOnDemand,
        &decoder);

    if (FAILED(hr)) {
        factory->Release();
        return false;
    }

    UINT frameCount = 0;
    decoder->GetFrameCount(&frameCount);
    if (frameCount == 0) {
        decoder->Release();
        factory->Release();
        return false;
    }

    IWICBitmapFrameDecode* frameDecode = nullptr;
    hr = decoder->GetFrame(0, &frameDecode);
    if (FAILED(hr)) {
        decoder->Release();
        factory->Release();
        return false;
    }

    Frame newFrame;
    UINT width = 0, height = 0;
    frameDecode->GetSize(&width, &height);
    newFrame.width = width;
    newFrame.height = height;
    newFrame.delay = 100;

    IWICFormatConverter* converter = nullptr;
    hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) {
        hr = converter->Initialize(
            frameDecode,
            GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0,
            WICBitmapPaletteTypeCustom);

        if (SUCCEEDED(hr)) {
            UINT convertedWidth = 0, convertedHeight = 0;
            converter->GetSize(&convertedWidth, &convertedHeight);

            newFrame.bitmap = std::make_unique<Gdiplus::Bitmap>(
                convertedWidth, convertedHeight, PixelFormat32bppARGB);

            Gdiplus::BitmapData bitmapData;
            Gdiplus::Rect rect(0, 0, convertedWidth, convertedHeight);

            if (newFrame.bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite,
                PixelFormat32bppARGB, &bitmapData) == Gdiplus::Ok) {
                converter->CopyPixels(
                    nullptr,
                    convertedWidth * 4,
                    convertedWidth * convertedHeight * 4,
                    (BYTE*)bitmapData.Scan0);

                newFrame.bitmap->UnlockBits(&bitmapData);
            }
        }
        converter->Release();
    }

    frameDecode->Release();
    decoder->Release();
    factory->Release();

    if (!newFrame.bitmap) return false;

    AddFrame(index, std::move(newFrame));
    return true;
}

bool FrameEditor::RemoveFrame(size_t index) {
    if (!frames_) return false;
    if (index >= frames_->size()) return false;

    frames_->erase(frames_->begin() + index);

    if (metadata_) {
        metadata_->frameCount = frames_->size();
    }
    return true;
}

bool FrameEditor::ReplaceFrame(size_t index, Frame&& frame) {
    if (!frames_) return false;
    if (index >= frames_->size()) return false;

    (*frames_)[index] = std::move(frame);
    return true;
}

bool FrameEditor::ReplaceFrameFromFile(size_t index, const std::wstring& filePath) {
    if (!frames_) return false;
    if (index >= frames_->size()) return false;

    IWICImagingFactory* factory = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) return false;

    IWICBitmapDecoder* decoder = nullptr;
    hr = factory->CreateDecoderFromFilename(
        filePath.c_str(),
        nullptr,
        GENERIC_READ,
        WICDecodeMetadataCacheOnDemand,
        &decoder);

    if (FAILED(hr)) {
        factory->Release();
        return false;
    }

    UINT frameCount = 0;
    decoder->GetFrameCount(&frameCount);
    if (frameCount == 0) {
        decoder->Release();
        factory->Release();
        return false;
    }

    IWICBitmapFrameDecode* frameDecode = nullptr;
    hr = decoder->GetFrame(0, &frameDecode);
    if (FAILED(hr)) {
        decoder->Release();
        factory->Release();
        return false;
    }

    Frame newFrame;
    UINT width = 0, height = 0;
    frameDecode->GetSize(&width, &height);
    newFrame.width = width;
    newFrame.height = height;

    Frame& oldFrame = (*frames_)[index];
    newFrame.delay = oldFrame.delay;
    newFrame.offsetX = oldFrame.offsetX;
    newFrame.offsetY = oldFrame.offsetY;
    newFrame.disposeMethod = oldFrame.disposeMethod;

    IWICFormatConverter* converter = nullptr;
    hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) {
        hr = converter->Initialize(
            frameDecode,
            GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0,
            WICBitmapPaletteTypeCustom);

        if (SUCCEEDED(hr)) {
            UINT convertedWidth = 0, convertedHeight = 0;
            converter->GetSize(&convertedWidth, &convertedHeight);

            newFrame.bitmap = std::make_unique<Gdiplus::Bitmap>(
                convertedWidth, convertedHeight, PixelFormat32bppARGB);

            Gdiplus::BitmapData bitmapData;
            Gdiplus::Rect rect(0, 0, convertedWidth, convertedHeight);

            if (newFrame.bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite,
                PixelFormat32bppARGB, &bitmapData) == Gdiplus::Ok) {
                converter->CopyPixels(
                    nullptr,
                    convertedWidth * 4,
                    convertedWidth * convertedHeight * 4,
                    (BYTE*)bitmapData.Scan0);

                newFrame.bitmap->UnlockBits(&bitmapData);
            }
        }
        converter->Release();
    }

    frameDecode->Release();
    decoder->Release();
    factory->Release();

    if (!newFrame.bitmap) return false;

    ReplaceFrame(index, std::move(newFrame));
    return true;
}

bool FrameEditor::MoveFrame(size_t fromIndex, size_t toIndex) {
    if (!frames_) return false;
    if (fromIndex >= frames_->size() || toIndex >= frames_->size()) return false;
    if (fromIndex == toIndex) return true;

    Frame frame = std::move((*frames_)[fromIndex]);
    frames_->erase(frames_->begin() + fromIndex);

    if (fromIndex < toIndex) {
        toIndex--;
    }

    frames_->insert(frames_->begin() + toIndex, std::move(frame));
    return true;
}

bool FrameEditor::SwapFrames(size_t index1, size_t index2) {
    if (!frames_) return false;
    if (index1 >= frames_->size() || index2 >= frames_->size()) return false;

    std::swap((*frames_)[index1], (*frames_)[index2]);
    return true;
}

bool FrameEditor::SetFrameDelay(size_t index, UINT delayMs) {
    if (!frames_) return false;
    if (index >= frames_->size()) return false;

    (*frames_)[index].delay = delayMs;
    return true;
}

bool FrameEditor::SetFrameOffset(size_t index, UINT offsetX, UINT offsetY) {
    if (!frames_) return false;
    if (index >= frames_->size()) return false;

    (*frames_)[index].offsetX = offsetX;
    (*frames_)[index].offsetY = offsetY;
    return true;
}

bool FrameEditor::SetFrameDisposeMethod(size_t index, BYTE method) {
    if (!frames_) return false;
    if (index >= frames_->size()) return false;

    (*frames_)[index].disposeMethod = method;
    return true;
}

Frame* FrameEditor::GetFrame(size_t index) {
    if (!frames_) return nullptr;
    if (index >= frames_->size()) return nullptr;

    return &(*frames_)[index];
}

size_t FrameEditor::GetFrameCount() const {
    return frames_ ? frames_->size() : 0;
}
