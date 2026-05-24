#include "PngExporter.h"
#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

PngExporter::PngExporter()
{
}

PngExporter::~PngExporter() {
}

CLSID PngExporter::GetEncoderClsid(const WCHAR* mimeType) {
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

bool PngExporter::ExportFrame(const std::wstring& filePath, const Frame& frame) {
    if (!frame.bitmap) return false;
    return ExportFrame(filePath, frame.bitmap.get());
}

bool PngExporter::ExportFrame(const std::wstring& filePath, Gdiplus::Bitmap* bitmap) {
    if (!bitmap) return false;

    CLSID clsid = GetEncoderClsid(L"image/png");
    if (clsid == GUID_NULL) return false;

    Gdiplus::Status status = bitmap->Save(filePath.c_str(), &clsid, nullptr);
    return status == Gdiplus::Ok;
}

bool PngExporter::ExportAllFrames(const std::wstring& directory,
                                   const FrameList& frames,
                                   const std::wstring& prefix) {
    if (frames.empty()) return false;

    if (!PathFileExistsW(directory.c_str())) {
        CreateDirectoryW(directory.c_str(), nullptr);
    }

    int total = (int)frames.size();
    int digits = (total > 0) ? (int)std::to_wstring(total).size() : 4;
    digits = max(digits, 4);

    for (size_t i = 0; i < frames.size(); i++) {
        if (progressCallback_) {
            progressCallback_((int)i + 1, total);
        }

        if (!frames[i].bitmap) continue;

        wchar_t indexStr[16];
        swprintf_s(indexStr, L"%0*zu", digits, i);

        std::wstring filePath = directory + L"\\" + prefix + L"_" + indexStr + L".png";

        ExportFrame(filePath, frames[i]);
    }

    return true;
}
