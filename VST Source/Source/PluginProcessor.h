#pragma once

#include <JuceHeader.h>
#include "Dsp/SbxUpmixEngine.h"

#include <array>
#include <vector>

class SBXStyleUpmixAudioProcessor final : public juce::AudioProcessor
{
public:
    enum class ParameterPreset
    {
        defaults,
        gentle,
        wide,
        cinema
    };

    SBXStyleUpmixAudioProcessor();
    ~SBXStyleUpmixAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void applyParameterPreset(ParameterPreset preset);

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    sbx::dsp::SbxUpmixEngine engine;
    std::vector<float> scratchL;
    std::vector<float> scratchR;
    std::array<float*, sbx::dsp::SbxUpmixEngine::numChannels> outputPointers {};

    sbx::dsp::SbxUpmixParameters readParameters() const;
    float getFloatParam(const char* parameterId) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SBXStyleUpmixAudioProcessor)
};
