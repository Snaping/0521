#include "effects.h"
#include <algorithm>
#include <cstring>

EffectsProcessor::EffectsProcessor(int sampleRate)
    : sampleRate_(sampleRate)
    , currentPreset_(EffectPreset::Bypass)
    , pitchSemi_(0.0)
    , bypass_(true)
    , robotPhase_(0.0f)
    , robotFreq_(40.0f)
    , echoDelaySamples_(static_cast<int>(200.0f * sampleRate / 1000.0f))
    , echoFeedback_(0.4f)
    , echoMix_(0.5f)
    , reverbMix_(0.5f)
{
    echoBuffer_.resize(echoDelaySamples_, 0.0f);

    int combDelays[COMB_COUNT] = {
        1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116
    };
    int allpassDelays[ALLPASS_COUNT] = {
        556, 441, 341, 225
    };

    for (int i = 0; i < COMB_COUNT; ++i) {
        CombFilter cf;
        cf.delay = combDelays[i];
        cf.feedback = 0.84f;
        cf.filterStore = 0.0f;
        cf.damping = 0.2f;
        cf.buffer.resize(cf.delay + 1, 0.0f);
        combs_.push_back(cf);
    }

    for (int i = 0; i < ALLPASS_COUNT; ++i) {
        CombFilter ap;
        ap.delay = allpassDelays[i];
        ap.feedback = 0.5f;
        ap.filterStore = 0.0f;
        ap.damping = 0.0f;
        ap.buffer.resize(ap.delay + 1, 0.0f);
        allpasses_.push_back(ap);
    }
}

EffectsProcessor::~EffectsProcessor() = default;

void EffectsProcessor::setPreset(EffectPreset preset) {
    currentPreset_ = preset;
    bypass_ = (preset == EffectPreset::Bypass);

    switch (preset) {
        case EffectPreset::Robot:
            pitchSemi_ = 0.0;
            robotFreq_ = 40.0f;
            break;
        case EffectPreset::Chipmunk:
            pitchSemi_ = 7.0;
            break;
        case EffectPreset::Monster:
            pitchSemi_ = -12.0;
            break;
        case EffectPreset::Echo:
            pitchSemi_ = 0.0;
            echoDelaySamples_ = static_cast<int>(300.0f * sampleRate_ / 1000.0f);
            echoBuffer_.clear();
            echoBuffer_.resize(echoDelaySamples_, 0.0f);
            echoFeedback_ = 0.5f;
            echoMix_ = 0.5f;
            break;
        case EffectPreset::Reverb:
            pitchSemi_ = 0.0;
            reverbMix_ = 0.5f;
            break;
        default:
            pitchSemi_ = 0.0;
            break;
    }
}

void EffectsProcessor::setPitchSemi(double semi) {
    pitchSemi_ = std::clamp(semi, -12.0, 12.0);
}

void EffectsProcessor::setBypass(bool bypass) {
    bypass_ = bypass;
    if (bypass) {
        currentPreset_ = EffectPreset::Bypass;
    }
}

void EffectsProcessor::setEchoDelay(float ms) {
    echoDelaySamples_ = static_cast<int>(std::clamp(ms, 10.0f, 1000.0f) * sampleRate_ / 1000.0f);
    echoBuffer_.clear();
    echoBuffer_.resize(echoDelaySamples_, 0.0f);
}

void EffectsProcessor::setEchoFeedback(float fb) {
    echoFeedback_ = std::clamp(fb, 0.0f, 0.9f);
}

void EffectsProcessor::setEchoMix(float mix) {
    echoMix_ = std::clamp(mix, 0.0f, 1.0f);
}

void EffectsProcessor::setReverbRoomSize(float size) {
    float fb = std::clamp(size, 0.0f, 1.0f) * 0.28f + 0.7f;
    for (auto& c : combs_) {
        c.feedback = fb;
    }
}

void EffectsProcessor::setReverbMix(float mix) {
    reverbMix_ = std::clamp(mix, 0.0f, 1.0f);
}

void EffectsProcessor::processRobot(float* data, int frameCount) {
    float phaseInc = robotFreq_ * 2.0f * static_cast<float>(PI) / sampleRate_;
    for (int i = 0; i < frameCount; ++i) {
        float carrier = std::sin(robotPhase_);
        data[i] *= carrier;
        data[i] += data[i] * 0.5f;
        robotPhase_ += phaseInc;
        if (robotPhase_ > 2.0f * static_cast<float>(PI)) {
            robotPhase_ -= 2.0f * static_cast<float>(PI);
        }
    }
}

void EffectsProcessor::processEcho(float* data, int frameCount) {
    for (int i = 0; i < frameCount; ++i) {
        float delayed = echoBuffer_.empty() ? 0.0f : echoBuffer_.front();
        float output = data[i] + delayed * echoMix_;
        echoBuffer_.push_back(data[i] + delayed * echoFeedback_);
        if (static_cast<int>(echoBuffer_.size()) > echoDelaySamples_) {
            echoBuffer_.pop_front();
        }
        data[i] = output;
    }
}

void EffectsProcessor::processReverb(float* data, int frameCount) {
    std::vector<float> reverbOut(frameCount, 0.0f);

    for (int c = 0; c < COMB_COUNT; ++c) {
        auto& comb = combs_[c];
        for (int i = 0; i < frameCount; ++i) {
            float bufOut = comb.buffer.empty() ? 0.0f : comb.buffer.front();
            comb.filterStore = bufOut * (1.0f - comb.damping) + comb.filterStore * comb.damping;
            float input = data[i] + comb.filterStore * comb.feedback;
            comb.buffer.push_back(input);
            if (static_cast<int>(comb.buffer.size()) > comb.delay) {
                comb.buffer.pop_front();
            }
            reverbOut[i] += bufOut;
        }
    }

    for (int a = 0; a < ALLPASS_COUNT; ++a) {
        auto& ap = allpasses_[a];
        for (int i = 0; i < frameCount; ++i) {
            float bufOut = ap.buffer.empty() ? 0.0f : ap.buffer.front();
            float input = reverbOut[i] + bufOut * ap.feedback;
            ap.buffer.push_back(input);
            if (static_cast<int>(ap.buffer.size()) > ap.delay) {
                ap.buffer.pop_front();
            }
            reverbOut[i] = bufOut - input * ap.feedback;
        }
    }

    float scale = 1.0f / COMB_COUNT;
    for (int i = 0; i < frameCount; ++i) {
        data[i] = data[i] * (1.0f - reverbMix_) + reverbOut[i] * scale * reverbMix_;
    }
}

void EffectsProcessor::processPitchShift(float* data, int frameCount) {
    if (std::abs(pitchSemi_) < 0.01) return;

    double ratio = std::pow(2.0, pitchSemi_ / 12.0);
    std::vector<float> temp(frameCount);

    for (int i = 0; i < frameCount; ++i) {
        double srcPos = i / ratio;
        int idx = static_cast<int>(srcPos);
        float frac = static_cast<float>(srcPos - idx);

        if (idx < 0 || idx >= frameCount - 1) {
            temp[i] = 0.0f;
        } else {
            temp[i] = data[idx] * (1.0f - frac) + data[idx + 1] * frac;
        }
    }

    std::copy(temp.begin(), temp.end(), data);
}

void EffectsProcessor::process(const float* input, float* output, int frameCount) {
    std::memcpy(output, input, frameCount * sizeof(float));

    if (bypass_) return;

    switch (currentPreset_) {
        case EffectPreset::Robot:
            processRobot(output, frameCount);
            break;
        case EffectPreset::Chipmunk:
        case EffectPreset::Monster:
            processPitchShift(output, frameCount);
            break;
        case EffectPreset::Echo:
            processEcho(output, frameCount);
            break;
        case EffectPreset::Reverb:
            processReverb(output, frameCount);
            break;
        default:
            break;
    }

    for (int i = 0; i < frameCount; ++i) {
        output[i] = std::clamp(output[i], -1.0f, 1.0f);
    }
}

void EffectsProcessor::reset() {
    robotPhase_ = 0.0f;
    echoBuffer_.clear();
    echoBuffer_.resize(echoDelaySamples_, 0.0f);
    for (auto& c : combs_) {
        c.buffer.clear();
        c.buffer.resize(c.delay + 1, 0.0f);
        c.filterStore = 0.0f;
    }
    for (auto& a : allpasses_) {
        a.buffer.clear();
        a.buffer.resize(a.delay + 1, 0.0f);
        a.filterStore = 0.0f;
    }
}
