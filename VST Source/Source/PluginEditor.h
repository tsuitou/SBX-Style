#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <array>
#include <memory>
#include <vector>

class ParameterKnob final : public juce::Component
{
public:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    ParameterKnob(juce::AudioProcessorValueTreeState& state,
                  const juce::String& parameterId,
                  const juce::String& displayName,
                  int decimals = 2);

    void resized() override;

private:
    juce::Label nameLabel;
    juce::Slider slider;
    std::unique_ptr<SliderAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParameterKnob)
};

class SBXStyleUpmixAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SBXStyleUpmixAudioProcessorEditor(SBXStyleUpmixAudioProcessor&);
    ~SBXStyleUpmixAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    SBXStyleUpmixAudioProcessor& audioProcessor;

    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::ToggleButton bypassButton;
    std::unique_ptr<ButtonAttachment> bypassAttachment;
    std::array<juce::TextButton, 4> presetButtons;

    juce::Label globalLabel;
    juce::Label matrixLabel;
    juce::Label spectralLabel;
    juce::Label sideBandLabel;

    std::vector<std::unique_ptr<ParameterKnob>> knobs;

    void addKnob(const juce::String& parameterId, const juce::String& displayName, int decimals = 2);
    void layoutKnobs(int startIndex, int count, juce::Rectangle<int> area, int columns);
    void layoutPresetButtons(juce::Rectangle<int> area);
    static void configureSectionLabel(juce::Label& label, const juce::String& text);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SBXStyleUpmixAudioProcessorEditor)
};
