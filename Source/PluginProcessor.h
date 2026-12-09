#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// Knee positions: how far up the ceiling the rounding starts (Soft / Mid / Hard)
inline constexpr float kKneeFractions[3] = { 0.20f, 0.50f, 0.85f };

// Clean below the knee, smooth round-off above it, never exceeds the ceiling.
inline float clipSample (float x, float ceiling, float kneeFrac) noexcept
{
    // Linear up to the knee, then a smooth shoulder that lands EXACTLY on the ceiling.
    // Anything at or above the ceiling is held at the ceiling, so the output never exceeds it.
    const float knee = kneeFrac * ceiling;
    const float a = std::abs (x);
    if (a <= knee)
        return x;

    const float y = [&]
    {
        if (a >= ceiling)
            return ceiling;
        const float t = (a - knee) / (ceiling - knee);   // 0..1 across the shoulder
        const float g = t + t * t - t * t * t;           // slope 1 at the knee, slope 0 at the ceiling
        return knee + (ceiling - knee) * g;
    }();

    return x < 0.0f ? -y : y;
}

class ClipperProcessor : public juce::AudioProcessor
{
public:
    ClipperProcessor();
    ~ClipperProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Peak values since the editor last looked (the editor reads and resets them)
    std::atomic<float> meterGR { 0.0f };   // gain reduction in dB
    std::atomic<float> meterL  { 0.0f };   // output peak, linear
    std::atomic<float> meterR  { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // 8x oversampling keeps the clipping clean (very little aliasing)
    juce::dsp::Oversampling<float> oversampling { 2, 3,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };

    juce::SmoothedValue<float> gainSm, ceilSm;
    std::vector<float> ceilBuf;      // per-sample ceiling for the current block
    std::atomic<float>* gainParam   = nullptr;
    std::atomic<float>* ceilParam   = nullptr;
    std::atomic<float>* kneeParam   = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClipperProcessor)
};
