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

private:
    // The knob body never changes, so it is drawn once and reused (only the pointer is live)
    static void renderKnob (juce::Graphics&, int w, int h, bool isKnee);
    juce::Image knobCache[2];
    float knobScale[2] { 0.0f, 0.0f };
    int knobW[2] { 0, 0 }, knobH[2] { 0, 0 };
};

// Segmented LED meter (1 or 2 bars). GainReduction fills from the top, Level from the bottom.
class MeterBar : public juce::Component
{
public:
    enum Kind { GainReduction, Level };
    MeterBar (Kind k, int numChannels) : kind (k), channels (numChannels) {}

    void setValue (int channel, float v);
    void paint (juce::Graphics&) override;

private:
    Kind kind;
    int channels;
    float value[2] { 0.0f, 0.0f };
};

class ClipperEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ClipperEditor (ClipperProcessor&);
    ~ClipperEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void paintStatic (juce::Graphics&);
    void setupKnob (juce::Slider&, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>&,
                    const juce::String& paramId);

    ClipperProcessor& processor;
    ClipperLookAndFeel lnf;
    juce::Slider gainKnob, ceilKnob, kneeKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAtt, ceilAtt, kneeAtt;

    MeterBar grMeter  { MeterBar::GainReduction, 1 };
    MeterBar outMeter { MeterBar::Level, 2 };

    juce::Image bgImage;      // the whole static faceplate, drawn once
    float bgScale = 0.0f;

    float grDisp = 0.0f, lDisp = -60.0f, rDisp = -60.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClipperEditor)
};
