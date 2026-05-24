#pragma once

#include <complex>
#include <vector>
#include <deque>

class PitchShifter {
public:
    PitchShifter(int sampleRate = 44100, int fftSize = 2048, int hopSize = 512);
    ~PitchShifter();

    void setPitchSemi(double semi);
    void process(const float* input, float* output, int frameCount);
    void reset();

    int getLatency() const { return fftSize_ + hopSize_; }

private:
    void analysis(const float* input, int start, int len);
    void synthesis(float* output, int start, int len);
    void processFrame();

    static constexpr double PI = 3.14159265358979323846;

    int sampleRate_;
    int fftSize_;
    int hopSize_;
    int overlap_;

    std::vector<float> analysisBuffer_;
    std::vector<float> synthesisBuffer_;
    std::vector<float> window_;
    std::vector<float> outputWindow_;

    std::vector<std::complex<float>> spectrum_;
    std::vector<float> magnitudes_;
    std::vector<float> phases_;
    std::vector<float> lastPhases_;
    std::vector<float> sumPhases_;

    std::vector<std::complex<float>> twiddleFactors_;
    std::vector<std::complex<float>> ifftBuffer_;

    std::deque<float> inputQueue_;
    std::deque<float> outputQueue_;

    double pitchRatio_;
    int analysisPos_;
    int synthesisPos_;
    int analysisSamples_;
    int synthesisSamples_;

    void fft(std::vector<std::complex<float>>& data, bool inverse);
};
