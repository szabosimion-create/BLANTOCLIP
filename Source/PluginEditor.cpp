#include "PluginEditor.h"

static const juce::Colour bgColour     { 0xff16181c };
static const juce::Colour panelColour  { 0xff1e2126 };
static const juce::Colour trackColour  { 0xff2c3036 };
static const juce::Colour accentColour { 0xff4fd1c5 };
static const juce::Colour textColour   { 0xffd5d9de };

void ClipperLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                           float pos, float startAngle, float endAngle,
                                           juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float arcR = radius - 3.0f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (trackColour);
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
    g.setColour (accentColour);
    g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = radius * 0.68f;
    g.setColour (panelColour.brighter (0.08f));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -bodyR + 4.0f, 3.0f, bodyR * 0.45f, 1.5f);
    g.setColour (textColour);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

ClipperEditor::ClipperEditor (ClipperProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    addKnob (drive,   "drive",   "DRIVE");
    addKnob (ceiling, "ceiling", "CEILING");
    addKnob (mix,     "mix",     "MIX");
    setSize (360, 250);
}

ClipperEditor::~ClipperEditor()
{
    setLookAndFeel (nullptr);
}

void ClipperEditor::addKnob (Knob& k, const juce::String& paramId, const juce::String& name)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                  juce::MathConstants<float>::pi * 2.8f, true);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    k.slider.setColour (juce::Slider::textBoxTextColourId, textColour);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setDoubleClickReturnValue (true, processor.apvts.getParameter (paramId)->getDefaultValue()
                                                 * (processor.apvts.getParameterRange (paramId).end
                                                    - processor.apvts.getParameterRange (paramId).start)
                                                 + processor.apvts.getParameterRange (paramId).start);
    addAndMakeVisible (k.slider);

    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, textColour.withAlpha (0.7f));
    k.label.setFont (juce::FontOptions (12.0f));
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramId, k.slider);
}

void ClipperEditor::paint (juce::Graphics& g)
{
    g.fillAll (bgColour);
    g.setColour (accentColour);
    g.setFont (juce::FontOptions (16.0f).withStyle ("Bold"));
    g.drawText ("BLANTO CLIP", getLocalBounds().removeFromTop (44).reduced (16, 0),
                juce::Justification::centredLeft);
}

void ClipperEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (44);
    area.reduce (12, 6);
    const int w = area.getWidth() / 3;

    for (Knob* k : { &drive, &ceiling, &mix })
    {
        auto col = area.removeFromLeft (w);
        k->label.setBounds (col.removeFromTop (20));
        k->slider.setBounds (col);
    }
}
