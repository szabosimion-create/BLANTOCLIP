#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Clean below the knee, smooth round-off above it, never exceeds the ceiling.
    inline float softClip (float x, float ceiling) noexcept
    {
        const float knee = 0.5f * ceiling;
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
    driveParam = apvts.getRawParameterValue ("drive");
    ceilParam  = apvts.getRawParameterValue ("ceiling");
    mixParam   = apvts.getRawParameterValue ("mix");
}

juce::AudioProcessorValueTreeState::ParameterLayout ClipperProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "drive", 1 }, "Drive",
        NormalisableRange<float> (0.0f, 24.0f, 0.01f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "ceiling", 1 }, "Ceiling",
        NormalisableRange<float> (-12.0f, 0.0f, 0.01f), -0.3f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    return { p.begin(), p.end() };
}

void ClipperProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    oversampling.reset();
    oversampling.initProcessing ((size_t) samplesPerBlock);

    const float latency = oversampling.getLatencyInSamples();
    setLatencySamples ((int) latency);

    dryDelay.prepare (spec);
    dryDelay.setDelay (latency);
    dryBuf.setSize (2, samplesPerBlock);

    driveSm.reset (sampleRate, 0.02);
    ceilSm.reset  (sampleRate, 0.02);
    mixSm.reset   (sampleRate, 0.02);
    driveSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (driveParam->load()));
    ceilSm.setCurrentAndTargetValue  (juce::Decibels::decibelsToGain (ceilParam->load()));
    mixSm.setCurrentAndTargetValue   (mixParam->load() * 0.01f);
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

    driveSm.setTargetValue (juce::Decibels::decibelsToGain (driveParam->load()));
    ceilSm.setTargetValue  (juce::Decibels::decibelsToGain (ceilParam->load()));
    mixSm.setTargetValue   (mixParam->load() * 0.01f);

    // Delayed dry copy (matches the oversampler latency)
    if (dryBuf.getNumSamples() < n)
        dryBuf.setSize (2, n, false, false, true);
    for (int ch = 0; ch < 2; ++ch)
        dryBuf.copyFrom (ch, 0, buffer, ch, 0, n);
    {
        juce::dsp::AudioBlock<float> dryBlock (dryBuf);
        auto sub = dryBlock.getSubBlock (0, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (sub);
        dryDelay.process (ctx);
    }

    // Drive
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float g = driveSm.getNextValue();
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
            d[i] = softClip (d[i], ceiling);
    }
    oversampling.processSamplesDown (blk);

    // Mix
    const float* dl = dryBuf.getReadPointer (0);
    const float* dr = dryBuf.getReadPointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float w = mixSm.getNextValue();
        l[i] = dl[i] * (1.0f - w) + l[i] * w;
        r[i] = dr[i] * (1.0f - w) + r[i] * w;
    }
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
