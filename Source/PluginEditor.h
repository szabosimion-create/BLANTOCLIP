#pragma once
#include "PluginProcessor.h"

// Rotary sweep (radians, clockwise from 12 o'clock)
inline constexpr float kKnobStart = juce::MathConstants<float>::pi * 1.15f;
inline constexpr float kKnobEnd   = juce::MathConstants<float>::pi * 2.85f;
inline constexpr float kKneeStart = juce::MathConstants<float>::pi * 1.75f;
inline constexpr float kKneeEnd   = juce::MathConstants<float>::pi * 2.25f;

class ClipperLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider&) override;
};

// Live transfer-curve display: shows exactly what the clipper does to the signal
class CurveDisplay : public juce::Component, private juce::Timer
{
public:
    explicit CurveDisplay (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    std::atomic<float>* gainParam;
    std::atomic<float>* ceilParam;
    std::atomic<float>* kneeParam;
    float lastGain = -1.0f, lastCeil = -1.0f, lastKnee = -1.0f;
};

class ClipperEditor : public juce::AudioProcessorEditor
{
public:
    explicit ClipperEditor (ClipperProcessor&);
    ~ClipperEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void setupKnob (juce::Slider&, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>&,
                    const juce::String& paramId);

    ClipperProcessor& processor;
    ClipperLookAndFeel lnf;
    juce::Slider gainKnob, ceilKnob, kneeKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAtt, ceilAtt, kneeAtt;
    CurveDisplay curve;

    juce::Rectangle<int> gainArea, ceilArea, kneeArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClipperEditor)
};
