#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using APVTS = juce::AudioProcessorValueTreeState;

struct PresetValue
{
    const char* id;
    float value;
};

std::unique_ptr<juce::AudioParameterFloat> floatParam(const juce::String& id,
                                                      const juce::String& name,
                                                      float minValue,
                                                      float maxValue,
                                                      float defaultValue,
                                                      const juce::String& unit = {},
                                                      float interval = 0.001f)
{
    juce::NormalisableRange<float> range { minValue, maxValue, interval };
    return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name, range, defaultValue,
                                                       juce::AudioParameterFloatAttributes().withLabel(unit));
}

void setParameterValue(APVTS& state, const char* id, float value)
{
    if (auto* parameter = state.getParameter(id))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
        parameter->endChangeGesture();
    }
    else
    {
        jassertfalse;
    }
}
} // namespace

SBXStyleUpmixAudioProcessor::SBXStyleUpmixAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::create7point1(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

APVTS::ParameterLayout SBXStyleUpmixAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "bypass", 1 }, "Bypass", false));

    params.push_back(floatParam("amount", "Surround Amount", 0.0f, 1.0f, 0.55f));
    params.push_back(floatParam("outputTrimDb", "Output Trim", -24.0f, 6.0f, -6.0f, "dB", 0.01f));
    params.push_back(floatParam("limiterDrive", "Soft Limiter Drive", 0.0f, 1.0f, 0.0f));
    params.push_back(floatParam("limiterCeilingDb", "Limiter Ceiling", -12.0f, 0.0f, -1.0f, "dB", 0.01f));

    params.push_back(floatParam("gMF", "Front Mid", 0.0f, 1.30f, 0.82f));
    params.push_back(floatParam("gSF", "Front Side", 0.0f, 1.30f, 0.52f));
    params.push_back(floatParam("gMS", "Side Mid", 0.0f, 1.30f, 0.18f));
    params.push_back(floatParam("gSS", "Side Side", 0.0f, 1.30f, 0.62f));
    params.push_back(floatParam("gMR", "Rear Mid", 0.0f, 1.30f, 0.06f));
    params.push_back(floatParam("gSR", "Rear Side", 0.0f, 1.30f, 0.34f));
    params.push_back(floatParam("centerGain", "Center Gain", 0.0f, 1.20f, 0.32f));
    params.push_back(floatParam("lfeGain", "LFE Gain", 0.0f, 1.00f, 0.18f));

    params.push_back(floatParam("centerProtect", "Center Protect", 0.0f, 1.0f, 0.65f));
    params.push_back(floatParam("bassProtect", "Bass Protect", 0.0f, 1.0f, 0.70f));
    params.push_back(floatParam("adaptivePad", "Adaptive PAD", 0.0f, 1.0f, 0.80f));
    params.push_back(floatParam("centerWidth", "Center Width", 0.05f, 1.0f, 0.42f));
    params.push_back(floatParam("centerCompensation", "Center Compensation", 0.0f, 1.0f, 0.50f));
    params.push_back(floatParam("primaryLeak", "Primary Surround Leak", 0.0f, 0.30f, 0.04f));
    params.push_back(floatParam("lowCrossHz", "Low/Mid Xover", 60.0f, 600.0f, 180.0f, "Hz", 1.0f));
    params.push_back(floatParam("highCrossHz", "Mid/High Xover", 1000.0f, 12000.0f, 4200.0f, "Hz", 1.0f));
    params.push_back(floatParam("lfeLowpassHz", "LFE Lowpass", 50.0f, 220.0f, 120.0f, "Hz", 1.0f));

    params.push_back(floatParam("sFrontLow", "Front S Low", 0.0f, 1.80f, 0.70f));
    params.push_back(floatParam("sFrontMid", "Front S Mid", 0.0f, 1.80f, 0.92f));
    params.push_back(floatParam("sFrontHigh", "Front S High", 0.0f, 1.80f, 1.00f));
    params.push_back(floatParam("sSideLow", "Side S Low", 0.0f, 1.80f, 0.18f));
    params.push_back(floatParam("sSideMid", "Side S Mid", 0.0f, 1.80f, 1.00f));
    params.push_back(floatParam("sSideHigh", "Side S High", 0.0f, 1.80f, 1.15f));
    params.push_back(floatParam("sRearLow", "Rear S Low", 0.0f, 1.80f, 0.05f));
    params.push_back(floatParam("sRearMid", "Rear S Mid", 0.0f, 1.80f, 0.82f));
    params.push_back(floatParam("sRearHigh", "Rear S High", 0.0f, 1.80f, 0.92f));

    params.push_back(floatParam("sideDelayMs", "Side Delay", 0.0f, 30.0f, 3.5f, "ms", 0.01f));
    params.push_back(floatParam("rearDelayMs", "Rear Delay", 0.0f, 45.0f, 9.0f, "ms", 0.01f));
    params.push_back(floatParam("decorrelation", "Decorrelate Mix", 0.0f, 1.0f, 0.35f));
    params.push_back(floatParam("allpassDepth", "All-pass Depth", 0.0f, 1.0f, 0.40f));

    return { params.begin(), params.end() };
}

void SBXStyleUpmixAudioProcessor::applyParameterPreset(ParameterPreset preset)
{
    static constexpr PresetValue defaultPreset[] {
        { "amount", 0.55f },
        { "outputTrimDb", -6.0f },
        { "limiterDrive", 0.0f },
        { "limiterCeilingDb", -1.0f },
        { "gMF", 0.82f },
        { "gSF", 0.52f },
        { "gMS", 0.18f },
        { "gSS", 0.62f },
        { "gMR", 0.06f },
        { "gSR", 0.34f },
        { "centerGain", 0.32f },
        { "lfeGain", 0.18f },
        { "centerProtect", 0.65f },
        { "bassProtect", 0.70f },
        { "adaptivePad", 0.80f },
        { "centerWidth", 0.42f },
        { "centerCompensation", 0.50f },
        { "primaryLeak", 0.04f },
        { "lowCrossHz", 180.0f },
        { "highCrossHz", 4200.0f },
        { "lfeLowpassHz", 120.0f },
        { "sFrontLow", 0.70f },
        { "sFrontMid", 0.92f },
        { "sFrontHigh", 1.00f },
        { "sSideLow", 0.18f },
        { "sSideMid", 1.00f },
        { "sSideHigh", 1.15f },
        { "sRearLow", 0.05f },
        { "sRearMid", 0.82f },
        { "sRearHigh", 0.92f },
        { "sideDelayMs", 3.5f },
        { "rearDelayMs", 9.0f },
        { "decorrelation", 0.35f },
        { "allpassDepth", 0.40f },
    };

    static constexpr PresetValue gentlePreset[] {
        { "amount", 0.38f },
        { "outputTrimDb", -4.5f },
        { "limiterDrive", 0.0f },
        { "limiterCeilingDb", -1.0f },
        { "gMF", 0.92f },
        { "gSF", 0.34f },
        { "gMS", 0.10f },
        { "gSS", 0.42f },
        { "gMR", 0.03f },
        { "gSR", 0.20f },
        { "centerGain", 0.24f },
        { "lfeGain", 0.10f },
        { "centerProtect", 0.78f },
        { "bassProtect", 0.86f },
        { "adaptivePad", 0.92f },
        { "centerWidth", 0.32f },
        { "centerCompensation", 0.58f },
        { "primaryLeak", 0.02f },
        { "lowCrossHz", 190.0f },
        { "highCrossHz", 4800.0f },
        { "lfeLowpassHz", 105.0f },
        { "sFrontLow", 0.55f },
        { "sFrontMid", 0.74f },
        { "sFrontHigh", 0.82f },
        { "sSideLow", 0.08f },
        { "sSideMid", 0.70f },
        { "sSideHigh", 0.82f },
        { "sRearLow", 0.02f },
        { "sRearMid", 0.46f },
        { "sRearHigh", 0.54f },
        { "sideDelayMs", 2.4f },
        { "rearDelayMs", 6.5f },
        { "decorrelation", 0.22f },
        { "allpassDepth", 0.26f },
    };

    static constexpr PresetValue widePreset[] {
        { "amount", 0.72f },
        { "outputTrimDb", -7.5f },
        { "limiterDrive", 0.12f },
        { "limiterCeilingDb", -1.0f },
        { "gMF", 0.76f },
        { "gSF", 0.72f },
        { "gMS", 0.22f },
        { "gSS", 0.86f },
        { "gMR", 0.07f },
        { "gSR", 0.52f },
        { "centerGain", 0.30f },
        { "lfeGain", 0.16f },
        { "centerProtect", 0.62f },
        { "bassProtect", 0.74f },
        { "adaptivePad", 0.72f },
        { "centerWidth", 0.52f },
        { "centerCompensation", 0.42f },
        { "primaryLeak", 0.07f },
        { "lowCrossHz", 170.0f },
        { "highCrossHz", 3900.0f },
        { "lfeLowpassHz", 115.0f },
        { "sFrontLow", 0.62f },
        { "sFrontMid", 1.04f },
        { "sFrontHigh", 1.14f },
        { "sSideLow", 0.16f },
        { "sSideMid", 1.22f },
        { "sSideHigh", 1.40f },
        { "sRearLow", 0.04f },
        { "sRearMid", 0.98f },
        { "sRearHigh", 1.12f },
        { "sideDelayMs", 5.2f },
        { "rearDelayMs", 12.0f },
        { "decorrelation", 0.50f },
        { "allpassDepth", 0.55f },
    };

    static constexpr PresetValue cinemaPreset[] {
        { "amount", 0.82f },
        { "outputTrimDb", -9.0f },
        { "limiterDrive", 0.20f },
        { "limiterCeilingDb", -1.5f },
        { "gMF", 0.72f },
        { "gSF", 0.48f },
        { "gMS", 0.26f },
        { "gSS", 0.72f },
        { "gMR", 0.10f },
        { "gSR", 0.62f },
        { "centerGain", 0.46f },
        { "lfeGain", 0.28f },
        { "centerProtect", 0.82f },
        { "bassProtect", 0.78f },
        { "adaptivePad", 0.88f },
        { "centerWidth", 0.38f },
        { "centerCompensation", 0.62f },
        { "primaryLeak", 0.04f },
        { "lowCrossHz", 160.0f },
        { "highCrossHz", 3600.0f },
        { "lfeLowpassHz", 120.0f },
        { "sFrontLow", 0.58f },
        { "sFrontMid", 0.90f },
        { "sFrontHigh", 0.96f },
        { "sSideLow", 0.14f },
        { "sSideMid", 1.08f },
        { "sSideHigh", 1.22f },
        { "sRearLow", 0.04f },
        { "sRearMid", 1.06f },
        { "sRearHigh", 1.18f },
        { "sideDelayMs", 6.5f },
        { "rearDelayMs", 16.0f },
        { "decorrelation", 0.58f },
        { "allpassDepth", 0.62f },
    };

    const PresetValue* values = defaultPreset;
    std::size_t count = std::size(defaultPreset);

    switch (preset)
    {
        case ParameterPreset::defaults:
            values = defaultPreset;
            count = std::size(defaultPreset);
            break;
        case ParameterPreset::gentle:
            values = gentlePreset;
            count = std::size(gentlePreset);
            break;
        case ParameterPreset::wide:
            values = widePreset;
            count = std::size(widePreset);
            break;
        case ParameterPreset::cinema:
            values = cinemaPreset;
            count = std::size(cinemaPreset);
            break;
    }

    for (std::size_t i = 0; i < count; ++i)
        setParameterValue(apvts, values[i].id, values[i].value);
}

const juce::String SBXStyleUpmixAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SBXStyleUpmixAudioProcessor::acceptsMidi() const { return false; }
bool SBXStyleUpmixAudioProcessor::producesMidi() const { return false; }
bool SBXStyleUpmixAudioProcessor::isMidiEffect() const { return false; }
double SBXStyleUpmixAudioProcessor::getTailLengthSeconds() const { return 0.1; }

int SBXStyleUpmixAudioProcessor::getNumPrograms() { return 1; }
int SBXStyleUpmixAudioProcessor::getCurrentProgram() { return 0; }
void SBXStyleUpmixAudioProcessor::setCurrentProgram(int) {}
const juce::String SBXStyleUpmixAudioProcessor::getProgramName(int) { return {}; }
void SBXStyleUpmixAudioProcessor::changeProgramName(int, const juce::String&) {}

void SBXStyleUpmixAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock);
    scratchL.assign(static_cast<std::size_t>(std::max(1, samplesPerBlock)), 0.0f);
    scratchR.assign(static_cast<std::size_t>(std::max(1, samplesPerBlock)), 0.0f);
}

void SBXStyleUpmixAudioProcessor::releaseResources()
{
    engine.reset();
}

bool SBXStyleUpmixAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    // Output is always the 7.1 virtual-speaker bus.
    if (output != juce::AudioChannelSet::create7point1())
        return false;

    // Accept a plain 2ch stereo feed (only L/R are read) or a 7.1 bus
    // whose first two channels carry the stereo source (classic SBX wiring).
    return input == juce::AudioChannelSet::stereo()
        || input == juce::AudioChannelSet::create7point1();
}

float SBXStyleUpmixAudioProcessor::getFloatParam(const char* parameterId) const
{
    if (const auto* p = apvts.getRawParameterValue(parameterId))
        return p->load();

    jassertfalse;
    return 0.0f;
}

sbx::dsp::SbxUpmixParameters SBXStyleUpmixAudioProcessor::readParameters() const
{
    sbx::dsp::SbxUpmixParameters p;

    p.bypass = getFloatParam("bypass") > 0.5f;
    p.amount = getFloatParam("amount");
    p.outputTrimDb = getFloatParam("outputTrimDb");
    p.limiterDrive = getFloatParam("limiterDrive");
    p.limiterCeilingDb = getFloatParam("limiterCeilingDb");

    p.gMF = getFloatParam("gMF");
    p.gSF = getFloatParam("gSF");
    p.gMS = getFloatParam("gMS");
    p.gSS = getFloatParam("gSS");
    p.gMR = getFloatParam("gMR");
    p.gSR = getFloatParam("gSR");
    p.centerGain = getFloatParam("centerGain");
    p.lfeGain = getFloatParam("lfeGain");

    p.centerProtect = getFloatParam("centerProtect");
    p.bassProtect = getFloatParam("bassProtect");
    p.adaptivePad = getFloatParam("adaptivePad");
    p.centerWidth = getFloatParam("centerWidth");
    p.centerCompensation = getFloatParam("centerCompensation");
    p.primaryLeak = getFloatParam("primaryLeak");
    p.lowCrossHz = getFloatParam("lowCrossHz");
    p.highCrossHz = getFloatParam("highCrossHz");
    p.lfeLowpassHz = getFloatParam("lfeLowpassHz");

    p.sFrontLow = getFloatParam("sFrontLow");
    p.sFrontMid = getFloatParam("sFrontMid");
    p.sFrontHigh = getFloatParam("sFrontHigh");
    p.sSideLow = getFloatParam("sSideLow");
    p.sSideMid = getFloatParam("sSideMid");
    p.sSideHigh = getFloatParam("sSideHigh");
    p.sRearLow = getFloatParam("sRearLow");
    p.sRearMid = getFloatParam("sRearMid");
    p.sRearHigh = getFloatParam("sRearHigh");

    p.sideDelayMs = getFloatParam("sideDelayMs");
    p.rearDelayMs = getFloatParam("rearDelayMs");
    p.decorrelation = getFloatParam("decorrelation");
    p.allpassDepth = getFloatParam("allpassDepth");

    return p;
}

void SBXStyleUpmixAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    // True bypass: pass the stereo source straight through the front L/R
    // (no trim, no limiter, no colouration) and silence the surround channels.
    if (getFloatParam("bypass") > 0.5f)
    {
        for (int ch = 2; ch < numChannels; ++ch)
            buffer.clear(ch, 0, numSamples);
        return;
    }

    if (static_cast<int>(scratchL.size()) < numSamples)
    {
        scratchL.resize(static_cast<std::size_t>(numSamples));
        scratchR.resize(static_cast<std::size_t>(numSamples));
    }

    if (numChannels > 0)
        std::copy(buffer.getReadPointer(0), buffer.getReadPointer(0) + numSamples, scratchL.begin());
    else
        std::fill(scratchL.begin(), scratchL.begin() + numSamples, 0.0f);

    if (numChannels > 1)
        std::copy(buffer.getReadPointer(1), buffer.getReadPointer(1) + numSamples, scratchR.begin());
    else
        std::fill(scratchR.begin(), scratchR.begin() + numSamples, 0.0f);

    for (int ch = 0; ch < sbx::dsp::SbxUpmixEngine::numChannels; ++ch)
        outputPointers[static_cast<std::size_t>(ch)] = ch < numChannels ? buffer.getWritePointer(ch) : nullptr;

    engine.processBlock(scratchL.data(), scratchR.data(), outputPointers, numSamples, readParameters());

    for (int ch = sbx::dsp::SbxUpmixEngine::numChannels; ch < numChannels; ++ch)
        buffer.clear(ch, 0, numSamples);
}

void SBXStyleUpmixAudioProcessor::processBlock(juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    buffer.clear();
}

bool SBXStyleUpmixAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* SBXStyleUpmixAudioProcessor::createEditor()
{
    return new SBXStyleUpmixAudioProcessorEditor(*this);
}

juce::AudioProcessorParameter* SBXStyleUpmixAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter("bypass");
}

void SBXStyleUpmixAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void SBXStyleUpmixAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SBXStyleUpmixAudioProcessor();
}
