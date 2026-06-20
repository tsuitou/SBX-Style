#include "SbxUpmixEngine.h"

#include <algorithm>
#include <cmath>

namespace sbx::dsp
{
namespace
{
constexpr float invSqrt2 = 0.7071067811865475f;
constexpr float epsilon = 1.0e-7f;

float clamp01(float x) noexcept
{
    return std::clamp(x, 0.0f, 1.0f);
}

float smoothingCoefficient(double sampleRate, float timeMs) noexcept
{
    const auto samples = std::max(1.0, sampleRate * static_cast<double>(timeMs) * 0.001);
    return static_cast<float>(std::exp(-1.0 / samples));
}

float smoothstep(float edge0, float edge1, float x) noexcept
{
    const auto t = clamp01((x - edge0) / std::max(edge1 - edge0, epsilon));
    return t * t * (3.0f - 2.0f * t);
}
} // namespace

void AllpassCascade::prepare(double sampleRate, const std::array<float, 4>& frequenciesHz, float q)
{
    for (std::size_t i = 0; i < filters.size(); ++i)
        filters[i].setAllpass(sampleRate, frequenciesHz[i], q);
}

void AllpassCascade::reset() noexcept
{
    for (auto& f : filters)
        f.reset();
}

float AllpassCascade::process(float x) noexcept
{
    auto y = x;
    for (auto& f : filters)
        y = f.process(y);
    return y;
}

void SpatialBandTracker::prepare(double sampleRate) noexcept
{
    energySmoothing = smoothingCoefficient(sampleRate, 35.0f);
    directAttack = smoothingCoefficient(sampleRate, 18.0f);
    directRelease = smoothingCoefficient(sampleRate, 140.0f);
    reset();
}

void SpatialBandTracker::reset() noexcept
{
    leftEnergy = 0.0f;
    rightEnergy = 0.0f;
    crossEnergy = 0.0f;
    smoothedDirectness = 0.0f;
    smoothedCenterAffinity = 0.0f;
}

void SpatialBandTracker::process(float left, float right, float& directness, float& centerAffinity) noexcept
{
    const auto oneMinusEnergy = 1.0f - energySmoothing;
    leftEnergy = energySmoothing * leftEnergy + oneMinusEnergy * left * left;
    rightEnergy = energySmoothing * rightEnergy + oneMinusEnergy * right * right;
    crossEnergy = energySmoothing * crossEnergy + oneMinusEnergy * left * right;

    const auto denominator = std::sqrt(std::max(leftEnergy * rightEnergy, epsilon));
    const auto signedCoherence = std::clamp(crossEnergy / denominator, -1.0f, 1.0f);
    const auto sumEnergy = leftEnergy + rightEnergy + epsilon;
    const auto sideRatio = clamp01((sumEnergy - 2.0f * crossEnergy) / (2.0f * sumEnergy));
    const auto balance = std::abs(leftEnergy - rightEnergy) / sumEnergy;

    // Positive coherence identifies stable in-phase primary material. Side energy
    // and strong L/R imbalance progressively move the estimate toward ambience.
    const auto coherenceScore = smoothstep(0.18f, 0.86f, signedCoherence);
    const auto sideScore = 1.0f - smoothstep(0.18f, 0.72f, sideRatio);
    const auto targetDirectness = clamp01(coherenceScore * (0.35f + 0.65f * sideScore));
    const auto targetCenter = targetDirectness * (1.0f - smoothstep(0.08f, 0.72f, balance));

    const auto directCoeff = targetDirectness > smoothedDirectness ? directAttack : directRelease;
    smoothedDirectness = directCoeff * smoothedDirectness + (1.0f - directCoeff) * targetDirectness;

    const auto centerCoeff = targetCenter > smoothedCenterAffinity ? directAttack : directRelease;
    smoothedCenterAffinity = centerCoeff * smoothedCenterAffinity + (1.0f - centerCoeff) * targetCenter;

    directness = clamp01(smoothedDirectness);
    centerAffinity = clamp01(smoothedCenterAffinity);
}

void SbxUpmixEngine::prepare(double sampleRate, int /*maximumBlockSize*/)
{
    sr = sampleRate > 0.0 ? sampleRate : 48000.0;

    sideDelayL.prepare(sr);
    sideDelayR.prepare(sr);
    rearDelayL.prepare(sr);
    rearDelayR.prepare(sr);

    sideAllpassL.prepare(sr, { 603.0f, 1297.0f, 2711.0f, 5581.0f });
    sideAllpassR.prepare(sr, { 719.0f, 1433.0f, 3187.0f, 4933.0f });
    rearAllpassL.prepare(sr, { 397.0f, 937.0f, 2351.0f, 6217.0f });
    rearAllpassR.prepare(sr, { 467.0f, 1069.0f, 2801.0f, 5791.0f });

    for (auto& tracker : spatialTrackers)
        tracker.prepare(sr);

    lastLowCrossHz = -1.0f;
    lastHighCrossHz = -1.0f;
    lastLfeLowpassHz = -1.0f;

    reset();
}

void SbxUpmixEngine::reset() noexcept
{
    mLow.reset();
    mHigh.reset();
    sLow.reset();
    sHigh.reset();
    lfeLowpass.reset();

    sideDelayL.reset();
    sideDelayR.reset();
    rearDelayL.reset();
    rearDelayR.reset();

    sideAllpassL.reset();
    sideAllpassR.reset();
    rearAllpassL.reset();
    rearAllpassR.reset();

    for (auto& tracker : spatialTrackers)
        tracker.reset();
}

void SbxUpmixEngine::updateFilters(const SbxUpmixParameters& p) noexcept
{
    const auto lowHz = std::clamp(p.lowCrossHz, 40.0f, 600.0f);
    const auto highHz = std::clamp(p.highCrossHz, 900.0f, static_cast<float>(sr * 0.45));
    const auto lfeHz = std::clamp(p.lfeLowpassHz, 50.0f, 220.0f);

    if (std::abs(lowHz - lastLowCrossHz) > epsilon)
    {
        mLow.setLowpass(sr, lowHz);
        sLow.setLowpass(sr, lowHz);
        lastLowCrossHz = lowHz;
    }

    if (std::abs(highHz - lastHighCrossHz) > epsilon)
    {
        mHigh.setHighpass(sr, highHz);
        sHigh.setHighpass(sr, highHz);
        lastHighCrossHz = highHz;
    }

    if (std::abs(lfeHz - lastLfeLowpassHz) > epsilon)
    {
        lfeLowpass.setLowpass(sr, lfeHz);
        lastLfeLowpassHz = lfeHz;
    }
}

void SbxUpmixEngine::processBlock(const float* inputL,
                                  const float* inputR,
                                  std::array<float*, numChannels> out,
                                  int numSamples,
                                  const SbxUpmixParameters& p) noexcept
{
    if (inputL == nullptr || inputR == nullptr || numSamples <= 0)
        return;

    updateFilters(p);

    const auto amount = p.bypass ? 0.0f : clamp01(p.amount);
    const auto trim = dbToGain(std::clamp(p.outputTrimDb, -36.0f, 12.0f));
    const auto centerProtect = clamp01(p.centerProtect);
    const auto sideLowSafety = 1.0f - 0.92f * clamp01(p.bassProtect);
    const auto adaptivePad = clamp01(p.adaptivePad);
    const auto centerWidth = std::clamp(p.centerWidth, 0.05f, 1.0f);
    const auto centerCompensation = clamp01(p.centerCompensation);
    const auto primaryLeak = clamp01(p.primaryLeak);
    const auto decor = clamp01(p.decorrelation);
    const auto allpassDepth = clamp01(p.allpassDepth);

    sideDelayL.setDelayMs(std::max(0.0f, p.sideDelayMs));
    sideDelayR.setDelayMs(std::max(0.0f, p.sideDelayMs * 1.17f + 0.11f));
    rearDelayL.setDelayMs(std::max(0.0f, p.rearDelayMs));
    rearDelayR.setDelayMs(std::max(0.0f, p.rearDelayMs * 1.23f + 0.23f));

    const auto gMF = std::clamp(p.gMF, 0.0f, 1.5f);
    const auto gSF = std::clamp(p.gSF, 0.0f, 1.5f);
    const auto gMS = std::clamp(p.gMS, 0.0f, 1.5f);
    const auto gSS = std::clamp(p.gSS, 0.0f, 1.5f);
    const auto gMR = std::clamp(p.gMR, 0.0f, 1.5f);
    const auto gSR = std::clamp(p.gSR, 0.0f, 1.5f);
    const auto gC = std::clamp(p.centerGain, 0.0f, 1.5f) * (0.42f + 0.78f * centerProtect);
    const auto gLFE = std::clamp(p.lfeGain, 0.0f, 1.5f);

    auto shapedS = [](float low, float mid, float high, float lowMul, float midMul, float highMul) noexcept
    {
        return low * lowMul + mid * midMul + high * highMul;
    };

    for (int n = 0; n < numSamples; ++n)
    {
        const auto l = inputL[n];
        const auto r = inputR[n];
        const auto m = (l + r) * invSqrt2;
        const auto s = (l - r) * invSqrt2;

        const auto mL = mLow.process(m);
        const auto mH = mHigh.process(m);
        const auto mM = m - mL - mH;

        const auto sLRaw = sLow.process(s);
        const auto sH = sHigh.process(s);
        const auto sM = s - sLRaw - sH;
        const auto sL = sLRaw * sideLowSafety;

        const std::array<float, 3> mBands { mL, mM, mH };
        const std::array<float, 3> sBands { sL, sM, sH };
        std::array<float, 3> directness {};
        std::array<float, 3> centerAffinity {};
        std::array<float, 3> ambientM {};
        std::array<float, 3> ambientS {};

        for (std::size_t band = 0; band < mBands.size(); ++band)
        {
            const auto bandL = (mBands[band] + sBands[band]) * invSqrt2;
            const auto bandR = (mBands[band] - sBands[band]) * invSqrt2;
            spatialTrackers[band].process(bandL, bandR, directness[band], centerAffinity[band]);

            const auto effectiveDirectness = adaptivePad * directness[band];
            const auto ambientGain = 1.0f - effectiveDirectness * (1.0f - primaryLeak);
            ambientM[band] = mBands[band] * ambientGain;
            ambientS[band] = sBands[band] * ambientGain;
        }

        const auto sFront = shapedS(sL, sM, sH, p.sFrontLow, p.sFrontMid, p.sFrontHigh);
        const auto sSide = shapedS(ambientS[0], ambientS[1], ambientS[2],
                                  p.sSideLow, p.sSideMid, p.sSideHigh);
        const auto sRear = shapedS(ambientS[0], ambientS[1], ambientS[2],
                                  p.sRearLow, p.sRearMid, p.sRearHigh);

        const auto mSide = 0.15f * ambientM[0] + 0.95f * ambientM[1] + 0.55f * ambientM[2];
        const auto mRear = 0.05f * ambientM[0] + 0.78f * ambientM[1] + 0.48f * ambientM[2];

        const auto widthExponent = 0.35f + 3.65f * (1.0f - centerWidth);
        const auto centerLow = mL * std::pow(centerAffinity[0], widthExponent);
        const auto centerMid = mM * std::pow(centerAffinity[1], widthExponent);
        const auto centerHigh = mH * std::pow(centerAffinity[2], widthExponent);
        const auto centerPrimary = centerLow + centerMid + centerHigh;
        const auto centerComponent = gC * centerPrimary;
        const auto frontCenterReduction = centerCompensation * centerComponent * invSqrt2;

        float upFL = (gMF * m + gSF * sFront) * invSqrt2 - frontCenterReduction;
        float upFR = (gMF * m - gSF * sFront) * invSqrt2 - frontCenterReduction;
        float upSL = (gMS * mSide + gSS * sSide) * invSqrt2;
        float upSR = (gMS * mSide - gSS * sSide) * invSqrt2;
        float upRL = (gMR * mRear + gSR * sRear) * invSqrt2;
        float upRR = (gMR * mRear - gSR * sRear) * invSqrt2;

        const auto slDelayed = sideDelayL.process(upSL);
        const auto srDelayed = sideDelayR.process(upSR);
        const auto rlDelayed = rearDelayL.process(upRL);
        const auto rrDelayed = rearDelayR.process(upRR);

        const auto slAllpass = sideAllpassL.process(slDelayed);
        const auto srAllpass = sideAllpassR.process(srDelayed);
        const auto rlAllpass = rearAllpassL.process(rlDelayed);
        const auto rrAllpass = rearAllpassR.process(rrDelayed);

        upSL = lerp(upSL, lerp(slDelayed, slAllpass, allpassDepth), decor);
        upSR = lerp(upSR, lerp(srDelayed, srAllpass, allpassDepth), decor);
        upRL = lerp(upRL, lerp(rlDelayed, rlAllpass, allpassDepth), decor);
        upRR = lerp(upRR, lerp(rrDelayed, rrAllpass, allpassDepth), decor);

        const auto upC = centerComponent;
        const auto upLFE = gLFE * lfeLowpass.process(m);

        std::array<float, numChannels> dry { l, r, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        std::array<float, numChannels> wet { upFL, upFR, upC, upLFE, upRL, upRR, upSL, upSR };

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto y = lerp(dry[static_cast<std::size_t>(ch)], wet[static_cast<std::size_t>(ch)], amount);
            y *= trim;
            y = softLimit(y, p.limiterDrive, p.limiterCeilingDb);
            if (out[static_cast<std::size_t>(ch)] != nullptr)
                out[static_cast<std::size_t>(ch)][n] = y;
        }
    }
}

float SbxUpmixEngine::dbToGain(float db) noexcept
{
    return std::pow(10.0f, db / 20.0f);
}

float SbxUpmixEngine::lerp(float a, float b, float t) noexcept
{
    return a + (b - a) * clamp01(t);
}

float SbxUpmixEngine::softLimit(float x, float drive, float ceilingDb) noexcept
{
    const auto d = clamp01(drive);
    if (d <= 0.0001f)
        return x;

    const auto ceiling = dbToGain(std::clamp(ceilingDb, -24.0f, 0.0f));
    const auto driveGain = 1.0f + 7.0f * d;
    const auto norm = std::tanh(driveGain);
    if (norm <= 0.0f)
        return x;

    return ceiling * (std::tanh(x * driveGain) / norm);
}
} // namespace sbx::dsp
