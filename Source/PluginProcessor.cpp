#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Clean below the knee, smooth round-off above it, never exceeds the ceiling.
    // kneeFrac: how far up the ceiling the rounding starts (small = soft, large = hard)
    inline float clipSample (float x, float ceiling, float kneeFrac) noexcept
    {
        const float knee = kneeFrac * ceiling;
        const float a = std::abs (x);
        if (a <= knee)
            return x;
        const float range = ceiling - knee;
        const float y = knee + range * std::tanh ((a - knee) / range);
        return x < 0.0f ? -y : y;
    }
}

ClipperProcessor::ClipperProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    gainParam = apvts.getRawParameterValue ("gain");
    ceilParam = apvts.getRawParameterValue ("ceiling");
    kneeParam = apvts.getRawParameterValue ("knee");
}

juce::AudioProcessorValueTreeState::ParameterLayout ClipperProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "gain", 1 }, "Gain",
        NormalisableRange<float> (0.0f, 24.0f, 0.01f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "ceiling", 1 }, "Ceiling",
        NormalisableRange<float> (-12.0f, 0.0f, 0.01f), -0.3f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    p.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { "knee", 1 }, "Knee",
        StringArray { "Soft", "Mid", "Hard" }, 1));

    return { p.begin(), p.end() };
}

void ClipperProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    oversampling.reset();
    oversampling.initProcessing ((size_t) samplesPerBlock);
    setLatencySamples ((int) oversampling.getLatencyInSamples());

    gainSm.reset (sampleRate, 0.02);
    ceilSm.reset (sampleRate, 0.02);
    gainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));
    ceilSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (ceilParam->load()));
}

bool ClipperProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ClipperProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    gainSm.setTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));
    ceilSm.setTargetValue (juce::Decibels::decibelsToGain (ceilParam->load()));

    static constexpr float kneeFractions[3] = { 0.20f, 0.50f, 0.85f };
    const int kneeIndex = juce::jlimit (0, 2, (int) std::round (kneeParam->load()));
    const float kneeFrac = kneeFractions[kneeIndex];

    // Gain
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSm.getNextValue();
        l[i] *= g;
        r[i] *= g;
    }

    // Clip at 4x
    const float ceiling = ceilSm.skip (n);
    juce::dsp::AudioBlock<float> block (buffer);
    auto blk = block.getSubsetChannelBlock (0, 2).getSubBlock (0, (size_t) n);
    auto& os = oversampling.processSamplesUp (blk);
    const size_t m = os.getNumSamples();
    for (size_t ch = 0; ch < 2; ++ch)
    {
        float* d = os.getChannelPointer (ch);
        for (size_t i = 0; i < m; ++i)
            d[i] = clipSample (d[i], ceiling, kneeFrac);
    }
    oversampling.processSamplesDown (blk);
}

juce::AudioProcessorEditor* ClipperProcessor::createEditor()
{
    return new ClipperEditor (*this);
}

void ClipperProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ClipperProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ClipperProcessor();
}
