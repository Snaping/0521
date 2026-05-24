#include "GifDecoder.h"
#include <wincodec.h>
#include <wincodecsdk.h>
#include <iostream>

#pragma comment(lib, "windowscodecs.lib")

GifDecoder::GifDecoder()
    : loaded_(false)
{
}

GifDecoder::~GifDecoder() {
    Clear();
}

void GifDecoder::Clear() {
    frames_.clear();
    canvas_.reset();
    loaded_ = false;
    metadata_ = GifMetadata();
}

bool GifDecoder::Load(const std::wstring& filePath) {
    Clear();

    IWICImagingFactory* factory = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        return false;
    }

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

    if (!ExtractMetadata(factory, decoder)) {
        decoder->Release();
        factory->Release();
        return false;
    }

    if (!ExtractFrames(factory, decoder)) {
        decoder->Release();
        factory->Release();
        return false;
    }

    if (frames_.size() > 0) {
        canvas_ = std::make_unique<Gdiplus::Bitmap>(
            metadata_.width, metadata_.height, PixelFormat32bppARGB);
    }

    loaded_ = true;

    decoder->Release();
    factory->Release();
    return true;
}

bool GifDecoder::ExtractMetadata(IWICImagingFactory* factory, IWICBitmapDecoder* decoder) {
    UINT frameCount = 0;
    HRESULT hr = decoder->GetFrameCount(&frameCount);
    if (FAILED(hr)) return false;
    metadata_.frameCount = frameCount;

    if (frameCount > 0) {
        IWICBitmapFrameDecode* firstFrame = nullptr;
        hr = decoder->GetFrame(0, &firstFrame);
        if (SUCCEEDED(hr)) {
            UINT width = 0, height = 0;
            firstFrame->GetSize(&width, &height);
            metadata_.width = width;
            metadata_.height = height;

            IWICMetadataQueryReader* metadataReader = nullptr;
            hr = firstFrame->GetMetadataQueryReader(&metadataReader);
            if (SUCCEEDED(hr)) {
                PROPVARIANT value;
                PropVariantInit(&value);

                hr = metadataReader->GetMetadataByName(
                    L"/logscrdesc/Width", &value);
                if (SUCCEEDED(hr) && value.vt == VT_UI2) {
                    metadata_.width = value.uiVal;
                }
                PropVariantClear(&value);

                PropVariantInit(&value);
                hr = metadataReader->GetMetadataByName(
                    L"/logscrdesc/Height", &value);
                if (SUCCEEDED(hr) && value.vt == VT_UI2) {
                    metadata_.height = value.uiVal;
                }
                PropVariantClear(&value);

                PropVariantInit(&value);
                hr = metadataReader->GetMetadataByName(
                    L"/logscrdesc/PixelAspectRatio", &value);
                if (SUCCEEDED(hr) && value.vt == VT_UI1) {
                    metadata_.pixelAspectRatio = value.bVal;
                }
                PropVariantClear(&value);

                PropVariantInit(&value);
                hr = metadataReader->GetMetadataByName(
                    L"/logscrdesc/BackgroundColorIndex", &value);
                if (SUCCEEDED(hr) && value.vt == VT_UI1) {
                    metadata_.backgroundColorIndex = value.bVal;
                }
                PropVariantClear(&value);

                PropVariantInit(&value);
                hr = metadataReader->GetMetadataByName(
                    L"/logscrdesc/GlobalColorTableFlag", &value);
                if (SUCCEEDED(hr) && value.vt == VT_BOOL) {
                    metadata_.hasGlobalColorTable = (value.boolVal != VARIANT_FALSE);
                }
                PropVariantClear(&value);

                PropVariantInit(&value);
                hr = metadataReader->GetMetadataByName(
                    L"/logscrdesc/GlobalColorTableSize", &value);
                if (SUCCEEDED(hr) && value.vt == VT_UI1) {
                    metadata_.globalColorTableSize = value.bVal;
                }
                PropVariantClear(&value);

                metadataReader->Release();
            }

            IWICMetadataQueryReader* appMetadataReader = nullptr;
            hr = firstFrame->GetMetadataQueryReader(&appMetadataReader);
            if (SUCCEEDED(hr)) {
                PROPVARIANT appExt;
                PropVariantInit(&appExt);
                hr = appMetadataReader->GetMetadataByName(
                    L"/appext/Application", &appExt);
                if (SUCCEEDED(hr) && appExt.vt == VT_BSTR) {
                    if (wcscmp(appExt.bstrVal, L"NETSCAPE2.0") == 0 ||
                        wcscmp(appExt.bstrVal, L"ANIMEXTS1.0") == 0) {
                        PROPVARIANT dataVal;
                        PropVariantInit(&dataVal);
                        hr = appMetadataReader->GetMetadataByName(
                            L"/appext/Data", &dataVal);
                        if (SUCCEEDED(hr) && dataVal.vt == (VT_UI1 | VT_VECTOR)) {
                            if (dataVal.caub.cElems >= 3) {
                                metadata_.loopCount = dataVal.caub.pElems[1] |
                                    (dataVal.caub.pElems[2] << 8);
                            }
                            CoTaskMemFree(dataVal.caub.pElems);
                        }
                        PropVariantClear(&dataVal);
                    }
                    SysFreeString(appExt.bstrVal);
                }
                PropVariantClear(&appExt);
                appMetadataReader->Release();
            }

            firstFrame->Release();
        }
    }

    return true;
}

bool GifDecoder::ExtractFrames(IWICImagingFactory* factory, IWICBitmapDecoder* decoder) {
    UINT frameCount = 0;
    decoder->GetFrameCount(&frameCount);

    frames_.reserve(frameCount);

    for (UINT i = 0; i < frameCount; i++) {
        IWICBitmapFrameDecode* frameDecode = nullptr;
        HRESULT hr = decoder->GetFrame(i, &frameDecode);
        if (FAILED(hr)) continue;

        Frame frame;

        UINT width = 0, height = 0;
        frameDecode->GetSize(&width, &height);
        frame.width = width;
        frame.height = height;

        IWICMetadataQueryReader* metadataReader = nullptr;
        hr = frameDecode->GetMetadataQueryReader(&metadataReader);
        if (SUCCEEDED(hr)) {
            PROPVARIANT value;
            PropVariantInit(&value);

            hr = metadataReader->GetMetadataByName(L"/grctlext/Delay", &value);
            if (SUCCEEDED(hr) && value.vt == VT_UI2) {
                frame.delay = value.uiVal * 10;
            }
            PropVariantClear(&value);

            PropVariantInit(&value);
            hr = metadataReader->GetMetadataByName(L"/grctlext/TransparencyFlag", &value);
            if (SUCCEEDED(hr) && value.vt == VT_BOOL) {
                frame.hasTransparency = (value.boolVal != VARIANT_FALSE);
            }
            PropVariantClear(&value);

            PropVariantInit(&value);
            hr = metadataReader->GetMetadataByName(L"/grctlext/TransparentColorIndex", &value);
            if (SUCCEEDED(hr) && value.vt == VT_UI1) {
                frame.transparentIndex = value.bVal;
            }
            PropVariantClear(&value);

            PropVariantInit(&value);
            hr = metadataReader->GetMetadataByName(L"/grctlext/Dispose", &value);
            if (SUCCEEDED(hr) && value.vt == VT_UI1) {
                frame.disposeMethod = value.bVal;
            }
            PropVariantClear(&value);

            PropVariantInit(&value);
            hr = metadataReader->GetMetadataByName(L"/imgdesc/Left", &value);
            if (SUCCEEDED(hr) && value.vt == VT_UI2) {
                frame.offsetX = value.uiVal;
            }
            PropVariantClear(&value);

            PropVariantInit(&value);
            hr = metadataReader->GetMetadataByName(L"/imgdesc/Top", &value);
            if (SUCCEEDED(hr) && value.vt == VT_UI2) {
                frame.offsetY = value.uiVal;
            }
            PropVariantClear(&value);

            metadataReader->Release();
        }

        if (frame.delay == 0) {
            frame.delay = 100;
        }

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

                frame.bitmap = std::make_unique<Gdiplus::Bitmap>(
                    convertedWidth, convertedHeight, PixelFormat32bppARGB);

                Gdiplus::BitmapData bitmapData;
                Gdiplus::Rect rect(0, 0, convertedWidth, convertedHeight);

                if (frame.bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite,
                    PixelFormat32bppARGB, &bitmapData) == Gdiplus::Ok) {
                    hr = converter->CopyPixels(
                        nullptr,
                        convertedWidth * 4,
                        convertedWidth * convertedHeight * 4,
                        (BYTE*)bitmapData.Scan0);

                    frame.bitmap->UnlockBits(&bitmapData);
                }
            }
            converter->Release();
        }

        frames_.push_back(std::move(frame));
        frameDecode->Release();
    }

    return !frames_.empty();
}

Gdiplus::Bitmap* GifDecoder::GetFullFrame(size_t index) {
    if (index >= frames_.size() || !canvas_) {
        return nullptr;
    }

    Gdiplus::Graphics graphics(canvas_.get());
    graphics.Clear(Gdiplus::Color(0, 0, 0, 0));

    for (size_t i = 0; i <= index && i < frames_.size(); i++) {
        const Frame& frame = frames_[i];
        if (frame.bitmap) {
            graphics.DrawImage(
                frame.bitmap.get(),
                (Gdiplus::REAL)frame.offsetX,
                (Gdiplus::REAL)frame.offsetY,
                (Gdiplus::REAL)frame.width,
                (Gdiplus::REAL)frame.height);
        }
    }

    return canvas_.get();
}

void GifDecoder::RenderFrameToCanvas(size_t index) {
    GetFullFrame(index);
}
