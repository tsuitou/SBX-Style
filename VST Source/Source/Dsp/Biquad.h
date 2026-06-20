#pragma once

#include <algorithm>
#include <cmath>

namespace sbx::dsp
{
class Biquad
{
public:
    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    void setIdentity() noexcept
    {
        b0 = 1.0f; b1 = 0.0f; b2 = 0.0f;
        a1 = 0.0f; a2 = 0.0f;
    }

    void setLowpass(double sampleRate, float frequencyHz, float q = 0.70710678f) noexcept
    {
        setFromRBJ(sampleRate, frequencyHz, q, Type::lowpass);
    }

    void setHighpass(double sampleRate, float frequencyHz, float q = 0.70710678f) noexcept
    {
        setFromRBJ(sampleRate, frequencyHz, q, Type::highpass);
    }

    void setAllpass(double sampleRate, float frequencyHz, float q = 0.70710678f) noexcept
    {
        setFromRBJ(sampleRate, frequencyHz, q, Type::allpass);
    }

    float process(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return sanitize(y);
    }

private:
    enum class Type { lowpass, highpass, allpass };

    static float sanitize(float x) noexcept
    {
        return std::abs(x) < 1.0e-20f ? 0.0f : x;
    }

    void setFromRBJ(double sampleRate, float frequencyHz, float q, Type type) noexcept
    {
        if (sampleRate <= 0.0)
        {
            setIdentity();
            return;
        }

        const auto nyquist = static_cast<float>(sampleRate * 0.5);
        const auto f = std::clamp(frequencyHz, 5.0f, nyquist * 0.95f);
        const auto safeQ = std::max(q, 0.05f);
        constexpr auto pi = 3.14159265358979323846f;
        const auto omega = 2.0f * pi * f / static_cast<float>(sampleRate);
        const auto sn = std::sin(omega);
        const auto cs = std::cos(omega);
        const auto alpha = sn / (2.0f * safeQ);

        float rb0 = 1.0f, rb1 = 0.0f, rb2 = 0.0f, ra0 = 1.0f, ra1 = 0.0f, ra2 = 0.0f;

        switch (type)
        {
            case Type::lowpass:
                rb0 = (1.0f - cs) * 0.5f;
                rb1 = 1.0f - cs;
                rb2 = (1.0f - cs) * 0.5f;
                ra0 = 1.0f + alpha;
                ra1 = -2.0f * cs;
                ra2 = 1.0f - alpha;
                break;

            case Type::highpass:
                rb0 = (1.0f + cs) * 0.5f;
                rb1 = -(1.0f + cs);
                rb2 = (1.0f + cs) * 0.5f;
                ra0 = 1.0f + alpha;
                ra1 = -2.0f * cs;
                ra2 = 1.0f - alpha;
                break;

            case Type::allpass:
                rb0 = 1.0f - alpha;
                rb1 = -2.0f * cs;
                rb2 = 1.0f + alpha;
                ra0 = 1.0f + alpha;
                ra1 = -2.0f * cs;
                ra2 = 1.0f - alpha;
                break;
        }

        const auto invA0 = 1.0f / ra0;
        b0 = rb0 * invA0;
        b1 = rb1 * invA0;
        b2 = rb2 * invA0;
        a1 = ra1 * invA0;
        a2 = ra2 * invA0;
    }

    float b0 { 1.0f }, b1 { 0.0f }, b2 { 0.0f }, a1 { 0.0f }, a2 { 0.0f };
    float z1 { 0.0f }, z2 { 0.0f };
};
} // namespace sbx::dsp
