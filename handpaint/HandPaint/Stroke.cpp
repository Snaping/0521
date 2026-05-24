#include "Stroke.h"
#include "Smoothing.h"

namespace hp {

void Stroke::addPoint(const InputPoint& p) {
    rawPoints.push_back(p);
    rebuildSamples(SmoothingMethod::CatmullRom); // default method is placeholder; Canvas will override
}

void Stroke::finalize() {
    finalized = true;
    computeSamplesFromRaw();
}

void Stroke::rebuildSamples(SmoothingMethod method) {
    samples.clear();
    if (rawPoints.size() < 2) {
        for (auto& p : rawPoints) {
            RenderedSample s;
            s.pos = p.pos;
            s.pressure = p.pressure;
            s.size = style.baseSize;
            samples.push_back(s);
        }
        return;
    }

    switch (method) {
        case SmoothingMethod::CatmullRom:
            Smoothing::catmullRom(rawPoints, samples, style);
            break;
        case SmoothingMethod::Chaikin:
            Smoothing::chaikin(rawPoints, samples, style);
            break;
        case SmoothingMethod::SchmidtLowPass:
            Smoothing::schmidtLowPass(rawPoints, samples, style);
            break;
        case SmoothingMethod::None:
        default:
            Smoothing::linear(rawPoints, samples, style);
            break;
    }
}

void Stroke::computeSamplesFromRaw() {
    // Already handled by rebuildSamples; this is a placeholder for future optimizations
}

RectF Stroke::bounds() const {
    RectF r;
    for (auto& s : samples) {
        r.expandToInclude(s.pos.x - s.size / 2, s.pos.y - s.size / 2);
        r.expandToInclude(s.pos.x + s.size / 2, s.pos.y + s.size / 2);
    }
    return r;
}

} // namespace hp
