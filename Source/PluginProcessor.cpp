#include "PluginProcessor.h"
#include "PluginEditor.h"

ClipperProcessor::ClipperProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    gainParam   = apvts.getRawParameterValue ("gain");
    ceilParam   = apvts.getRawParameterValue ("ceiling");
    kneeParam   = apvts.getRawParameterValue ("knee");
    bypassParam = apvts.getRawParameterValue ("bypass");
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

    p.push_back (std::make_unique<AudioParameterBool> (
        ParameterID { "bypass", 1 }, "Bypass", false));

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

    // Bypass keeps the same signal path (and latency) but with unity gain and a
    // ceiling far above the signal, so switching is smooth and click-free.
    const bool bypassed = bypassParam->load() > 0.5f;
    gainSm.setTargetValue (bypassed ? 1.0f : juce::Decibels::decibelsToGain (gainParam->load()));
    ceilSm.setTargetValue (bypassed ? 4.0f : juce::Decibels::decibelsToGain (ceilParam->load()));

    const int kneeIndex = juce::jlimit (0, 2, (int) std::round (kneeParam->load()));
    const float kneeFrac = kKneeFractions[kneeIndex];

    // Gain
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    float preMax = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSm.getNextValue();
        l[i] *= g;
        r[i] *= g;
        preMax = juce::jmax (preMax, std::abs (l[i]), std::abs (r[i]));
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

    // Meters
    float pl = 0.0f, pr = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        pl = juce::jmax (pl, std::abs (l[i]));
        pr = juce::jmax (pr, std::abs (r[i]));
    }
    const float postMax = juce::jmax (pl, pr);
    float gr = 0.0f;
    if (! bypassed && preMax > 1.0e-6f && postMax > 1.0e-6f)
        gr = juce::jmax (0.0f, 20.0f * std::log10 (preMax / postMax));

    meterGR.store (juce::jmax (meterGR.load (std::memory_order_relaxed), gr),  std::memory_order_relaxed);
    meterL.store  (juce::jmax (meterL.load  (std::memory_order_relaxed), pl),  std::memory_order_relaxed);
    meterR.store  (juce::jmax (meterR.load  (std::memory_order_relaxed), pr),  std::memory_order_relaxed);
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
