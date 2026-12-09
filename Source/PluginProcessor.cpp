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

    ceilBuf.assign ((size_t) juce::jmax (samplesPerBlock, 16), 1.0f);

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

    const int kneeIndex = juce::jlimit (0, 2, (int) std::round (kneeParam->load()));
    const float kneeFrac = kKneeFractions[kneeIndex];

    // Gain, and a smooth per-sample ceiling
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    const int cap = (int) ceilBuf.size();
    float preMax = 0.0f;
    float lastCeil = ceilSm.getCurrentValue();
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSm.getNextValue();
        l[i] *= g;
        r[i] *= g;
        preMax = juce::jmax (preMax, std::abs (l[i]), std::abs (r[i]));

        lastCeil = ceilSm.getNextValue();
        if (i < cap)
            ceilBuf[(size_t) i] = lastCeil;
    }
    auto ceilAt = [&] (int i) { return i < cap ? ceilBuf[(size_t) i] : lastCeil; };

    // Soft clip at 8x
    const int factor = (int) oversampling.getOversamplingFactor();
    juce::dsp::AudioBlock<float> block (buffer);
    auto blk = block.getSubsetChannelBlock (0, 2).getSubBlock (0, (size_t) n);
    auto os = oversampling.processSamplesUp (blk);
    const size_t m = os.getNumSamples();
    for (size_t ch = 0; ch < 2; ++ch)
    {
        float* d = os.getChannelPointer (ch);
        for (size_t i = 0; i < m; ++i)
            d[i] = clipSample (d[i], ceilAt ((int) (i / (size_t) factor)), kneeFrac);
    }
    oversampling.processSamplesDown (blk);

    // Safety stage: the down-sampling filter can overshoot a flat-topped wave by a fraction of a dB.
    // This trims that, so the output never goes above the Ceiling you set.
    float pl = 0.0f, pr = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float c = ceilAt (i);
        l[i] = juce::jlimit (-c, c, l[i]);
        r[i] = juce::jlimit (-c, c, r[i]);
        pl = juce::jmax (pl, std::abs (l[i]));
        pr = juce::jmax (pr, std::abs (r[i]));
    }

    // Meters
    const float postMax = juce::jmax (pl, pr);
    float gr = 0.0f;
    if (preMax > 1.0e-6f && postMax > 1.0e-6f)
        gr = juce::jmax (0.0f, 20.0f * std::log10 (preMax / postMax));

    meterGR.store (juce::jmax (meterGR.load (std::memory_order_relaxed), gr), std::memory_order_relaxed);
    meterL.store  (juce::jmax (meterL.load  (std::memory_order_relaxed), pl), std::memory_order_relaxed);
    meterR.store  (juce::jmax (meterR.load  (std::memory_order_relaxed), pr), std::memory_order_relaxed);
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
