#include "PluginEditor.h"

static const juce::Colour accent    { 0xff35d0c0 };
static const juce::Colour textMain  { 0xffe8ecf0 };
static const juce::Colour textDim   { 0xff8b95a1 };
static const juce::Colour tickCol   { 0xffa6afb9 };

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
        g.setColour (tickCol.withAlpha (major ? 0.95f : 0.7f));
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
CurveDisplay::CurveDisplay (juce::AudioProcessorValueTreeState& apvts)
{
    gainParam = apvts.getRawParameterValue ("gain");
    ceilParam = apvts.getRawParameterValue ("ceiling");
    kneeParam = apvts.getRawParameterValue ("knee");
    startTimerHz (30);
}

void CurveDisplay::timerCallback()
{
    const float gv = gainParam->load(), cv = ceilParam->load(), kv = kneeParam->load();
    if (gv != lastGain || cv != lastCeil || kv != lastKnee)
    {
        lastGain = gv; lastCeil = cv; lastKnee = kv;
        repaint();
    }
}

void CurveDisplay::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    g.setColour (juce::Colour (0xff0c0e11));
    g.fillRoundedRectangle (b, 7.0f);
    g.setColour (juce::Colour (0xff2b323a));
    g.drawRoundedRectangle (b.reduced (0.5f), 7.0f, 1.0f);

    const float gainDb  = gainParam->load();
    const float ceilDb  = ceilParam->load();
    const int   kneeIdx = juce::jlimit (0, 2, (int) std::round (kneeParam->load()));
    const float gainLin = juce::Decibels::decibelsToGain (gainDb);
    const float ceilLin = juce::Decibels::decibelsToGain (ceilDb);
    const float kneeFrac = kKneeFractions[kneeIdx];

    auto plot = b.reduced (16.0f, 26.0f);
    constexpr float xMin = -30.0f, xMax = 6.0f, yMin = -30.0f, yMax = 6.0f;
    auto mapX = [&] (float db) { return plot.getX() + (db - xMin) / (xMax - xMin) * plot.getWidth(); };
    auto mapY = [&] (float db) { return plot.getBottom() - (db - yMin) / (yMax - yMin) * plot.getHeight(); };

    // captions
    g.setFont (juce::FontOptions (8.5f).withStyle ("Bold"));
    g.setColour (textDim);
    g.drawText ("TRANSFER CURVE", juce::Rectangle<float> (b.getX() + 14.0f, b.getY() + 7.0f, 120.0f, 12.0f),
                juce::Justification::centredLeft, false);
    g.setColour (accent);
    g.drawText (juce::String (ceilDb, 1) + " dB CEILING",
                juce::Rectangle<float> (b.getRight() - 134.0f, b.getY() + 7.0f, 120.0f, 12.0f),
                juce::Justification::centredRight, false);

    // axis numbers
    g.setColour (textDim.withAlpha (0.8f));
    g.setFont (juce::FontOptions (8.0f));
    for (int db : { -24, -12, 0 })
        label (g, juce::String (db), { mapX ((float) db), plot.getBottom() + 10.0f }, 26.0f, 10.0f);
    g.drawText ("IN dB", juce::Rectangle<float> (b.getRight() - 54.0f, b.getBottom() - 16.0f, 40.0f, 10.0f),
                juce::Justification::centredRight, false);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (plot.expanded (1.0f).toNearestInt());

        // grid
        for (int db = -30; db <= 6; db += 6)
        {
            const float a = (db == 0) ? 0.18f : 0.06f;
            g.setColour (juce::Colours::white.withAlpha (a));
            g.drawVerticalLine   ((int) mapX ((float) db), plot.getY(), plot.getBottom());
            g.drawHorizontalLine ((int) mapY ((float) db), plot.getX(), plot.getRight());
        }

        auto dashed = [&] (juce::Point<float> p1, juce::Point<float> p2, juce::Colour col)
        {
            juce::Path line, out;
            line.startNewSubPath (p1);
            line.lineTo (p2);
            const float dashes[] = { 4.0f, 3.5f };
            juce::PathStrokeType (1.1f).createDashedStroke (out, line, dashes, 2);
            g.setColour (col);
            g.fillPath (out);
        };

        // 1:1 reference line and ceiling line
        dashed ({ mapX (xMin), mapY (xMin) }, { mapX (yMax), mapY (yMax) }, juce::Colours::white.withAlpha (0.25f));
        dashed ({ plot.getX(), mapY (ceilDb) }, { plot.getRight(), mapY (ceilDb) }, accent.withAlpha (0.45f));

        // the curve
        juce::Path curvePath;
        const int N = 260;
        for (int i = 0; i <= N; ++i)
        {
            const float inDb = xMin + (xMax - xMin) * (float) i / (float) N;
            const float x = juce::Decibels::decibelsToGain (inDb) * gainLin;
            const float y = clipSample (x, ceilLin, kneeFrac);
            const float outDb = juce::jmax (yMin - 3.0f, 20.0f * std::log10 (juce::jmax (y, 1.0e-6f)));
            const juce::Point<float> p (mapX (inDb), mapY (outDb));
            if (i == 0) curvePath.startNewSubPath (p); else curvePath.lineTo (p);
        }

        juce::Path fill (curvePath);
        fill.lineTo (plot.getRight(), plot.getBottom() + 4.0f);
        fill.lineTo (plot.getX(),     plot.getBottom() + 4.0f);
        fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.20f), 0.0f, plot.getY(),
                                                 accent.withAlpha (0.0f),  0.0f, plot.getBottom(), false));
        g.fillPath (fill);

        g.setColour (accent.withAlpha (0.14f));
        g.strokePath (curvePath, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (curvePath, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

//==============================================================================
ClipperEditor::ClipperEditor (ClipperProcessor& p)
    : AudioProcessorEditor (&p), processor (p), curve (p.apvts)
{
    setLookAndFeel (&lnf);

    setupKnob (gainKnob, gainAtt, "gain");
    setupKnob (ceilKnob, ceilAtt, "ceiling");
    setupKnob (kneeKnob, kneeAtt, "knee");

    gainKnob.setRotaryParameters (kKnobStart, kKnobEnd, true);
    ceilKnob.setRotaryParameters (kKnobStart, kKnobEnd, true);
    kneeKnob.setRotaryParameters (kKneeStart, kKneeEnd, true);
    kneeKnob.getProperties().set ("knee", true);

    addAndMakeVisible (curve);
    setSize (740, 260);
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
    const float headerH = 38.0f, footerH = 26.0f;

    // ---- graphite panel
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff292e35), 0.0f, 0.0f,
                                             juce::Colour (0xff171a1f), 0.0f, H, false));
    g.fillAll();

    // subtle fine texture
    for (int yy = 0; yy < getHeight(); yy += 3)
    {
        g.setColour (juce::Colours::white.withAlpha (0.012f));
        g.drawHorizontalLine (yy, 0.0f, W);
    }

    // ---- header
    g.setColour (juce::Colour (0xff111418));
    g.fillRect (0.0f, 0.0f, W, headerH);
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.0f), 0.0f, 0.0f,
                                             accent.withAlpha (0.0f), W, 0.0f, false));
    {
        juce::ColourGradient line (accent.withAlpha (0.0f), 0.0f, 0.0f, accent.withAlpha (0.0f), W, 0.0f, false);
        line.addColour (0.5, accent.withAlpha (0.85f));
        g.setGradientFill (line);
        g.fillRect (0.0f, headerH - 1.0f, W, 1.5f);
    }

    // logo mark: clipped wave in a rounded square
    {
        const juce::Rectangle<float> mark (20.0f, 10.0f, 20.0f, 18.0f);
        g.setColour (accent);
        g.drawRoundedRectangle (mark, 4.0f, 1.6f);
        juce::Path wave;
        wave.startNewSubPath (mark.getX() + 3.5f,  mark.getBottom() - 5.0f);
        wave.lineTo (mark.getX() + 7.0f,  mark.getY() + 5.0f);
        wave.lineTo (mark.getRight() - 7.0f, mark.getY() + 5.0f);
        wave.lineTo (mark.getRight() - 3.5f, mark.getBottom() - 5.0f);
        g.strokePath (wave, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setColour (textMain);
    g.setFont (juce::FontOptions (16.0f).withStyle ("Bold"));
    g.drawText ("BLANTO", juce::Rectangle<float> (50.0f, 9.0f, 80.0f, 20.0f), juce::Justification::centredLeft, false);
    g.setFont (juce::FontOptions (16.0f).withStyle ("Regular"));
    g.setColour (accent);
    g.drawText ("CLIP", juce::Rectangle<float> (118.0f, 9.0f, 60.0f, 20.0f), juce::Justification::centredLeft, false);

    g.setColour (textDim);
    g.setFont (juce::FontOptions (9.5f).withStyle ("Bold"));
    g.drawText ("SOFT CLIPPER", juce::Rectangle<float> (W - 160.0f, 9.0f, 140.0f, 20.0f),
                juce::Justification::centredRight, false);

    // ---- footer
    g.setColour (juce::Colour (0xff111418));
    g.fillRect (0.0f, H - footerH, W, footerH);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (0.0f, H - footerH, W, 1.0f);
    g.setColour (textDim.withAlpha (0.8f));
    g.setFont (juce::FontOptions (8.5f).withStyle ("Bold"));
    g.drawText ("BLANTO AUDIO", juce::Rectangle<float> (20.0f, H - footerH, 160.0f, footerH),
                juce::Justification::centredLeft, false);
    g.drawText ("4X OVERSAMPLED   |   VST3", juce::Rectangle<float> (W - 220.0f, H - footerH, 200.0f, footerH),
                juce::Justification::centredRight, false);

    // ---- scale numbers
    g.setColour (textDim);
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
    g.setColour (textMain);
    g.setFont (juce::FontOptions (10.0f).withStyle ("Bold"));
    label (g, "GAIN",    { gc.x, gc.y + kr + 14.0f }, 70.0f, 12.0f);
    label (g, "CEILING", { cc.x, cc.y + kr + 14.0f }, 70.0f, 12.0f);
    label (g, "KNEE",    { kc.x, kc.y + kneeR + 22.0f }, 70.0f, 12.0f);
}

void ClipperEditor::resized()
{
    gainArea = juce::Rectangle<int> (0, 0, 88, 88).withCentre ({ 100, 134 });
    ceilArea = juce::Rectangle<int> (0, 0, 88, 88).withCentre ({ 208, 134 });
    kneeArea = juce::Rectangle<int> (0, 0, 72, 72).withCentre ({ 650, 136 });

    gainKnob.setBounds (gainArea);
    ceilKnob.setBounds (ceilArea);
    kneeKnob.setBounds (kneeArea);
    curve.setBounds (juce::Rectangle<int> (282, 56, 300, 168));
}
