#include "Dsp/SbxUpmixEngine.h"

#include <array>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
constexpr int numSamples = 8192;
constexpr double sampleRate = 48000.0;

using Output = std::array<std::vector<float>, sbx::dsp::SbxUpmixEngine::numChannels>;

Output render(const std::vector<float>& left,
              const std::vector<float>& right,
              const sbx::dsp::SbxUpmixParameters& parameters)
{
    Output output;
    std::array<float*, sbx::dsp::SbxUpmixEngine::numChannels> outputPtrs {};
    for (auto& ch : output)
        ch.assign(left.size(), 0.0f);
    for (std::size_t i = 0; i < output.size(); ++i)
        outputPtrs[i] = output[i].data();

    sbx::dsp::SbxUpmixEngine engine;
    engine.prepare(sampleRate, static_cast<int>(left.size()));
    engine.processBlock(left.data(), right.data(), outputPtrs, static_cast<int>(left.size()), parameters);
    return output;
}

float channelEnergy(const std::vector<float>& channel, std::size_t start = 0)
{
    float energy = 0.0f;
    for (std::size_t i = start; i < channel.size(); ++i)
        energy += channel[i] * channel[i];
    return energy;
}
} // namespace

int main()
{
    constexpr double sampleRate = 48000.0;

    std::vector<float> left(numSamples, 0.0f), right(numSamples, 0.0f);
    for (int n = 0; n < numSamples; ++n)
    {
        const auto phase = 2.0 * 3.14159265358979323846 * 440.0 * n / sampleRate;
        left[static_cast<std::size_t>(n)] = 0.4f * static_cast<float>(std::sin(phase));
        right[static_cast<std::size_t>(n)] = left[static_cast<std::size_t>(n)];
    }

    sbx::dsp::SbxUpmixParameters p;
    p.amount = 1.0f;
    p.outputTrimDb = -6.0f;
    p.decorrelation = 0.5f;
    p.adaptivePad = 1.0f;
    p.primaryLeak = 0.0f;

    const auto monoOutput = render(left, right, p);

    float energy = 0.0f;
    for (const auto& ch : monoOutput)
        energy += channelEnergy(ch);

    if (!std::isfinite(energy) || energy <= 0.0f)
    {
        std::cerr << "DSP smoke test failed: invalid energy " << energy << "\n";
        return 1;
    }

    const auto warmup = static_cast<std::size_t>(sampleRate * 0.08);
    const auto centerEnergy = channelEnergy(monoOutput[sbx::dsp::SbxUpmixEngine::c], warmup);
    const auto surroundEnergy = channelEnergy(monoOutput[sbx::dsp::SbxUpmixEngine::sl], warmup)
                              + channelEnergy(monoOutput[sbx::dsp::SbxUpmixEngine::sideRight], warmup)
                              + channelEnergy(monoOutput[sbx::dsp::SbxUpmixEngine::rl], warmup)
                              + channelEnergy(monoOutput[sbx::dsp::SbxUpmixEngine::rr], warmup);

    if (centerEnergy <= surroundEnergy * 4.0f)
    {
        std::cerr << "Adaptive PAD test failed: mono primary leaked to surround. C="
                  << centerEnergy << " surround=" << surroundEnergy << "\n";
        return 2;
    }

    for (int n = 0; n < numSamples; ++n)
    {
        const auto phaseL = 2.0 * 3.14159265358979323846 * 613.0 * n / sampleRate;
        const auto phaseR = 2.0 * 3.14159265358979323846 * 947.0 * n / sampleRate;
        left[static_cast<std::size_t>(n)] = 0.3f * static_cast<float>(std::sin(phaseL));
        right[static_cast<std::size_t>(n)] = 0.3f * static_cast<float>(std::sin(phaseR));
    }

    const auto diffuseOutput = render(left, right, p);
    const auto diffuseSurround = channelEnergy(diffuseOutput[sbx::dsp::SbxUpmixEngine::sl], warmup)
                               + channelEnergy(diffuseOutput[sbx::dsp::SbxUpmixEngine::sideRight], warmup)
                               + channelEnergy(diffuseOutput[sbx::dsp::SbxUpmixEngine::rl], warmup)
                               + channelEnergy(diffuseOutput[sbx::dsp::SbxUpmixEngine::rr], warmup);
    if (!std::isfinite(diffuseSurround) || diffuseSurround <= surroundEnergy * 8.0f)
    {
        std::cerr << "Adaptive PAD test failed: diffuse input did not open surround. diffuse="
                  << diffuseSurround << " mono=" << surroundEnergy << "\n";
        return 3;
    }

    std::cout << "DSP smoke test passed. Total=" << energy
              << " mono surround=" << surroundEnergy
              << " diffuse surround=" << diffuseSurround << "\n";
    return 0;
}
