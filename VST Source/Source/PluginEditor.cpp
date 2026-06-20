#include "PluginEditor.h"

namespace
{
juce::Colour backgroundColour() { return juce::Colour(0xff17191d); }
juce::Colour panelColour() { return juce::Colour(0xff242831); }
juce::Colour textColour() { return juce::Colour(0xffe6e8ef); }
juce::Colour subTextColour() { return juce::Colour(0xffaeb4c4); }
juce::Colour accentColour() { return juce::Colour(0xff78a9ff); }
} // namespace

ParameterKnob::ParameterKnob(juce::AudioProcessorValueTreeState& state,
                             const juce::String& parameterId,
                             const juce::String& displayName,
                             int decimals)
{
    nameLabel.setText(displayName, juce::dontSendNotification);
    nameLabel.setJustificationType(juce::Justification::centred);
    nameLabel.setColour(juce::Label::textColourId, subTextColour());
    nameLabel.setFont(juce::FontOptions(13.0f));
    addAndMakeVisible(nameLabel);

    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 20);
    slider.setNumDecimalPlacesToDisplay(decimals);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour());
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3a404d));
    slider.setColour(juce::Slider::thumbColourId, textColour());
    slider.setColour(juce::Slider::textBoxTextColourId, textColour());
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff111319));
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff343946));
    addAndMakeVisible(slider);

    attachment = std::make_unique<SliderAttachment>(state, parameterId, slider);
}

void ParameterKnob::resized()
{
    auto area = getLocalBounds();
    nameLabel.setBounds(area.removeFromTop(22));
    slider.setBounds(area.reduced(2));
}

SBXStyleUpmixAudioProcessorEditor::SBXStyleUpmixAudioProcessorEditor(SBXStyleUpmixAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    titleLabel.setText("SBX Style Upmix", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    titleLabel.setFont(juce::FontOptions(24.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, textColour());
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("2ch stereo -> 7.1 virtual speaker bus | FL FR C LFE RL RR SL SR", juce::dontSendNotification);
    subtitleLabel.setJustificationType(juce::Justification::centredLeft);
    subtitleLabel.setFont(juce::FontOptions(13.5f));
    subtitleLabel.setColour(juce::Label::textColourId, subTextColour());
    addAndMakeVisible(subtitleLabel);

    bypassButton.setButtonText("Bypass");
    bypassButton.setColour(juce::ToggleButton::textColourId, textColour());
    addAndMakeVisible(bypassButton);
    bypassAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "bypass", bypassButton);

    const std::array presetNames { "Default", "Gentle", "Wide", "Cinema" };
    const std::array presetIds {
        SBXStyleUpmixAudioProcessor::ParameterPreset::defaults,
        SBXStyleUpmixAudioProcessor::ParameterPreset::gentle,
        SBXStyleUpmixAudioProcessor::ParameterPreset::wide,
        SBXStyleUpmixAudioProcessor::ParameterPreset::cinema
    };

    for (std::size_t i = 0; i < presetButtons.size(); ++i)
    {
        auto& button = presetButtons[i];
        button.setButtonText(presetNames[i]);
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff303642));
        button.setColour(juce::TextButton::buttonOnColourId, accentColour());
        button.setColour(juce::TextButton::textColourOffId, textColour());
        button.setColour(juce::TextButton::textColourOnId, textColour());
        button.onClick = [this, preset = presetIds[i]]
        {
            audioProcessor.applyParameterPreset(preset);
        };
        addAndMakeVisible(button);
    }

    configureSectionLabel(globalLabel, "Global / Adaptive PAD");
    configureSectionLabel(matrixLabel, "M/S Matrix");
    configureSectionLabel(spectralLabel, "Crossover / Decorrelation");
    configureSectionLabel(sideBandLabel, "Band-dependent Side shaping");

    addAndMakeVisible(globalLabel);
    addAndMakeVisible(matrixLabel);
    addAndMakeVisible(spectralLabel);
    addAndMakeVisible(sideBandLabel);

    addKnob("amount", "Amount", 2);
    addKnob("centerProtect", "Center Protect", 2);
    addKnob("bassProtect", "Bass Protect", 2);
    addKnob("outputTrimDb", "Output Trim", 1);
    addKnob("limiterDrive", "Limiter Drive", 2);
    addKnob("limiterCeilingDb", "Ceiling", 1);
    addKnob("adaptivePad", "Adaptive PAD", 2);
    addKnob("centerWidth", "Center Width", 2);
    addKnob("centerCompensation", "Center Comp", 2);
    addKnob("primaryLeak", "Primary Leak", 2);

    addKnob("gMF", "Front M", 2);
    addKnob("gSF", "Front S", 2);
    addKnob("gMS", "Side M", 2);
    addKnob("gSS", "Side S", 2);
    addKnob("gMR", "Rear M", 2);
    addKnob("gSR", "Rear S", 2);
    addKnob("centerGain", "Center", 2);
    addKnob("lfeGain", "LFE", 2);

    addKnob("lowCrossHz", "Low X", 0);
    addKnob("highCrossHz", "High X", 0);
    addKnob("lfeLowpassHz", "LFE LPF", 0);
    addKnob("sideDelayMs", "Side Delay", 1);
    addKnob("rearDelayMs", "Rear Delay", 1);
    addKnob("decorrelation", "Decorrelate", 2);
    addKnob("allpassDepth", "All-pass", 2);

    addKnob("sFrontLow", "Front Low S", 2);
    addKnob("sFrontMid", "Front Mid S", 2);
    addKnob("sFrontHigh", "Front High S", 2);
    addKnob("sSideLow", "Side Low S", 2);
    addKnob("sSideMid", "Side Mid S", 2);
    addKnob("sSideHigh", "Side High S", 2);
    addKnob("sRearLow", "Rear Low S", 2);
    addKnob("sRearMid", "Rear Mid S", 2);
    addKnob("sRearHigh", "Rear High S", 2);

    setResizable(true, true);
    setResizeLimits(940, 620, 1600, 980);
    setSize(1220, 760);
}

void SBXStyleUpmixAudioProcessorEditor::configureSectionLabel(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centredLeft);
    label.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, accentColour());
}

void SBXStyleUpmixAudioProcessorEditor::addKnob(const juce::String& parameterId,
                                                const juce::String& displayName,
                                                int decimals)
{
    auto knob = std::make_unique<ParameterKnob>(audioProcessor.apvts, parameterId, displayName, decimals);
    addAndMakeVisible(*knob);
    knobs.push_back(std::move(knob));
}

void SBXStyleUpmixAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(backgroundColour());

    auto area = getLocalBounds().reduced(12);
    area.removeFromTop(96);

    auto drawPanel = [&g](juce::Rectangle<int> r)
    {
        g.setColour(panelColour());
        g.fillRoundedRectangle(r.toFloat(), 10.0f);
        g.setColour(juce::Colour(0xff323847));
        g.drawRoundedRectangle(r.toFloat(), 10.0f, 1.0f);
    };

    drawPanel(area.removeFromTop(132));
    area.removeFromTop(10);
    drawPanel(area.removeFromTop(132));
    area.removeFromTop(10);
    drawPanel(area.removeFromTop(132));
    area.removeFromTop(10);
    drawPanel(area.removeFromTop(158));
}

void SBXStyleUpmixAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(18);

    auto header = area.removeFromTop(42);
    titleLabel.setBounds(header.removeFromLeft(300));
    bypassButton.setBounds(header.removeFromRight(110));
    subtitleLabel.setBounds(header);

    area.removeFromTop(8);
    auto presetRow = area.removeFromTop(34);
    layoutPresetButtons(presetRow.removeFromLeft(420));

    area.removeFromTop(8);

    auto global = area.removeFromTop(132).reduced(12, 8);
    globalLabel.setBounds(global.removeFromTop(22));
    layoutKnobs(0, 10, global, 10);

    area.removeFromTop(10);
    auto matrix = area.removeFromTop(132).reduced(12, 8);
    matrixLabel.setBounds(matrix.removeFromTop(22));
    layoutKnobs(10, 8, matrix, 8);

    area.removeFromTop(10);
    auto spectral = area.removeFromTop(132).reduced(12, 8);
    spectralLabel.setBounds(spectral.removeFromTop(22));
    layoutKnobs(18, 7, spectral, 7);

    area.removeFromTop(10);
    auto sideBand = area.removeFromTop(158).reduced(12, 8);
    sideBandLabel.setBounds(sideBand.removeFromTop(22));
    layoutKnobs(25, 9, sideBand, 9);
}

void SBXStyleUpmixAudioProcessorEditor::layoutPresetButtons(juce::Rectangle<int> area)
{
    area = area.reduced(0, 2);
    const auto gap = 8;
    const auto buttonW = (area.getWidth() - gap * (static_cast<int>(presetButtons.size()) - 1))
                       / static_cast<int>(presetButtons.size());

    for (auto& button : presetButtons)
    {
        button.setBounds(area.removeFromLeft(buttonW));
        area.removeFromLeft(gap);
    }
}

void SBXStyleUpmixAudioProcessorEditor::layoutKnobs(int startIndex, int count, juce::Rectangle<int> area, int columns)
{
    if (columns <= 0)
        return;

    const auto rows = (count + columns - 1) / columns;
    const auto cellW = area.getWidth() / columns;
    const auto cellH = area.getHeight() / std::max(1, rows);

    for (int i = 0; i < count; ++i)
    {
        const auto index = startIndex + i;
        if (index < 0 || index >= static_cast<int>(knobs.size()))
            continue;

        const auto col = i % columns;
        const auto row = i / columns;
        auto cell = juce::Rectangle<int>(area.getX() + col * cellW,
                                         area.getY() + row * cellH,
                                         cellW,
                                         cellH).reduced(6, 2);
        knobs[static_cast<std::size_t>(index)]->setBounds(cell);
    }
}
