#pragma once

#include "Frame.h"
#include <vector>

class FrameOptimizer {
public:
    FrameOptimizer();
    ~FrameOptimizer();

    struct OptimizationResult {
        std::vector<bool> changedMask;
        std::vector<UINT> optimizedSizes;
        size_t totalOriginalPixels;
        size_t totalReducedPixels;
        double reductionRatio;
    };

    OptimizationResult AnalyzeRedundancy(const FrameList& frames);

    struct Region {
        UINT x, y, width, height;
    };

    std::vector<Region> FindChangedRegions(
        Gdiplus::Bitmap* prevFrame,
        Gdiplus::Bitmap* currFrame,
        UINT threshold = 0);

    std::unique_ptr<Gdiplus::Bitmap> CreateOptimizedFrame(
        Gdiplus::Bitmap* prevFrame,
        Gdiplus::Bitmap* currFrame,
        const Region& region);

    bool OptimizeFrameList(FrameList& frames, OptimizationResult* result);

    void SetTolerance(BYTE tolerance) { tolerance_ = tolerance; }

private:
    bool PixelsEqual(const Gdiplus::Color& c1, const Gdiplus::Color& c2);
    BYTE tolerance_;
};
