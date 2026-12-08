#include "PluginEditor.h"

static const juce::Colour accent   { 0xff3fd6c4 };   // ceiling / teal
static const juce::Colour curveCol { 0xfff3ecd9 };
static const juce::Colour textMain { 0xffeeeae0 };
static const juce::Colour textDim  { 0xff8d8f96 };
static const juce::Colour ink      { 0xff2d2822 };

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
    const auto colour = s.findColour (juce::Slider::rotarySliderFillColourId);

    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    const float arcR = R * 0.90f;
    const float kr   = R * 0.64f;

    // ---- value ring
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xffc6bba2));
    g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (! isKnee)
    {
        if (angle - startAngle > 0.02f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
            g.setColour (colour);
            g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    else
    {
        for (int i = 0; i < 3; ++i)
        {
            const float a = startAngle + (float) i * 0.5f * (endAngle - startAngle);
            const auto p = polar (c, a, arcR);
            const bool active = std::abs (a - angle) < 0.01f;
            g.setColour (active ? colour : juce::Colour (0xffb3a88f));
            const float dr = active ? 4.0f : 3.0f;
            g.fillEllipse (p.x - dr, p.y - dr, dr * 2.0f, dr * 2.0f);
        }
    }

    // ---- soft shadow
    for (int i = 0; i < 5; ++i)
    {
        const float grow = (float) i * 1.5f;
        g.setColour (juce::Colour (0xff3a2f1c).withAlpha (0.07f));
        g.fillEllipse (c.x - kr - grow, c.y - kr - grow + 3.5f, (kr + grow) * 2.0f, (kr + grow) * 2.0f);
    }

    // ---- cream body: darker rim + lighter face
    g.setColour (juce::Colour (0xffcbc0a8));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);

    const float fr = kr * 0.91f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffbf6ea), c.x - fr * 0.5f, c.y - fr * 0.7f,
                                             juce::Colour (0xffe4dac3), c.x + fr * 0.7f, c.y + fr, false));
    g.fillEllipse (c.x - fr, c.y - fr, fr * 2.0f, fr * 2.0f);

    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    // ---- pointer
    juce::Path ptr;
    ptr.startNewSubPath (polar (c, angle, fr * 0.22f));
    ptr.lineTo (polar (c, angle, fr * 0.88f));
    g.setColour (ink);
    g.strokePath (ptr, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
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

    g.setColour (juce::Colour (0xff0b0c0f));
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
        g.setGradientFill (juce::ColourGradient (curveCol.withAlpha (0.20f), 0.0f, plot.getY(),
                                                 curveCol.withAlpha (0.0f),  0.0f, plot.getBottom(), false));
        g.fillPath (fill);

        g.setColour (curveCol.withAlpha (0.14f));
        g.strokePath (curvePath, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (curveCol);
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

    gainKnob.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffff7a4d));
    ceilKnob.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff3fd6c4));
    kneeKnob.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff9a8cff));

    for (auto* k : { &gainKnob, &ceilKnob, &kneeKnob })
        k->onValueChange = [this] { repaint(); };

    addAndMakeVisible (curve);
    setSize (780, 340);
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
    const float topH = 38.0f, footH = 28.0f, stripTop = 190.0f;
    const float stripBottom = H - footH;
    const float colW = 160.0f;

    g.fillAll (juce::Colour (0xff0e0f12));

    const char* names[3]    = { "GAIN", "CEILING", "KNEE" };
    const char* captions[3] = { "DRIVE INTO THE CLIPPER", "MAXIMUM OUTPUT LEVEL", "SHAPE OF THE ROUND-OFF" };
    const juce::Colour bright[3] = { juce::Colour (0xffff7a4d), juce::Colour (0xff3fd6c4), juce::Colour (0xff9a8cff) };
    const juce::Colour deep[3]   = { juce::Colour (0xff8a2b17), juce::Colour (0xff0f6b62), juce::Colour (0xff4a3a9a) };

    const char* kneeNames[3] = { "SOFT", "MID", "HARD" };
    const juce::String readouts[3] = {
        juce::String (gainKnob.getValue(), 1) + " dB",
        juce::String (ceilKnob.getValue(), 1) + " dB",
        kneeNames[juce::jlimit (0, 2, (int) std::round (kneeKnob.getValue()))]
    };

    // ---- the three module columns
    for (int i = 0; i < 3; ++i)
    {
        const float x0 = (float) i * colW;
        const float cx = x0 + colW * 0.5f;
        const juce::Rectangle<float> col (x0, topH, colW, stripTop - topH);

        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (col.toNearestInt());

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1b20), 0.0f, topH,
                                                 juce::Colour (0xff0f1013), 0.0f, stripTop, false));
        g.fillRect (col);

        g.setGradientFill (juce::ColourGradient (deep[i].withAlpha (0.0f),  0.0f, topH + 30.0f,
                                                 deep[i].withAlpha (0.78f), 0.0f, stripTop, false));
        g.fillRect (col);

        g.setGradientFill (juce::ColourGradient (bright[i].withAlpha (0.34f), cx, stripTop,
                                                 bright[i].withAlpha (0.0f),  cx + 120.0f, stripTop, true));
        g.fillRect (col);

        // outline icon
        const float cy = 82.0f;
        g.setColour (bright[i]);
        const juce::PathStrokeType st (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path icon, glyph;
        if (i == 0)
        {
            icon.addEllipse (cx - 21.0f, cy - 21.0f, 42.0f, 42.0f);
            glyph.startNewSubPath (cx - 9.0f, cy + 6.0f);
            glyph.lineTo (cx, cy - 8.0f);
            glyph.lineTo (cx + 9.0f, cy + 6.0f);
        }
        else if (i == 1)
        {
            icon.addRoundedRectangle (cx - 21.0f, cy - 21.0f, 42.0f, 42.0f, 10.0f);
            glyph.startNewSubPath (cx - 12.0f, cy + 8.0f);
            glyph.lineTo (cx - 5.0f, cy - 8.0f);
            glyph.lineTo (cx + 5.0f, cy - 8.0f);
            glyph.lineTo (cx + 12.0f, cy + 8.0f);
        }
        else
        {
            icon.startNewSubPath (cx, cy - 24.0f);
            icon.lineTo (cx + 24.0f, cy);
            icon.lineTo (cx, cy + 24.0f);
            icon.lineTo (cx - 24.0f, cy);
            icon.closeSubPath();
            glyph.startNewSubPath (cx - 11.0f, cy + 10.0f);
            glyph.lineTo (cx - 2.0f, cy + 1.0f);
            glyph.quadraticTo (cx + 3.0f, cy - 4.0f, cx + 11.0f, cy - 4.0f);
        }
        g.strokePath (icon.createPathWithRoundedCorners (4.0f), st);
        g.strokePath (glyph, st);

        // readout + caption
        g.setColour (textMain);
        g.setFont (juce::FontOptions (22.0f).withStyle ("Bold"));
        label (g, readouts[i], { cx, 132.0f }, colW - 10.0f, 28.0f);
        g.setColour (textDim);
        g.setFont (juce::FontOptions (8.5f).withStyle ("Bold"));
        label (g, captions[i], { cx, 160.0f }, colW - 8.0f, 12.0f);
    }

    // separators over the dark part
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    for (int i = 1; i <= 3; ++i)
        g.fillRect ((float) i * colW - 1.0f, topH, 1.0f, stripTop - topH);

    // ---- cream strip (knob row), with a little paper grain
    {
        const juce::Rectangle<float> strip (0.0f, stripTop, 3.0f * colW, stripBottom - stripTop);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffefe8d7), 0.0f, stripTop,
                                                 juce::Colour (0xffdcd2bb), 0.0f, stripBottom, false));
        g.fillRect (strip);

        juce::Random rnd (1234);
        for (int n = 0; n < 1600; ++n)
        {
            const float px = rnd.nextFloat() * strip.getWidth();
            const float py = stripTop + rnd.nextFloat() * strip.getHeight();
            g.setColour ((n % 2 ? juce::Colours::black : juce::Colours::white).withAlpha (n % 2 ? 0.035f : 0.12f));
            g.fillRect (px, py, 1.0f, 1.0f);
        }

        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.38f), 0.0f, stripTop,
                                                 juce::Colours::transparentBlack, 0.0f, stripTop + 9.0f, false));
        g.fillRect (0.0f, stripTop, strip.getWidth(), 9.0f);

        for (int i = 1; i <= 3; ++i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.16f));
            g.fillRect ((float) i * colW - 1.0f, stripTop, 1.0f, strip.getHeight());
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.fillRect ((float) i * colW, stripTop, 1.0f, strip.getHeight());
        }

        g.setColour (ink);
        g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
        for (int i = 0; i < 3; ++i)
            label (g, names[i], { (float) i * colW + colW * 0.5f, stripBottom - 13.0f }, 100.0f, 14.0f);
    }

    // ---- display column
    {
        const juce::Rectangle<float> col (3.0f * colW, topH, W - 3.0f * colW, stripBottom - topH);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1e24), 0.0f, topH,
                                                 juce::Colour (0xff101115), 0.0f, stripBottom, false));
        g.fillRect (col);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRect (3.0f * colW - 1.0f, topH, 1.0f, stripBottom - topH);
    }

    // ---- top bar (cream)
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff1ebdb), 0.0f, 0.0f,
                                             juce::Colour (0xffddd4bd), 0.0f, topH, false));
    g.fillRect (0.0f, 0.0f, W, topH);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (0.0f, topH - 1.0f, W, 1.0f);

    {
        const juce::Rectangle<float> mark (16.0f, 9.0f, 20.0f, 20.0f);
        g.setColour (ink);
        g.fillRoundedRectangle (mark, 5.0f);
        juce::Path wave;
        wave.startNewSubPath (mark.getX() + 4.0f,  mark.getBottom() - 6.0f);
        wave.lineTo (mark.getX() + 7.5f,  mark.getY() + 6.0f);
        wave.lineTo (mark.getRight() - 7.5f, mark.getY() + 6.0f);
        wave.lineTo (mark.getRight() - 4.0f, mark.getBottom() - 6.0f);
        g.setColour (juce::Colour (0xffefe8d7));
        g.strokePath (wave, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (ink);
    g.setFont (juce::FontOptions (17.0f).withStyle ("Bold"));
    g.drawText ("BLANTO", juce::Rectangle<float> (46.0f, 8.0f, 90.0f, 22.0f), juce::Justification::centredLeft, false);
    g.setFont (juce::FontOptions (17.0f).withStyle ("Regular"));
    g.drawText ("CLIP", juce::Rectangle<float> (118.0f, 8.0f, 60.0f, 22.0f), juce::Justification::centredLeft, false);
    g.setColour (ink.withAlpha (0.65f));
    g.setFont (juce::FontOptions (9.5f).withStyle ("Bold"));
    g.drawText ("SOFT CLIPPER  |  BY BLANTO AUDIO", juce::Rectangle<float> (W - 260.0f, 8.0f, 244.0f, 22.0f),
                juce::Justification::centredRight, false);

    // ---- footer
    g.setColour (juce::Colour (0xff0a0b0d));
    g.fillRect (0.0f, H - footH, W, footH);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (0.0f, H - footH, W, 1.0f);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (8.5f).withStyle ("Bold"));
    g.drawText ("BLANTO AUDIO", juce::Rectangle<float> (18.0f, H - footH, 160.0f, footH),
                juce::Justification::centredLeft, false);
    g.drawText ("4X OVERSAMPLED  |  VST3", juce::Rectangle<float> (W - 220.0f, H - footH, 202.0f, footH),
                juce::Justification::centredRight, false);
}

void ClipperEditor::resized()
{
    const float colW = 160.0f;
    auto area = [&] (int i, int size) {
        return juce::Rectangle<int> (0, 0, size, size).withCentre ({ (int) (colW * (float) i + colW * 0.5f), 240 });
    };
    gainArea = area (0, 104);
    ceilArea = area (1, 104);
    kneeArea = area (2, 104);

    gainKnob.setBounds (gainArea);
    ceilKnob.setBounds (ceilArea);
    kneeKnob.setBounds (kneeArea);
    curve.setBounds (juce::Rectangle<int> (494, 52, 272, 248));
}
