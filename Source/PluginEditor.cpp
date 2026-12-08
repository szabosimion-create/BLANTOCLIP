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

    // ---- scale: thin tick lines
    const int numTicks = isKnee ? 3 : 13;
    for (int i = 0; i < numTicks; ++i)
    {
        const float a = startAngle + (float) i * (endAngle - startAngle) / (float) (numTicks - 1);
        const bool major = isKnee || i == 0 || i == numTicks - 1 || i == (numTicks - 1) / 2;
        g.setColour (inkColour.withAlpha (major ? 0.95f : 0.7f));
        g.drawLine (juce::Line<float> (polar (c, a, R * (major ? 0.82f : 0.85f)),
                                       polar (c, a, R * 0.96f)),
                    major ? 1.8f : 1.2f);
    }

    const float kr = R * 0.70f;    // black skirt radius
    const float cr = kr * 0.60f;   // spun-metal cap radius

    // ---- shadow
    for (int i = 0; i < 5; ++i)
    {
        const float grow = (float) i * 1.6f;
        g.setColour (juce::Colours::black.withAlpha (0.08f));
        g.fillEllipse (c.x - kr - grow, c.y - kr - grow + 3.5f, (kr + grow) * 2.0f, (kr + grow) * 2.0f);
    }

    // ---- black skirt with bevelled edge
    g.setColour (juce::Colour (0xff060607));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3f3f42), c.x - kr * 0.7f, c.y - kr * 0.8f,
                                             juce::Colour (0xff0a0a0b), c.x + kr * 0.7f, c.y + kr * 0.8f, false));
    g.drawEllipse (c.x - kr + 0.8f, c.y - kr + 0.8f, kr * 2.0f - 1.6f, kr * 2.0f - 1.6f, 1.6f);

    // stepped shoulder
    const float sh = kr * 0.88f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1d1f), c.x, c.y - sh,
                                             juce::Colour (0xff0b0b0c), c.x, c.y + sh, false));
    g.fillEllipse (c.x - sh, c.y - sh, sh * 2.0f, sh * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (c.x - sh, c.y - sh, sh * 2.0f, sh * 2.0f, 0.9f);

    // dark recess around the cap
    const float rr = cr * 1.16f;
    g.setColour (juce::Colour (0xff040405));
    g.fillEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f);

    // ---- spun aluminium cap (four-lobe highlight, like turned metal)
    {
        juce::Path clip;
        clip.addEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (clip);

        const int segs = 144;
        const float step = juce::MathConstants<float>::twoPi / (float) segs;
        for (int i = 0; i < segs; ++i)
        {
            const float a0 = (float) i * step;
            const float a1 = a0 + step * 1.15f;
            const float a  = a0 + step * 0.5f;
            float v = 0.52f + 0.30f * std::cos (2.0f * (a - 0.55f)) + 0.10f * std::cos (4.0f * (a - 0.2f));
            v = juce::jlimit (0.18f, 0.97f, v);
            g.setColour (juce::Colour::fromFloatRGBA (v, v, v * 1.01f, 1.0f));
            juce::Path wedge;
            wedge.addPieSegment (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, a0, a1, 0.0f);
            g.fillPath (wedge);
        }

        // fine turned-metal rings
        for (int i = 1; i <= 9; ++i)
        {
            const float r2 = cr * (float) i / 9.5f;
            g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.05f));
            g.drawEllipse (c.x - r2, c.y - r2, r2 * 2.0f, r2 * 2.0f, 0.8f);
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawEllipse (c.x - cr + 1.0f, c.y - cr + 1.0f, cr * 2.0f - 2.0f, cr * 2.0f - 2.0f, 0.7f);

    // ---- white indicator on the skirt (runs from the cap out to the edge)
    {
        const float inner = rr + 0.5f;
        const float outer = kr * 0.97f;
        const float width = isKnee ? 2.6f : 3.4f;
        juce::Path bar;
        bar.addRectangle (-width * 0.5f, -outer, width, outer - inner);
        g.setColour (juce::Colour (0xfff6f4ee));
        g.fillPath (bar, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }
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
