#include "FrameOptimizer.h"
#include <algorithm>

FrameOptimizer::FrameOptimizer()
    : tolerance_(10)
{
}

FrameOptimizer::~FrameOptimizer() {
}

bool FrameOptimizer::PixelsEqual(const Gdiplus::Color& c1, const Gdiplus::Color& c2) {
    int rDiff = abs((int)c1.GetR() - (int)c2.GetR());
    int gDiff = abs((int)c1.GetG() - (int)c2.GetG());
    int bDiff = abs((int)c1.GetB() - (int)c2.GetB());
    int aDiff = abs((int)c1.GetA() - (int)c2.GetA());

    return (rDiff <= tolerance_ && gDiff <= tolerance_ &&
            bDiff <= tolerance_ && aDiff <= tolerance_);
}

std::vector<FrameOptimizer::Region> FrameOptimizer::FindChangedRegions(
    Gdiplus::Bitmap* prevFrame,
    Gdiplus::Bitmap* currFrame,
    UINT threshold)
{
    std::vector<Region> regions;
    if (!prevFrame || !currFrame) return regions;

    UINT width = currFrame->GetWidth();
    UINT height = currFrame->GetHeight();

    if (prevFrame->GetWidth() != width || prevFrame->GetHeight() != height) {
        Region fullRegion = {0, 0, width, height};
        regions.push_back(fullRegion);
        return regions;
    }

    Gdiplus::BitmapData prevData, currData;
    Gdiplus::Rect rect(0, 0, width, height);

    if (prevFrame->LockBits(&rect, Gdiplus::ImageLockModeRead,
        PixelFormat32bppARGB, &prevData) != Gdiplus::Ok) {
        return regions;
    }

    if (currFrame->LockBits(&rect, Gdiplus::ImageLockModeRead,
        PixelFormat32bppARGB, &currData) != Gdiplus::Ok) {
        prevFrame->UnlockBits(&prevData);
        return regions;
    }

    DWORD* prevPixels = (DWORD*)prevData.Scan0;
    DWORD* currPixels = (DWORD*)currData.Scan0;

    std::vector<std::vector<bool>> changedRows(height, std::vector<bool>(width, false));

    for (UINT y = 0; y < height; y++) {
        for (UINT x = 0; x < width; x++) {
            DWORD prevColor = prevPixels[y * width + x];
            DWORD currColor = currPixels[y * width + x];

            BYTE prevA = (BYTE)((prevColor >> 24) & 0xFF);
            BYTE prevR = (BYTE)((prevColor >> 16) & 0xFF);
            BYTE prevG = (BYTE)((prevColor >> 8) & 0xFF);
            BYTE prevB = (BYTE)(prevColor & 0xFF);

            BYTE currA = (BYTE)((currColor >> 24) & 0xFF);
            BYTE currR = (BYTE)((currColor >> 16) & 0xFF);
            BYTE currG = (BYTE)((currColor >> 8) & 0xFF);
            BYTE currB = (BYTE)(currColor & 0xFF);

            Gdiplus::Color c1(prevA, prevR, prevG, prevB);
            Gdiplus::Color c2(currA, currR, currG, currB);

            if (!PixelsEqual(c1, c2)) {
                changedRows[y][x] = true;
            }
        }
    }

    int minX = (int)width, minY = (int)height, maxX = -1, maxY = -1;
    bool anyChanged = false;

    for (UINT y = 0; y < height; y++) {
        for (UINT x = 0; x < width; x++) {
            if (changedRows[y][x]) {
                anyChanged = true;
                minX = min(minX, (int)x);
                minY = min(minY, (int)y);
                maxX = max(maxX, (int)x);
                maxY = max(maxY, (int)y);
            }
        }
    }

    if (anyChanged) {
        Region region;
        region.x = (UINT)minX;
        region.y = (UINT)minY;
        region.width = (UINT)(maxX - minX + 1);
        region.height = (UINT)(maxY - minY + 1);
        regions.push_back(region);
    }

    currFrame->UnlockBits(&currData);
    prevFrame->UnlockBits(&prevData);

    return regions;
}

std::unique_ptr<Gdiplus::Bitmap> FrameOptimizer::CreateOptimizedFrame(
    Gdiplus::Bitmap* prevFrame,
    Gdiplus::Bitmap* currFrame,
    const Region& region)
{
    if (!currFrame) return nullptr;

    auto result = std::make_unique<Gdiplus::Bitmap>(
        region.width, region.height, PixelFormat32bppARGB);

    Gdiplus::Graphics graphics(result.get());
    graphics.Clear(Gdiplus::Color(0, 0, 0, 0));

    Gdiplus::RectF destRect(0, 0, (Gdiplus::REAL)region.width, (Gdiplus::REAL)region.height);

    graphics.DrawImage(currFrame,
        Gdiplus::Rect(0, 0, (INT)region.width, (INT)region.height),
        (INT)region.x, (INT)region.y,
        (INT)region.width, (INT)region.height,
        Gdiplus::UnitPixel);

    return result;
}

FrameOptimizer::OptimizationResult FrameOptimizer::AnalyzeRedundancy(const FrameList& frames) {
    OptimizationResult result;
    result.totalOriginalPixels = 0;
    result.totalReducedPixels = 0;
    result.reductionRatio = 0.0;

    if (frames.empty()) return result;

    size_t count = frames.size();
    result.changedMask.resize(count, false);
    result.optimizedSizes.resize(count, 0);

    UINT totalWidth = frames[0].width;
    UINT totalHeight = frames[0].height;
    size_t fullFramePixels = totalWidth * totalHeight;

    result.changedMask[0] = true;
    result.optimizedSizes[0] = fullFramePixels;
    result.totalOriginalPixels += fullFramePixels;
    result.totalReducedPixels += fullFramePixels;

    for (size_t i = 1; i < count; i++) {
        if (frames[i].bitmap && frames[i - 1].bitmap) {
            auto regions = FindChangedRegions(
                frames[i - 1].bitmap.get(),
                frames[i].bitmap.get());

            if (!regions.empty()) {
                Region& r = regions[0];
                size_t regionPixels = r.width * r.height;
                double ratio = (double)regionPixels / (double)fullFramePixels;

                if (ratio < 0.9) {
                    result.changedMask[i] = true;
                }

                result.optimizedSizes[i] = (UINT)regionPixels;
                result.totalOriginalPixels += fullFramePixels;
                result.totalReducedPixels += regionPixels;
            } else {
                result.changedMask[i] = true;
                result.optimizedSizes[i] = (UINT)fullFramePixels;
                result.totalOriginalPixels += fullFramePixels;
                result.totalReducedPixels += fullFramePixels;
            }
        } else {
            result.changedMask[i] = true;
            result.optimizedSizes[i] = (UINT)fullFramePixels;
            result.totalOriginalPixels += fullFramePixels;
            result.totalReducedPixels += fullFramePixels;
        }
    }

    if (result.totalOriginalPixels > 0) {
        result.reductionRatio =
            1.0 - (double)result.totalReducedPixels / (double)result.totalOriginalPixels;
    }

    return result;
}

bool FrameOptimizer::OptimizeFrameList(FrameList& frames, OptimizationResult* result) {
    if (frames.empty()) return false;

    OptimizationResult analysis = AnalyzeRedundancy(frames);

    if (result) {
        *result = analysis;
    }

    for (size_t i = 1; i < frames.size(); i++) {
        if (!analysis.changedMask[i]) continue;
        if (!frames[i].bitmap || !frames[i - 1].bitmap) continue;

        auto regions = FindChangedRegions(
            frames[i - 1].bitmap.get(),
            frames[i].bitmap.get());

        if (!regions.empty()) {
            Region& r = regions[0];
            auto optimizedBitmap = CreateOptimizedFrame(
                frames[i - 1].bitmap.get(),
                frames[i].bitmap.get(),
                r);

            if (optimizedBitmap) {
                frames[i].bitmap = std::move(optimizedBitmap);
                frames[i].offsetX = r.x;
                frames[i].offsetY = r.y;
                frames[i].width = r.width;
                frames[i].height = r.height;
            }
        }
    }

    return true;
}
