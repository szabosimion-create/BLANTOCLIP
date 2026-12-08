#pragma once
#include "PluginProcessor.h"

class ClipperLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider&) override;
};

class ClipperEditor : public juce::AudioProcessorEditor
{
public:
    explicit ClipperEditor (ClipperProcessor&);
    ~ClipperEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addKnob (Knob&, const juce::String& paramId, const juce::String& name);

    ClipperProcessor& processor;
    ClipperLookAndFeel lnf;
    Knob drive, ceiling, mix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClipperEditor)
};
