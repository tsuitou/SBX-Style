#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace sbx::dsp
{
class DelayLine
{
public:
    void prepare(double sampleRateToUse, float maxDelayMs = 100.0f)
    {
        sampleRate = sampleRateToUse;
        const auto maxSamples = static_cast<int>(std::ceil(sampleRate * maxDelayMs / 1000.0)) + 8;
        buffer.assign(std::max(16, maxSamples), 0.0f);
        writeIndex = 0;
        delaySamples = 0;
    }

    void reset() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIndex = 0;
    }

    void setDelayMs(float delayMs) noexcept
    {
        if (buffer.empty() || sampleRate <= 0.0)
        {
            delaySamples = 0;
            return;
        }

        const auto requested = static_cast<int>(std::round(delayMs * static_cast<float>(sampleRate) / 1000.0f));
        delaySamples = std::clamp(requested, 0, static_cast<int>(buffer.size()) - 1);
    }

    float process(float x) noexcept
    {
        if (buffer.empty())
            return x;

        const auto size = static_cast<int>(buffer.size());
        buffer[static_cast<size_t>(writeIndex)] = x;

        auto readIndex = writeIndex - delaySamples;
        while (readIndex < 0)
            readIndex += size;

        const auto y = buffer[static_cast<size_t>(readIndex)];
        writeIndex = (writeIndex + 1) % size;
        return y;
    }

private:
    double sampleRate { 48000.0 };
    std::vector<float> buffer;
    int writeIndex { 0 };
    int delaySamples { 0 };
};
} // namespace sbx::dsp
