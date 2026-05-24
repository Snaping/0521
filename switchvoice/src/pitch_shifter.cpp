#include "pitch_shifter.h"
#include <cmath>
#include <algorithm>
#include <cstring>

PitchShifter::PitchShifter(int sampleRate, int fftSize, int hopSize)
    : sampleRate_(sampleRate)
    , fftSize_(fftSize)
    , hopSize_(hopSize)
    , overlap_(fftSize / hopSize)
    , pitchRatio_(1.0)
    , analysisPos_(0)
    , synthesisPos_(0)
    , analysisSamples_(0)
    , synthesisSamples_(0)
{
    analysisBuffer_.resize(fftSize, 0.0f);
    synthesisBuffer_.resize(fftSize, 0.0f);
    window_.resize(fftSize, 0.0f);
    outputWindow_.resize(fftSize, 0.0f);
    spectrum_.resize(fftSize, std::complex<float>(0.0f, 0.0f));
    magnitudes_.resize(fftSize / 2 + 1, 0.0f);
    phases_.resize(fftSize / 2 + 1, 0.0f);
    lastPhases_.resize(fftSize / 2 + 1, 0.0f);
    sumPhases_.resize(fftSize / 2 + 1, 0.0f);
    twiddleFactors_.resize(fftSize, std::complex<float>(0.0f, 0.0f));
    ifftBuffer_.resize(fftSize, std::complex<float>(0.0f, 0.0f));

    for (int i = 0; i < fftSize; ++i) {
        window_[i] = static_cast<float>(0.5 * (1.0 - std::cos(2.0 * PI * i / (fftSize - 1))));
        outputWindow_[i] = static_cast<float>(1.0 / (overlap_ * 0.5));
    }

    for (int i = 0; i < fftSize; ++i) {
        double angle = -2.0 * PI * i / fftSize;
        twiddleFactors_[i] = std::complex<float>(
            static_cast<float>(std::cos(angle)),
            static_cast<float>(std::sin(angle))
        );
    }
}

PitchShifter::~PitchShifter() = default;

void PitchShifter::setPitchSemi(double semi) {
    pitchRatio_ = std::pow(2.0, semi / 12.0);
    reset();
}

void PitchShifter::reset() {
    std::fill(analysisBuffer_.begin(), analysisBuffer_.end(), 0.0f);
    std::fill(synthesisBuffer_.begin(), synthesisBuffer_.end(), 0.0f);
    std::fill(lastPhases_.begin(), lastPhases_.end(), 0.0f);
    std::fill(sumPhases_.begin(), sumPhases_.end(), 0.0f);
    inputQueue_.clear();
    outputQueue_.clear();
    analysisPos_ = 0;
    synthesisPos_ = 0;
    analysisSamples_ = 0;
    synthesisSamples_ = 0;
}

void PitchShifter::fft(std::vector<std::complex<float>>& data, bool inverse) {
    int n = static_cast<int>(data.size());
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(data[i], data[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        double ang = (inverse ? 2.0 : -2.0) * PI / len;
        std::complex<float> wlen(static_cast<float>(std::cos(ang)),
                                  static_cast<float>(std::sin(ang)));
        for (int i = 0; i < n; i += len) {
            std::complex<float> w(1.0f, 0.0f);
            for (int j = 0; j < len / 2; ++j) {
                std::complex<float> u = data[i + j];
                std::complex<float> v = data[i + j + len / 2] * w;
                data[i + j] = u + v;
                data[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }

    if (inverse) {
        for (auto& x : data)
            x /= static_cast<float>(n);
    }
}

void PitchShifter::analysis(const float* input, int start, int len) {
    for (int i = 0; i < len; ++i) {
        float val = (start + i < static_cast<int>(analysisBuffer_.size()))
                    ? analysisBuffer_[start + i] : 0.0f;
        if (i < static_cast<int>(inputQueue_.size())) {
            val = inputQueue_[i];
        }
        spectrum_[i] = std::complex<float>(val * window_[i], 0.0f);
    }
    fft(spectrum_, false);
}

void PitchShifter::processFrame() {
    int half = fftSize_ / 2 + 1;

    for (int i = 0; i < half; ++i) {
        magnitudes_[i] = std::abs(spectrum_[i]);
        phases_[i] = std::arg(spectrum_[i]);
    }

    float omegaA = static_cast<float>(2.0 * PI * hopSize_ / fftSize_);
    float omegaS = static_cast<float>(2.0 * PI * hopSize_ * pitchRatio_ / fftSize_);

    for (int i = 0; i < half; ++i) {
        float phaseDiff = phases_[i] - lastPhases_[i] - i * omegaA;
        phaseDiff = std::fmod(phaseDiff + static_cast<float>(PI), static_cast<float>(2.0 * PI)) - static_cast<float>(PI);
        float trueFreq = i + phaseDiff / omegaA;

        float newPhase = sumPhases_[i] + trueFreq * omegaS;
        sumPhases_[i] = newPhase;
        lastPhases_[i] = phases_[i];

        int newBin = static_cast<int>(i * pitchRatio_ + 0.5f);
        if (newBin >= 0 && newBin < half) {
            spectrum_[newBin] = std::complex<float>(
                magnitudes_[i] * static_cast<float>(std::cos(newPhase)),
                magnitudes_[i] * static_cast<float>(std::sin(newPhase))
            );
        }
    }

    for (int i = half; i < fftSize_; ++i) {
        spectrum_[i] = std::conj(spectrum_[fftSize_ - i]);
    }

    fft(spectrum_, true);

    for (int i = 0; i < fftSize_; ++i) {
        synthesisBuffer_[i] += spectrum_[i].real() * outputWindow_[i];
    }
}

void PitchShifter::synthesis(float* output, int start, int len) {
    int outHop = static_cast<int>(hopSize_ * pitchRatio_);
    for (int i = 0; i < len && i < outHop; ++i) {
        if (i < static_cast<int>(synthesisBuffer_.size())) {
            outputQueue_.push_back(synthesisBuffer_[i]);
        }
    }
    for (int i = 0; i < fftSize_ - hopSize_; ++i) {
        synthesisBuffer_[i] = synthesisBuffer_[i + hopSize_];
    }
    for (int i = fftSize_ - hopSize_; i < fftSize_; ++i) {
        synthesisBuffer_[i] = 0.0f;
    }
}

void PitchShifter::process(const float* input, float* output, int frameCount) {
    for (int i = 0; i < frameCount; ++i) {
        inputQueue_.push_back(input[i]);
    }

    while (static_cast<int>(inputQueue_.size()) >= fftSize_) {
        for (int i = 0; i < fftSize_; ++i) {
            spectrum_[i] = std::complex<float>(inputQueue_[i] * window_[i], 0.0f);
        }
        fft(spectrum_, false);

        int half = fftSize_ / 2 + 1;
        std::vector<float> newMagnitudes(half, 0.0f);
        std::vector<float> newPhases(half, 0.0f);

        float omegaA = static_cast<float>(2.0 * PI * hopSize_ / fftSize_);

        for (int i = 0; i < half; ++i) {
            float mag = std::abs(spectrum_[i]);
            float ph = std::arg(spectrum_[i]);

            float phaseDiff = ph - lastPhases_[i] - i * omegaA;
            phaseDiff = std::fmod(phaseDiff + static_cast<float>(PI), static_cast<float>(2.0 * PI)) - static_cast<float>(PI);
            float trueFreq = i + phaseDiff / omegaA;

            int newBin = static_cast<int>(i * pitchRatio_ + 0.5f);
            if (newBin >= 0 && newBin < half) {
                if (mag > newMagnitudes[newBin]) {
                    newMagnitudes[newBin] = mag;
                    newPhases[newBin] = sumPhases_[i] + trueFreq * omegaA * static_cast<float>(pitchRatio_);
                }
            }

            lastPhases_[i] = ph;
            sumPhases_[i] = newPhases[newBin >= 0 && newBin < half ? newBin : i];
        }

        for (int i = 0; i < half; ++i) {
            spectrum_[i] = std::complex<float>(
                newMagnitudes[i] * static_cast<float>(std::cos(newPhases[i])),
                newMagnitudes[i] * static_cast<float>(std::sin(newPhases[i]))
            );
        }
        for (int i = half; i < fftSize_; ++i) {
            spectrum_[i] = std::conj(spectrum_[fftSize_ - i]);
        }

        fft(spectrum_, true);

        for (int i = 0; i < fftSize_; ++i) {
            synthesisBuffer_[i] += spectrum_[i].real() * outputWindow_[i];
        }

        for (int i = 0; i < hopSize_; ++i) {
            outputQueue_.push_back(synthesisBuffer_[i]);
        }

        for (int i = 0; i < fftSize_ - hopSize_; ++i) {
            synthesisBuffer_[i] = synthesisBuffer_[i + hopSize_];
        }
        for (int i = fftSize_ - hopSize_; i < fftSize_; ++i) {
            synthesisBuffer_[i] = 0.0f;
        }

        inputQueue_.erase(inputQueue_.begin(), inputQueue_.begin() + hopSize_);
    }

    for (int i = 0; i < frameCount; ++i) {
        if (!outputQueue_.empty()) {
            output[i] = outputQueue_.front();
            outputQueue_.pop_front();
        } else {
            output[i] = 0.0f;
        }
    }
}
