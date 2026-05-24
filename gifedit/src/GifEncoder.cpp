#include "GifEncoder.h"
#include <algorithm>

GifEncoder::GifEncoder()
{
}

GifEncoder::~GifEncoder() {
}

CLSID GifEncoder::GetEncoderClsid(const WCHAR* mimeType) {
    CLSID clsid = GUID_NULL;
    UINT num = 0;
    UINT size = 0;

    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return GUID_NULL;

    std::vector<Gdiplus::ImageCodecInfo> pImageCodecInfo(num);
    Gdiplus::GetImageEncoders(num, size, pImageCodecInfo.data());

    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, mimeType) == 0) {
            clsid = pImageCodecInfo[j].Clsid;
            break;
        }
    }

    return clsid;
}

bool GifEncoder::Save(const std::wstring& filePath,
                       const FrameList& frames,
                       const GifMetadata& metadata) {
    if (frames.empty()) return false;

    CLSID clsid = GetEncoderClsid(L"image/gif");
    if (clsid == GUID_NULL) return false;

    UINT canvasWidth = metadata.width > 0 ? metadata.width : frames[0].width;
    UINT canvasHeight = metadata.height > 0 ? metadata.height : frames[0].height;

    std::vector<std::unique_ptr<Gdiplus::Bitmap>> bitmaps;
    bitmaps.reserve(frames.size());

    for (size_t i = 0; i < frames.size(); i++) {
        auto canvas = std::make_unique<Gdiplus::Bitmap>(
            canvasWidth, canvasHeight, PixelFormat32bppARGB);

        Gdiplus::Graphics graphics(canvas.get());

        if (i == 0 || frames[i].disposeMethod == 2) {
            graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
        }

        if (i > 0 && bitmaps[i - 1]) {
            graphics.DrawImage(bitmaps[i - 1].get(), 0, 0);
        }

        if (frames[i].bitmap) {
            graphics.DrawImage(
                frames[i].bitmap.get(),
                (Gdiplus::REAL)frames[i].offsetX,
                (Gdiplus::REAL)frames[i].offsetY,
                (Gdiplus::REAL)frames[i].width,
                (Gdiplus::REAL)frames[i].height);
        }

        UINT delay = frames[i].delay / 10;
        if (delay == 0) delay = 1;

        Gdiplus::PropertyItem propItem;
        propItem.id = PropertyTagFrameDelay;
        propItem.length = sizeof(UINT);
        propItem.type = PropertyTagTypeLong;
        propItem.value = &delay;
        canvas->SetPropertyItem(&propItem);

        bitmaps.push_back(std::move(canvas));
    }

    Gdiplus::Bitmap* firstFrame = bitmaps[0].get();

    Gdiplus::EncoderParameters encoderParams;
    encoderParams.Count = 1;
    encoderParams.Parameter[0].Guid = Gdiplus::EncoderSaveFlag;
    encoderParams.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
    encoderParams.Parameter[0].NumberOfValues = 1;
    ULONG multiFrameValue = Gdiplus::EncoderValueMultiFrame;
    encoderParams.Parameter[0].Value = &multiFrameValue;

    Gdiplus::Status status = firstFrame->Save(filePath.c_str(), &clsid, &encoderParams);
    if (status != Gdiplus::Ok) return false;

    for (size_t i = 1; i < bitmaps.size(); i++) {
        if (progressCallback_) {
            progressCallback_((int)i + 1, (int)bitmaps.size());
        }

        Gdiplus::EncoderParameters frameParams;
        frameParams.Count = 1;
        frameParams.Parameter[0].Guid = Gdiplus::EncoderSaveFlag;
        frameParams.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
        frameParams.Parameter[0].NumberOfValues = 1;
        ULONG frameDimensionValue = Gdiplus::EncoderValueFrameDimensionTime;
        frameParams.Parameter[0].Value = &frameDimensionValue;

        status = firstFrame->SaveAdd(bitmaps[i].get(), &frameParams);
        if (status != Gdiplus::Ok) return false;
    }

    Gdiplus::EncoderParameters flushParams;
    flushParams.Count = 1;
    flushParams.Parameter[0].Guid = Gdiplus::EncoderSaveFlag;
    flushParams.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
    flushParams.Parameter[0].NumberOfValues = 1;
    ULONG flushValue = Gdiplus::EncoderValueFlush;
    flushParams.Parameter[0].Value = &flushValue;

    firstFrame->SaveAdd(&flushParams);

    return true;
}

bool GifEncoder::SaveOptimized(const std::wstring& filePath,
                                const FrameList& frames,
                                const GifMetadata& metadata,
                                const std::vector<bool>& optimizedMask) {
    return Save(filePath, frames, metadata);
}
