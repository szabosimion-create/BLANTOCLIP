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
    void setupKnob (juce::Slider&, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>&,
                    const juce::String& paramId);

    ClipperProcessor& processor;
    ClipperLookAndFeel lnf;
    juce::Slider gainKnob, ceilKnob, kneeKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAtt, ceilAtt, kneeAtt;

    juce::Rectangle<int> gainArea, ceilArea, kneeArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClipperEditor)
};
