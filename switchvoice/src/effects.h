#pragma once

#include <vector>
#include <deque>
#include <cmath>

enum class EffectPreset {
    Bypass = 0,
    Robot,
    Chipmunk,
    Monster,
    Echo,
    Reverb
};

class EffectsProcessor {
public:
    EffectsProcessor(int sampleRate = 44100);
    ~EffectsProcessor();

    void setPreset(EffectPreset preset);
    EffectPreset getPreset() const { return currentPreset_; }

    void setPitchSemi(double semi);
    double getPitchSemi() const { return pitchSemi_; }

    void setBypass(bool bypass);
    bool isBypass() const { return bypass_; }

    void process(const float* input, float* output, int frameCount);
    void reset();

    void setEchoDelay(float ms);
    void setEchoFeedback(float fb);
    void setEchoMix(float mix);

    void setReverbRoomSize(float size);
    void setReverbMix(float mix);

private:
    void processRobot(float* data, int frameCount);
    void processEcho(float* data, int frameCount);
    void processReverb(float* data, int frameCount);
    void processPitchShift(float* data, int frameCount);

    static constexpr double PI = 3.14159265358979323846;

    int sampleRate_;
    EffectPreset currentPreset_;
    double pitchSemi_;
    bool bypass_;

    float robotPhase_;
    float robotFreq_;

    std::deque<float> echoBuffer_;
    int echoDelaySamples_;
    float echoFeedback_;
    float echoMix_;

    struct CombFilter {
        std::deque<float> buffer;
        int delay;
        float feedback;
        float filterStore;
        float damping;
    };
    std::vector<CombFilter> combs_;
    std::vector<CombFilter> allpasses_;
    float reverbMix_;

    static const int COMB_COUNT = 8;
    static const int ALLPASS_COUNT = 4;
};
