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

    // ---- scale: small dots
    const int numDots = isKnee ? 3 : 11;
    for (int i = 0; i < numDots; ++i)
    {
        const float a = startAngle + (float) i * (endAngle - startAngle) / (float) (numDots - 1);
        const bool end = (i == 0 || i == numDots - 1);
        const float dr = (isKnee || end) ? 1.9f : 1.3f;
        const auto p = polar (c, a, R * 0.90f);
        g.setColour (inkColour.withAlpha (end || isKnee ? 0.95f : 0.65f));
        g.fillEllipse (p.x - dr, p.y - dr, dr * 2.0f, dr * 2.0f);
    }

    const float kr = R * 0.68f;   // knob radius

    // ---- soft shadow
    for (int i = 0; i < 5; ++i)
    {
        const float grow = (float) i * 1.6f;
        g.setColour (juce::Colours::black.withAlpha (0.07f));
        g.fillEllipse (c.x - kr - grow, c.y - kr - grow + 3.5f, (kr + grow) * 2.0f, (kr + grow) * 2.0f);
    }

    // ---- matte black body
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3d), c.x - kr * 0.5f, c.y - kr * 0.7f,
                                             juce::Colour (0xff0e0e0f), c.x + kr * 0.8f, c.y + kr, true));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);

    // thin edge highlight
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawEllipse (c.x - kr + 0.5f, c.y - kr + 0.5f, kr * 2.0f - 1.0f, kr * 2.0f - 1.0f, 1.0f);

    // flat top face
    const float tr = kr * 0.84f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2c2f), c.x, c.y - tr,
                                             juce::Colour (0xff18181a), c.x, c.y + tr, false));
    g.fillEllipse (c.x - tr, c.y - tr, tr * 2.0f, tr * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - tr, c.y - tr, tr * 2.0f, tr * 2.0f, 1.0f);

    // ---- indicator line
    juce::Path ind;
    ind.startNewSubPath (polar (c, angle, tr * 0.34f));
    ind.lineTo (polar (c, angle, tr * 0.90f));
    g.setColour (juce::Colour (0xfff4f1ea));
    g.strokePath (ind, juce::PathStrokeType (isKnee ? 2.2f : 2.8f,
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

    setSize (720, 170);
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
    const float plateTop = 20.0f, plateBottom = H - 20.0f;
    const auto plate = juce::Rectangle<float> (0.0f, plateTop, W, plateBottom - plateTop);

    // ---- dark surround with warm glow
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0d0705), 0.0f, 0.0f,
                                             juce::Colour (0xff2a1409), 0.0f, H, false));
    g.fillAll();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe07a2a).withAlpha (0.28f), W * 0.5f, H * 0.5f,
                                             juce::Colours::transparentBlack, W * 0.5f - 360.0f, H * 0.5f, true));
    g.fillAll();

    // ---- plate shadow
    for (int i = 0; i < 5; ++i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.fillRect (plate.expanded (0.0f, (float) i * 1.5f).translated (0.0f, 3.0f));
    }

    // ---- copper-orange faceplate
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe28a3a), 0.0f, plateTop,
                                             juce::Colour (0xffb9561a), 0.0f, plateBottom, false));
    g.fillRect (plate);
    for (float yy = plateTop; yy < plateBottom; yy += 2.0f)
    {
        g.setColour ((((int) yy % 4 == 0) ? juce::Colours::white : juce::Colours::black).withAlpha (0.028f));
        g.drawHorizontalLine ((int) yy, 0.0f, W);
    }
    g.setColour (juce::Colours::white.withAlpha (0.40f));
    g.drawHorizontalLine ((int) plateTop, 0.0f, W);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawHorizontalLine ((int) plateBottom - 1, 0.0f, W);

    // ---- rack ears
    const float earW = 34.0f;
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRect (earW, plateTop, 1.0f, plate.getHeight());
    g.fillRect (W - earW, plateTop, 1.0f, plate.getHeight());
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.fillRect (earW + 1.0f, plateTop, 1.0f, plate.getHeight());
    g.fillRect (W - earW + 1.0f, plateTop, 1.0f, plate.getHeight());

    auto slot = [&] (float cx, float cy)
    {
        juce::Rectangle<float> r (14.0f, 8.0f);
        r = r.withCentre ({ cx, cy });
        g.setColour (juce::Colour (0xff0d0705));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawRoundedRectangle (r.expanded (0.5f), 4.0f, 0.8f);
    };
    for (float cx : { earW * 0.5f, W - earW * 0.5f })
    {
        slot (cx, plateTop + 22.0f);
        slot (cx, plateBottom - 22.0f);
    }

    // ---- scale numbers
    g.setColour (inkColour.withAlpha (0.9f));
    g.setFont (juce::FontOptions (8.5f).withStyle ("Bold"));

    const char* gainNums[5] = { "0", "6", "12", "18", "24" };
    const char* ceilNums[5] = { "-12", "-9", "-6", "-3", "0" };
    const auto gc = gainArea.toFloat().getCentre();
    const auto cc = ceilArea.toFloat().getCentre();
    const float kr = (float) gainArea.getWidth() * 0.5f;
    for (int k : { 0, 4 })
    {
        const float a = kKnobStart + (float) k * 0.25f * (kKnobEnd - kKnobStart);
        label (g, gainNums[k], polar (gc, a, kr * 1.08f), 26.0f, 10.0f);
        label (g, ceilNums[k], polar (cc, a, kr * 1.08f), 26.0f, 10.0f);
    }

    // ---- knee labels
    const auto kc = kneeArea.toFloat().getCentre();
    const float kneeR = (float) kneeArea.getWidth() * 0.5f;
    const char* kneeNames[3] = { "SOFT", "MID", "HARD" };
    g.setFont (juce::FontOptions (8.0f).withStyle ("Bold"));
    for (int k = 0; k < 3; ++k)
    {
        const float a = kKneeStart + (float) k * 0.5f * (kKneeEnd - kKneeStart);
        label (g, kneeNames[k], polar (kc, a, kneeR * 1.38f), 32.0f, 10.0f);
    }

    // ---- control names
    g.setFont (juce::FontOptions (9.5f).withStyle ("Bold"));
    label (g, "GAIN",    { gc.x, gc.y + kr + 9.0f }, 70.0f, 12.0f);
    label (g, "CEILING", { cc.x, cc.y + kr + 9.0f }, 70.0f, 12.0f);
    label (g, "KNEE",    { kc.x, kc.y + kneeR + 16.0f }, 70.0f, 12.0f);

    // ---- centre branding
    g.setColour (inkColour.withAlpha (0.92f));
    g.setFont (juce::FontOptions (15.0f).withStyle ("Bold"));
    label (g, "BLANTO AUDIO", { 372.0f, 74.0f }, 130.0f, 18.0f);
    g.setFont (juce::FontOptions (15.0f).withStyle ("Regular"));
    label (g, "CLIP", { 462.0f, 74.0f }, 60.0f, 18.0f);

    g.setColour (inkColour.withAlpha (0.8f));
    g.setFont (juce::FontOptions (8.0f));
    g.drawFittedText ("Clean soft clipper for peak control.\nPush the gain, set the ceiling, pick your knee.",
                      juce::Rectangle<int> (292, 88, 240, 24),
                      juce::Justification::centredLeft, 2);
}

void ClipperEditor::resized()
{
    gainArea = juce::Rectangle<int> (0, 0, 84, 84).withCentre ({ 122, 82 });
    ceilArea = juce::Rectangle<int> (0, 0, 84, 84).withCentre ({ 236, 82 });
    kneeArea = juce::Rectangle<int> (0, 0, 60, 60).withCentre ({ 620, 84 });

    gainKnob.setBounds (gainArea);
    ceilKnob.setBounds (ceilArea);
    kneeKnob.setBounds (kneeArea);
}
