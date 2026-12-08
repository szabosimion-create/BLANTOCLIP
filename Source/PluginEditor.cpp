#include "PluginEditor.h"

static const juce::Colour inkColour { 0xff24130a };

static juce::Point<float> polar (juce::Point<float> c, float angle, float radius)
{
    return { c.x + radius * std::sin (angle), c.y - radius * std::cos (angle) };
}

// Text centred on a point. Never uses "..." truncation.
static void label (juce::Graphics& g, const juce::String& text, juce::Point<float> centre,
                   float w = 40.0f, float h = 14.0f)
{
    g.drawText (text, juce::Rectangle<float> (w, h).withCentre (centre),
                juce::Justification::centred, false);
}

//==============================================================================
void ClipperLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                           float pos, float startAngle, float endAngle,
                                           juce::Slider& s)
{
    const bool isKnee = (bool) s.getProperties().getWithDefault ("knee", false);

    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // ---- scale ticks
    const int numTicks = isKnee ? 3 : 9;
    for (int i = 0; i < numTicks; ++i)
    {
        const float a = startAngle + (float) i * (endAngle - startAngle) / (float) (numTicks - 1);
        const bool major = isKnee || (i % 2 == 0);
        g.setColour (inkColour.withAlpha (major ? 0.95f : 0.6f));
        g.drawLine (juce::Line<float> (polar (c, a, R * (major ? 0.78f : 0.82f)),
                                       polar (c, a, R * 0.92f)),
                    major ? 2.0f : 1.4f);
    }

    const float sr = R * 0.66f;     // knob radius
    const float cr = sr * 0.84f;    // top cap radius

    // ---- soft drop shadow
    for (int i = 0; i < 4; ++i)
    {
        const float grow = (float) i * 2.0f;
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.fillEllipse (c.x - sr - grow, c.y - sr - grow + 4.0f, (sr + grow) * 2.0f, (sr + grow) * 2.0f);
    }

    // ---- knurled skirt
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b4b4d), c.x, c.y - sr,
                                             juce::Colour (0xff0c0c0d), c.x, c.y + sr, false));
    g.fillEllipse (c.x - sr, c.y - sr, sr * 2.0f, sr * 2.0f);

    const int ridges = 54;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / (float) ridges;
        g.setColour (juce::Colours::white.withAlpha (0.13f));
        g.drawLine (juce::Line<float> (polar (c, a, sr * 0.90f), polar (c, a, sr * 0.995f)), 1.1f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawEllipse (c.x - sr, c.y - sr, sr * 2.0f, sr * 2.0f, 1.0f);

    // ---- brushed aluminium cap
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f4f4), c.x - cr * 0.55f, c.y - cr * 0.65f,
                                             juce::Colour (0xff8b8b8e), c.x + cr * 0.9f,  c.y + cr * 0.95f, true));
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);

    for (int i = 1; i <= 7; ++i)
    {
        const float rr = cr * (float) i / 7.5f;
        g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.05f));
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 1.0f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawEllipse (c.x - cr + 1.0f, c.y - cr + 1.0f, cr * 2.0f - 2.0f, cr * 2.0f - 2.0f, 0.8f);

    // ---- indicator line
    juce::Path ind;
    ind.startNewSubPath (polar (c, angle, cr * 0.42f));
    ind.lineTo (polar (c, angle, cr * 0.93f));
    g.setColour (juce::Colour (0xff1b1b1d));
    g.strokePath (ind, juce::PathStrokeType (isKnee ? 2.4f : 3.0f,
                                             juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}

//==============================================================================
ClipperEditor::ClipperEditor (ClipperProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    setupKnob (gainKnob, gainAtt, "gain");
    setupKnob (ceilKnob, ceilAtt, "ceiling");
    setupKnob (kneeKnob, kneeAtt, "knee");

    gainKnob.setRotaryParameters (kKnobStart, kKnobEnd, true);
    ceilKnob.setRotaryParameters (kKnobStart, kKnobEnd, true);
    kneeKnob.setRotaryParameters (kKneeStart, kKneeEnd, true);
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
    const float W = (float) getWidth();
    const float H = (float) getHeight();

    // ---- panel
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff39c42), 0.0f, 0.0f,
                                             juce::Colour (0xffd8691a), 0.0f, H, false));
    g.fillAll();

    for (int yy = 0; yy < getHeight(); yy += 2)
    {
        g.setColour ((yy % 4 == 0 ? juce::Colours::white : juce::Colours::black).withAlpha (0.03f));
        g.drawHorizontalLine (yy, 0.0f, W);
    }

    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.22f), 0.0f, 8.0f,
                                             juce::Colours::transparentBlack, 0.0f, 56.0f, false));
    g.fillRect (0.0f, 8.0f, W, 48.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 0.0f, H - 64.0f,
                                             juce::Colours::black.withAlpha (0.20f), 0.0f, H - 8.0f, false));
    g.fillRect (0.0f, H - 64.0f, W, 56.0f);

    g.setColour (juce::Colour (0xff0f0f10));
    g.fillRect (0.0f, 0.0f, W, 8.0f);
    g.fillRect (0.0f, H - 8.0f, W, 8.0f);
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.drawHorizontalLine (8, 0.0f, W);

    // ---- screws
    auto screw = [&] (float cx, float cy)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd0d0d0), cx - 2.0f, cy - 3.0f,
                                                 juce::Colour (0xff6e6e70), cx + 4.0f, cy + 5.0f, true));
        g.fillEllipse (cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (cx - 6.0f, cy - 6.0f, 12.0f, 12.0f, 1.0f);
        g.drawLine (cx - 3.6f, cy - 1.8f, cx + 3.6f, cy + 1.8f, 1.7f);
    };
    screw (20.0f, 28.0f);      screw (W - 20.0f, 28.0f);
    screw (20.0f, H - 28.0f);  screw (W - 20.0f, H - 28.0f);

    // ---- scale numbers
    g.setColour (inkColour.withAlpha (0.9f));
    g.setFont (juce::FontOptions (10.5f).withStyle ("Bold"));

    const char* gainNums[5] = { "0", "6", "12", "18", "24" };
    const char* ceilNums[5] = { "-12", "-9", "-6", "-3", "0" };
    const auto gc = gainArea.toFloat().getCentre();
    const auto cc = ceilArea.toFloat().getCentre();
    const float kr = (float) gainArea.getWidth() * 0.5f;
    for (int k = 0; k < 5; ++k)
    {
        const float a = kKnobStart + (float) k * 0.25f * (kKnobEnd - kKnobStart);
        label (g, gainNums[k], polar (gc, a, kr * 1.08f), 30.0f, 12.0f);
        label (g, ceilNums[k], polar (cc, a, kr * 1.08f), 30.0f, 12.0f);
    }

    // ---- knee labels
    const auto kc = kneeArea.toFloat().getCentre();
    const float kneeR = (float) kneeArea.getWidth() * 0.5f;
    const char* kneeNames[3] = { "SOFT", "MID", "HARD" };
    for (int k = 0; k < 3; ++k)
    {
        const float a = kKneeStart + (float) k * 0.5f * (kKneeEnd - kKneeStart);
        label (g, kneeNames[k], polar (kc, a, kneeR * 1.32f), 40.0f, 12.0f);
    }

    // ---- control names
    g.setFont (juce::FontOptions (14.0f).withStyle ("Bold"));
    label (g, "GAIN",    { gc.x, gc.y + kr + 12.0f }, 90.0f, 18.0f);
    label (g, "CEILING", { cc.x, cc.y + kr + 12.0f }, 90.0f, 18.0f);
    label (g, "KNEE",    { kc.x, kc.y + kneeR + 22.0f }, 90.0f, 18.0f);

    // ---- centre branding
    const float cx = 400.0f;
    g.setColour (inkColour.withAlpha (0.9f));
    g.setFont (juce::FontOptions (15.0f).withStyle ("Bold"));
    label (g, "BLANTO", { cx, 84.0f }, 160.0f, 20.0f);

    g.setFont (juce::FontOptions (40.0f).withStyle ("Bold"));
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    label (g, "CLIP", { cx + 1.5f, 120.5f }, 160.0f, 46.0f);
    g.setColour (juce::Colours::white);
    label (g, "CLIP", { cx, 119.0f }, 160.0f, 46.0f);

    g.setColour (inkColour.withAlpha (0.55f));
    g.drawHorizontalLine (150, cx - 62.0f, cx + 62.0f);
    g.setColour (inkColour.withAlpha (0.85f));
    g.setFont (juce::FontOptions (10.5f).withStyle ("Bold"));
    label (g, "SOFT CLIPPER", { cx, 163.0f }, 160.0f, 14.0f);
}

void ClipperEditor::resized()
{
    gainArea = juce::Rectangle<int> (0, 0, 120, 120).withCentre ({ 108, 108 });
    ceilArea = juce::Rectangle<int> (0, 0, 120, 120).withCentre ({ 248, 108 });
    kneeArea = juce::Rectangle<int> (0, 0, 84, 84).withCentre ({ 555, 118 });

    gainKnob.setBounds (gainArea);
    ceilKnob.setBounds (ceilArea);
    kneeKnob.setBounds (kneeArea);
}
