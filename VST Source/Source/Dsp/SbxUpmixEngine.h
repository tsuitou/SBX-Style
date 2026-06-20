#pragma once

#include "Biquad.h"
#include "DelayLine.h"

#include <array>
#include <cstddef>

namespace sbx::dsp
{
struct SbxUpmixParameters
{
    bool bypass { false };

    float amount { 0.55f };
    float outputTrimDb { -6.0f };

    float gMF { 0.82f };
    float gSF { 0.52f };
    float gMS { 0.18f };
    float gSS { 0.62f };
    float gMR { 0.06f };
    float gSR { 0.34f };
    float centerGain { 0.32f };
    float lfeGain { 0.18f };

    float centerProtect { 0.65f };
    float bassProtect { 0.70f };
    float adaptivePad { 0.80f };
    float centerWidth { 0.42f };
    float centerCompensation { 0.50f };
    float primaryLeak { 0.04f };
    float lfeLowpassHz { 120.0f };
    float lowCrossHz { 180.0f };
    float highCrossHz { 4200.0f };

    float sFrontLow { 0.70f };
    float sFrontMid { 0.92f };
    float sFrontHigh { 1.00f };
    float sSideLow { 0.18f };
    float sSideMid { 1.00f };
    float sSideHigh { 1.15f };
    float sRearLow { 0.05f };
    float sRearMid { 0.82f };
    float sRearHigh { 0.92f };

    float sideDelayMs { 3.5f };
    float rearDelayMs { 9.0f };
    float decorrelation { 0.35f };
    float allpassDepth { 0.40f };

    float limiterDrive { 0.0f };
    float limiterCeilingDb { -1.0f };
};

class AllpassCascade
{
public:
    void prepare(double sampleRate, const std::array<float, 4>& frequenciesHz, float q = 0.62f);
    void reset() noexcept;
    float process(float x) noexcept;

private:
    std::array<Biquad, 4> filters;
};

class SpatialBandTracker
{
public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void process(float left, float right, float& directness, float& centerAffinity) noexcept;

private:
    float energySmoothing { 0.0f };
    float directAttack { 0.0f };
    float directRelease { 0.0f };
    float leftEnergy { 0.0f };
    float rightEnergy { 0.0f };
    float crossEnergy { 0.0f };
    float smoothedDirectness { 0.0f };
    float smoothedCenterAffinity { 0.0f };
};

class SbxUpmixEngine
{
public:
    enum Channel
    {
        fl = 0,
        fr = 1,
        c = 2,
        lfe = 3,
        rl = 4,
        rr = 5,
        sl = 6,
        sideRight = 7,
        numChannels = 8
    };

    void prepare(double sampleRate, int maximumBlockSize);
    void reset() noexcept;

    void processBlock(const float* inputL,
                      const float* inputR,
                      std::array<float*, numChannels> outputs,
                      int numSamples,
                      const SbxUpmixParameters& parameters) noexcept;

private:
    void updateFilters(const SbxUpmixParameters& parameters) noexcept;

    static float dbToGain(float db) noexcept;
    static float lerp(float a, float b, float t) noexcept;
    static float softLimit(float x, float drive, float ceilingDb) noexcept;

    double sr { 48000.0 };
    float lastLowCrossHz { -1.0f };
    float lastHighCrossHz { -1.0f };
    float lastLfeLowpassHz { -1.0f };

    Biquad mLow;
    Biquad mHigh;
    Biquad sLow;
    Biquad sHigh;
    Biquad lfeLowpass;

    DelayLine sideDelayL;
    DelayLine sideDelayR;
    DelayLine rearDelayL;
    DelayLine rearDelayR;

    AllpassCascade sideAllpassL;
    AllpassCascade sideAllpassR;
    AllpassCascade rearAllpassL;
    AllpassCascade rearAllpassR;

    std::array<SpatialBandTracker, 3> spatialTrackers;
};
} // namespace sbx::dsp
