#include "PluginEditor.h"

static const juce::Colour inkColour { 0xff2a1608 };

void ClipperLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                           float pos, float startAngle, float endAngle,
                                           juce::Slider& s)
{
    const bool isKnee = (bool) s.getProperties().getWithDefault ("knee", false);

    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    auto pt = [&] (float a, float rad) {
        return juce::Point<float> (c.x + rad * std::sin (a), c.y - rad * std::cos (a));
    };

    // scale ticks
    const int numTicks = isKnee ? 3 : 11;
    g.setColour (inkColour);
    for (int i = 0; i < numTicks; ++i)
    {
        const float a = startAngle + (float) i * (endAngle - startAngle) / (float) (numTicks - 1);
        g.drawLine (juce::Line<float> (pt (a, r * 0.86f), pt (a, r)), 2.0f);
    }

    // soft shadow
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillEllipse (c.x - r * 0.74f + 2.0f, c.y - r * 0.74f + 4.0f, r * 1.48f, r * 1.48f);

    // dark skirt
    {
        const float sr = r * 0.74f;
        juce::ColourGradient grad (juce::Colour (0xff3a3a3a), c.x, c.y - sr,
                                   juce::Colour (0xff0b0b0b), c.x, c.y + sr, false);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - sr, c.y - sr, sr * 2.0f, sr * 2.0f);
    }

    // silver cap
    {
        const float cr = r * 0.62f;
        juce::ColourGradient grad (juce::Colour (0xfff7f7f7), c.x - cr * 0.4f, c.y - cr * 0.5f,
                                   juce::Colour (0xff7a7a7a), c.x + cr, c.y + cr, true);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.2f);

        // pointer
        g.setColour (inkColour);
        g.drawLine (juce::Line<float> (pt (angle, cr * 0.30f), pt (angle, cr * 0.92f)), 3.0f);
    }
}

ClipperEditor::ClipperEditor (ClipperProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    setupKnob (gainKnob, gainAtt, "gain");
    setupKnob (ceilKnob, ceilAtt, "ceiling");
    setupKnob (kneeKnob, kneeAtt, "knee");

    gainKnob.setRotaryParameters (juce::MathConstants<float>::pi * 1.15f,
                                  juce::MathConstants<float>::pi * 2.85f, true);
    ceilKnob.setRotaryParameters (juce::MathConstants<float>::pi * 1.15f,
                                  juce::MathConstants<float>::pi * 2.85f, true);
    kneeKnob.setRotaryParameters (juce::MathConstants<float>::pi * 1.75f,
                                  juce::MathConstants<float>::pi * 2.25f, true);
    kneeKnob.getProperties().set ("knee", true);

    setSize (640, 240);
}

ClipperEditor::~ClipperEditor()
{
    setLookAndFeel (nullptr);
}

void ClipperEditor::setupKnob (juce::Slider& s,
                               std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                               const juce::String& paramId)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (s);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramId, s);
}

void ClipperEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // orange panel
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff09a3e), 0.0f, 0.0f,
                                             juce::Colour (0xffd8691a), 0.0f, bounds.getHeight(), false));
    g.fillAll();

    // brushed-metal lines
    for (int yy = 0; yy < getHeight(); yy += 2)
    {
        g.setColour ((yy % 4 == 0 ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f));
        g.drawHorizontalLine (yy, 0.0f, (float) getWidth());
    }

    // dark rack edges
    g.setColour (juce::Colour (0xff121212));
    g.fillRect (0, 0, getWidth(), 8);
    g.fillRect (0, getHeight() - 8, getWidth(), 8);

    // screws
    auto screw = [&] (float cx, float cy)
    {
        g.setColour (juce::Colour (0xff8c8c8c));
        g.fillEllipse (cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (cx - 6.0f, cy - 6.0f, 12.0f, 12.0f, 1.0f);
        g.drawLine (cx - 3.5f, cy - 1.5f, cx + 3.5f, cy + 1.5f, 1.6f);
    };
    screw (18.0f, 26.0f);
    screw ((float) getWidth() - 18.0f, 26.0f);
    screw (18.0f, (float) getHeight() - 26.0f);
    screw ((float) getWidth() - 18.0f, (float) getHeight() - 26.0f);

    // labels
    g.setColour (inkColour);
    g.setFont (juce::FontOptions (14.0f).withStyle ("Bold"));
    g.drawText ("GAIN",    gainArea.withTop (gainArea.getBottom() - 4).withHeight (20),
                juce::Justification::centred);
    g.drawText ("CEILING", ceilArea.withTop (ceilArea.getBottom() - 4).withHeight (20),
                juce::Justification::centred);

    g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    auto kneeLabels = kneeArea.withTop (kneeArea.getY() - 24).withHeight (16);
    g.drawText ("SOFT", kneeLabels.removeFromLeft (kneeLabels.getWidth() / 3), juce::Justification::centred);
    g.drawText ("HARD", kneeLabels.removeFromRight (kneeLabels.getWidth() / 2), juce::Justification::centred);
    g.drawText ("MID",  kneeLabels, juce::Justification::centred);
    g.setFont (juce::FontOptions (14.0f).withStyle ("Bold"));
    g.drawText ("KNEE", kneeArea.withTop (kneeArea.getBottom() + 2).withHeight (20),
                juce::Justification::centred);

    // centre branding
    auto centre = juce::Rectangle<int> (330, 60, 150, 120);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f).withStyle ("Bold"));
    g.drawText ("BLANTO", centre.removeFromTop (30), juce::Justification::centred);
    g.setFont (juce::FontOptions (30.0f).withStyle ("Bold"));
    g.drawText ("CLIP", centre.removeFromTop (36), juce::Justification::centred);
    g.setColour (inkColour);
    g.setFont (juce::FontOptions (10.0f));
    g.drawFittedText ("Clean soft clipper. Push the gain, set the ceiling, pick your knee.",
                      centre.reduced (6, 4), juce::Justification::centredTop, 3);
}

void ClipperEditor::resized()
{
    gainArea = juce::Rectangle<int> (0, 0, 110, 110).withCentre ({ 105, 112 });
    ceilArea = juce::Rectangle<int> (0, 0, 110, 110).withCentre ({ 235, 112 });
    kneeArea = juce::Rectangle<int> (0, 0, 76, 76).withCentre ({ 555, 118 });

    gainKnob.setBounds (gainArea);
    ceilKnob.setBounds (ceilArea);
    kneeKnob.setBounds (kneeArea);
}
