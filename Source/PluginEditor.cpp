#include "PluginEditor.h"

static const juce::Colour ink     { 0xff2b1708 };
static const juce::Colour inkSoft { 0xff4a2a10 };

// ---- layout (all in window coordinates) ---------------------------------------
static constexpr int kW = 940, kH = 424, kFooterH = 28;
static constexpr int kPlateTop = 8, kPlateX = 8;
static constexpr int kEarW = 40;

static const juce::Point<float> kGainCentre { 285.0f, 200.0f };
static const juce::Point<float> kCeilCentre { 655.0f, 200.0f };
static const juce::Point<float> kKneeCentre { 470.0f, 218.0f };
static constexpr int kBigKnob = 200, kKneeKnob = 130;

static const juce::Rectangle<int> kGrBounds  { 108, 118, 36, 196 };
static const juce::Rectangle<int> kOutBounds { 760, 118, 56, 196 };
static const juce::Rectangle<int> kBypassBounds { 64, 34, 40, 62 };
static const juce::Point<float> kClipLamp { 470.0f, 56.0f };

static juce::Point<float> polar (juce::Point<float> c, float angle, float radius)
{
    return { c.x + radius * std::sin (angle), c.y - radius * std::cos (angle) };
}

// Text centred on a point. Never uses "..." truncation.
static void label (juce::Graphics& g, const juce::String& text, juce::Point<float> centre,
                   float w = 60.0f, float h = 14.0f)
{
    g.drawText (text, juce::Rectangle<float> (w, h).withCentre (centre),
                juce::Justification::centred, false);
}

// Glossy indicator lamp
static void drawLamp (juce::Graphics& g, juce::Point<float> c, float r, bool lit)
{
    if (lit)
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (juce::Colour (0xffff3a2a).withAlpha (0.08f));
            const float rr = r + 3.0f + (float) i * 3.0f;
            g.fillEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f);
        }
    }

    const float br = r + 3.0f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a3a1e), c.x, c.y - br,
                                             juce::Colour (0xff170d06), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);

    if (lit)
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff9a86), c.x - r * 0.3f, c.y - r * 0.4f,
                                                 juce::Colour (0xffd3130a), c.x + r, c.y + r, true));
    else
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7a2118), c.x - r * 0.3f, c.y - r * 0.4f,
                                                 juce::Colour (0xff2a0705), c.x + r, c.y + r, true));
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (lit ? 0.55f : 0.20f));
    g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.75f, r * 0.8f, r * 0.5f);
}

static void drawScrew (juce::Graphics& g, float cx, float cy)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (cx - 6.0f, cy - 5.0f, 12.0f, 12.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a3426), cx - 3.0f, cy - 4.0f,
                                             juce::Colour (0xff1a0f08), cx + 4.0f, cy + 5.0f, true));
    g.fillEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
    g.setColour (juce::Colour (0xffe08a3a).withAlpha (0.55f));
    g.drawEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f, 0.9f);
    g.setColour (juce::Colour (0xffd9a070).withAlpha (0.75f));
    g.drawLine (cx - 3.2f, cy - 1.6f, cx + 3.2f, cy + 1.6f, 1.5f);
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

    const float kr = R * 0.70f;   // body radius

    // ---- scale ticks
    const int numTicks = isKnee ? 3 : 41;
    for (int i = 0; i < numTicks; ++i)
    {
        const float a = startAngle + (float) i * (endAngle - startAngle) / (float) (numTicks - 1);
        const bool major = isKnee || (i % 5 == 0);
        g.setColour (ink.withAlpha (major ? 0.95f : 0.7f));
        g.drawLine (juce::Line<float> (polar (c, a, R * (major ? 0.80f : 0.83f)),
                                       polar (c, a, R * 0.94f)),
                    major ? 2.0f : 1.1f);
    }

    // ---- drop shadow
    for (int i = 0; i < 6; ++i)
    {
        const float grow = (float) i * 2.0f;
        g.setColour (juce::Colour (0xff4a1f00).withAlpha (0.08f));
        g.fillEllipse (c.x - kr - grow, c.y - kr - grow + 5.0f, (kr + grow) * 2.0f, (kr + grow) * 2.0f);
    }

    // ---- fluted grip body
    juce::Path body;
    const int steps = 360;
    for (int i = 0; i <= steps; ++i)
    {
        const float th = juce::MathConstants<float>::twoPi * (float) i / (float) steps;
        const float rad = kr * (1.0f + 0.020f * std::cos (28.0f * th));
        const auto p = polar (c, th, rad);
        if (i == 0) body.startNewSubPath (p); else body.lineTo (p);
    }
    body.closeSubPath();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3b40), c.x - kr * 0.5f, c.y - kr * 0.7f,
                                             juce::Colour (0xff050506), c.x + kr * 0.9f, c.y + kr, true));
    g.fillPath (body);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.30f), c.x - kr, c.y - kr,
                                             juce::Colours::white.withAlpha (0.0f),  c.x, c.y, false));
    g.strokePath (body, juce::PathStrokeType (1.4f));

    // ---- top face
    const float fr = kr * 0.80f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a2e), c.x - fr * 0.3f, c.y - fr * 0.6f,
                                             juce::Colour (0xff09090a), c.x + fr * 0.8f, c.y + fr, true));
    g.fillEllipse (c.x - fr, c.y - fr, fr * 2.0f, fr * 2.0f);

    // thin amber ring
    g.setColour (juce::Colour (0xffe08a2a).withAlpha (0.60f));
    g.drawEllipse (c.x - fr * 0.94f, c.y - fr * 0.94f, fr * 1.88f, fr * 1.88f, isKnee ? 1.0f : 1.3f);

    // soft sheen
    {
        juce::Graphics::ScopedSaveState save (g);
        juce::Path clip;
        clip.addEllipse (c.x - fr, c.y - fr, fr * 2.0f, fr * 2.0f);
        g.reduceClipRegion (clip);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.13f), c.x - fr * 0.5f, c.y - fr * 0.7f,
                                                 juce::Colours::white.withAlpha (0.0f),  c.x + fr * 0.2f, c.y + fr * 0.1f, true));
        g.fillEllipse (c.x - fr, c.y - fr, fr * 2.0f, fr * 2.0f);
    }

    // ---- white indicator
    juce::Path bar;
    const float w1 = isKnee ? 3.4f : 5.0f;
    bar.addRoundedRectangle (-w1 * 0.5f, -fr * 0.93f, w1, fr * 0.32f, w1 * 0.4f);
    g.setColour (juce::Colour (0xfffaf6ee));
    g.fillPath (bar, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

//==============================================================================
void MeterBar::setValue (int ch, float v)
{
    if (ch < 0 || ch > 1 || std::abs (value[ch] - v) < 0.01f)
        return;
    value[ch] = v;
    repaint();
}

void MeterBar::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawRoundedRectangle (b.translated (0.0f, 1.0f).reduced (0.5f), 6.0f, 1.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff050505), 0.0f, 0.0f,
                                             juce::Colour (0xff131110), 0.0f, b.getHeight(), false));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.2f);

    const auto inner = b.reduced (6.0f, 8.0f);
    constexpr int N = 28;
    const float segH = inner.getHeight() / (float) N;
    const float gapX = 4.0f;
    const float barW = (inner.getWidth() - gapX * (float) (channels - 1)) / (float) channels;

    for (int ch = 0; ch < channels; ++ch)
    {
        const float bx = inner.getX() + (float) ch * (barW + gapX);
        int lit;
        if (kind == GainReduction)
            lit = juce::jlimit (0, N, (int) std::ceil (value[ch] / 12.0f * (float) N - 0.001f));
        else
            lit = juce::jlimit (0, N, (int) std::ceil ((value[ch] + 48.0f) / 48.0f * (float) N - 0.001f));

        for (int i = 0; i < N; ++i)
        {
            const float sy = inner.getY() + (float) i * segH;
            const juce::Rectangle<float> seg (bx, sy + 0.8f, barW, segH - 1.6f);

            bool on;
            juce::Colour col;
            if (kind == GainReduction)
            {
                on = i < lit;
                const float db = ((float) i + 0.5f) / (float) N * 12.0f;
                col = db > 9.0f ? juce::Colour (0xffff4a36)
                    : db > 5.0f ? juce::Colour (0xffffb83d)
                                : juce::Colour (0xffffe08a);
            }
            else
            {
                on = i >= N - lit;
                const float db = -48.0f + (1.0f - ((float) i + 0.5f) / (float) N) * 48.0f;
                col = db > -1.5f ? juce::Colour (0xffff4a36)
                    : db > -9.0f ? juce::Colour (0xffffc13d)
                                 : juce::Colour (0xff62e07c);
            }

            if (on)
            {
                g.setColour (col.withAlpha (0.20f));
                g.fillRoundedRectangle (seg.expanded (1.5f, 0.8f), 1.5f);
                g.setColour (col);
                g.fillRoundedRectangle (seg, 1.2f);
                g.setColour (juce::Colours::white.withAlpha (0.25f));
                g.fillRect (seg.withHeight (1.0f));
            }
            else
            {
                g.setColour (juce::Colour (0xff1f1b16));
                g.fillRoundedRectangle (seg, 1.2f);
            }
        }
    }
}

//==============================================================================
void BypassSwitch::paintButton (juce::Graphics& g, bool, bool)
{
    const auto b = getLocalBounds().toFloat();
    const bool on = getToggleState();   // on = bypassed

    drawLamp (g, { b.getCentreX(), 12.0f }, 8.0f, on);

    const juce::Point<float> c (b.getCentreX(), 42.0f);

    // base nut
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f4f6), c.x - 6.0f, c.y - 8.0f,
                                             juce::Colour (0xff6c6f75), c.x + 8.0f, c.y + 10.0f, true));
    g.fillEllipse (c.x - 12.0f, c.y - 12.0f, 24.0f, 24.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - 12.0f, c.y - 12.0f, 24.0f, 24.0f, 1.0f);
    g.setColour (juce::Colour (0xff202225));
    g.fillEllipse (c.x - 6.0f, c.y - 6.0f, 12.0f, 12.0f);

    // lever (down = bypassed)
    const juce::Point<float> tip (c.x, c.y + (on ? 17.0f : -17.0f));
    juce::Path lever;
    lever.startNewSubPath (c);
    lever.lineTo (tip);
    const juce::PathStrokeType st (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.strokePath (lever, st, juce::AffineTransform::translation (1.5f, 2.5f));
    g.setColour (juce::Colour (0xff8d9198));
    g.strokePath (lever, st);
    g.setColour (juce::Colour (0xffeef0f3));
    g.strokePath (lever, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                  juce::AffineTransform::translation (-1.0f, -1.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffbfcfd), tip.x - 2.0f, tip.y - 3.0f,
                                             juce::Colour (0xff80848b), tip.x + 4.0f, tip.y + 4.0f, true));
    g.fillEllipse (tip.x - 5.0f, tip.y - 5.0f, 10.0f, 10.0f);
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

    for (auto* k : { &gainKnob, &ceilKnob, &kneeKnob })
        k->onValueChange = [this] { repaint(); };

    addAndMakeVisible (bypassSwitch);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "bypass", bypassSwitch);

    addAndMakeVisible (grMeter);
    addAndMakeVisible (outMeter);

    setSize (kW, kH);
    startTimerHz (30);
}

ClipperEditor::~ClipperEditor()
{
    stopTimer();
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

void ClipperEditor::timerCallback()
{
    const float grNow = processor.meterGR.exchange (0.0f);
    const float lNow  = juce::Decibels::gainToDecibels (processor.meterL.exchange (0.0f), -60.0f);
    const float rNow  = juce::Decibels::gainToDecibels (processor.meterR.exchange (0.0f), -60.0f);

    grDisp = juce::jmax (grNow, grDisp - 0.4f);
    lDisp  = juce::jmax (lNow,  lDisp  - 1.0f);
    rDisp  = juce::jmax (rNow,  rDisp  - 1.0f);

    grMeter.setValue (0, grDisp);
    outMeter.setValue (0, lDisp);
    outMeter.setValue (1, rDisp);

    if (grNow > 0.1f) clipHold = 6;
    else if (clipHold > 0) --clipHold;

    const bool nowLit = clipHold > 0;
    if (nowLit != clipLit)
    {
        clipLit = nowLit;
        repaint (juce::Rectangle<float> (60.0f, 60.0f).withCentre (kClipLamp).toNearestInt());
    }
}

void ClipperEditor::paint (juce::Graphics& g)
{
    const float W = (float) kW;
    const float H = (float) kH;
    const float plateBottom = H - (float) kFooterH;
    const juce::Rectangle<float> plate ((float) kPlateX, (float) kPlateTop,
                                        W - 2.0f * (float) kPlateX, plateBottom - (float) kPlateTop);

    // ---- surround
    g.fillAll (juce::Colour (0xff0b0a09));

    // ---- anodised orange faceplate
    {
        juce::ColourGradient grad (juce::Colour (0xffffbb55), 0.0f, plate.getY(),
                                   juce::Colour (0xffc7621a), 0.0f, plate.getBottom(), false);
        grad.addColour (0.35, juce::Colour (0xfff7a03a));
        grad.addColour (0.72, juce::Colour (0xffe07b24));
        g.setGradientFill (grad);
        g.fillRect (plate);

        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.30f), plate.getX() + 210.0f, plate.getY() + 40.0f,
                                                 juce::Colours::transparentWhite, plate.getX() + 210.0f + 460.0f, plate.getY() + 40.0f, true));
        g.fillRect (plate);

        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), plate.getX(), plate.getBottom() - 90.0f,
                                                 juce::Colours::black.withAlpha (0.20f), plate.getX(), plate.getBottom(), false));
        g.fillRect (plate);

        for (float yy = plate.getY(); yy < plate.getBottom(); yy += 2.0f)
        {
            g.setColour ((((int) yy % 4 == 0) ? juce::Colours::white : juce::Colours::black).withAlpha (0.022f));
            g.drawHorizontalLine ((int) yy, plate.getX(), plate.getRight());
        }

        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillRect (plate.getX(), plate.getY(), plate.getWidth(), 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (plate.getX(), plate.getBottom() - 1.0f, plate.getWidth(), 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillRect (plate.getX(), plate.getY(), 1.0f, plate.getHeight());
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillRect (plate.getRight() - 1.0f, plate.getY(), 1.0f, plate.getHeight());
    }

    // ---- rack ears with slots
    {
        const float lx = plate.getX() + (float) kEarW;
        const float rx = plate.getRight() - (float) kEarW;
        for (float x : { lx, rx })
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRect (x, plate.getY(), 1.0f, plate.getHeight());
            g.setColour (juce::Colours::white.withAlpha (0.30f));
            g.fillRect (x + 1.0f, plate.getY(), 1.0f, plate.getHeight());
        }
        for (float cx : { plate.getX() + (float) kEarW * 0.5f, plate.getRight() - (float) kEarW * 0.5f })
            for (float cy : { plate.getY() + 32.0f, plate.getBottom() - 32.0f })
            {
                const juce::Rectangle<float> slot = juce::Rectangle<float> (26.0f, 13.0f).withCentre ({ cx, cy });
                g.setColour (juce::Colours::white.withAlpha (0.35f));
                g.fillRoundedRectangle (slot.expanded (1.0f).translated (0.0f, 1.0f), 6.5f);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff020202), cx, slot.getY(),
                                                         juce::Colour (0xff1a1410), cx, slot.getBottom(), false));
                g.fillRoundedRectangle (slot, 6.5f);
            }
    }

    drawScrew (g, plate.getX() + 66.0f,  plate.getY() + 22.0f);
    drawScrew (g, plate.getRight() - 66.0f, plate.getY() + 22.0f);
    drawScrew (g, plate.getX() + 66.0f,  plate.getBottom() - 22.0f);
    drawScrew (g, plate.getRight() - 66.0f, plate.getBottom() - 22.0f);

    // ---- value readouts above the big knobs
    g.setColour (ink);
    g.setFont (juce::FontOptions (12.0f).withStyle ("Regular"));
    label (g, juce::String (gainKnob.getValue(), 1) + " dB", { kGainCentre.x, 92.0f }, 90.0f, 16.0f);
    label (g, juce::String (ceilKnob.getValue(), 1) + " dB", { kCeilCentre.x, 92.0f }, 90.0f, 16.0f);

    // ---- control names
    g.setFont (juce::FontOptions (15.0f).withStyle ("Regular"));
    label (g, "Gain",    { kGainCentre.x, 330.0f }, 120.0f, 20.0f);
    label (g, "Ceiling", { kCeilCentre.x, 330.0f }, 120.0f, 20.0f);
    label (g, "Knee",    { kKneeCentre.x, 330.0f }, 120.0f, 20.0f);
    label (g, "Gain Reduction", { (float) kGrBounds.getCentreX() + 6.0f, 334.0f }, 150.0f, 20.0f);
    label (g, "Output",         { (float) kOutBounds.getCentreX() + 4.0f, 334.0f }, 120.0f, 20.0f);
    g.setFont (juce::FontOptions (13.0f).withStyle ("Regular"));
    label (g, "Bypass", { (float) kBypassBounds.getCentreX(), 108.0f }, 70.0f, 16.0f);

    // ---- knee positions
    {
        const int idx = juce::jlimit (0, 2, (int) std::round (kneeKnob.getValue()));
        const char* names[3] = { "SOFT", "MID", "HARD" };
        const float R = (float) kKneeKnob * 0.5f;
        for (int k = 0; k < 3; ++k)
        {
            const float a = kKneeStart + (float) k * 0.5f * (kKneeEnd - kKneeStart);
            g.setColour (ink.withAlpha (k == idx ? 1.0f : 0.55f));
            g.setFont (juce::FontOptions (10.5f).withStyle (k == idx ? "Bold" : "Regular"));
            label (g, names[k], polar (kKneeCentre, a, R * 1.36f), 44.0f, 13.0f);
        }
    }

    // ---- clip lamp
    drawLamp (g, kClipLamp, 8.5f, clipLit);
    g.setColour (ink);
    g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    label (g, "CLIP", { kClipLamp.x, kClipLamp.y + 25.0f }, 50.0f, 13.0f);

    // ---- meter scales
    g.setColour (ink.withAlpha (0.9f));
    g.setFont (juce::FontOptions (9.5f).withStyle ("Bold"));
    {
        const auto in = kGrBounds.toFloat().reduced (6.0f, 8.0f);
        const float vals[8] = { 0, 1, 2, 3, 4, 6, 8, 12 };
        for (float v : vals)
        {
            const float yy = in.getY() + v / 12.0f * in.getHeight();
            g.drawText (v == 0.0f ? "0" : "-" + juce::String ((int) v),
                        juce::Rectangle<float> (60.0f, 13.0f).withRightX ((float) kGrBounds.getX() - 4.0f).withCentre ({ (float) kGrBounds.getX() - 34.0f, yy }),
                        juce::Justification::centredRight, false);
        }
    }
    {
        const auto in = kOutBounds.toFloat().reduced (6.0f, 8.0f);
        const float vals[6] = { 0, -3, -6, -12, -24, -48 };
        for (float v : vals)
        {
            const float yy = in.getBottom() - (v + 48.0f) / 48.0f * in.getHeight();
            g.drawText (v == 0.0f ? "0" : juce::String ((int) v),
                        juce::Rectangle<float> (40.0f, 13.0f).withCentre ({ (float) kOutBounds.getRight() + 26.0f, yy }),
                        juce::Justification::centredLeft, false);
        }
    }

    // ---- brand
    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::shear (-0.22f, 0.0f).translated (0.22f * 366.0f, 0.0f));
        g.setColour (ink);
        g.setFont (juce::FontOptions (28.0f).withStyle ("Bold"));
        g.drawText ("BLANTO", juce::Rectangle<float> (68.0f, 344.0f, 220.0f, 32.0f), juce::Justification::centredLeft, false);
        g.setColour (inkSoft);
        g.setFont (juce::FontOptions (16.0f).withStyle ("Regular"));
        g.drawText ("Soft Clipper", juce::Rectangle<float> (70.0f, 370.0f, 220.0f, 20.0f), juce::Justification::centredLeft, false);
    }

    // ---- footer
    g.setColour (juce::Colour (0xff0e0d0c));
    g.fillRect (0.0f, plateBottom, W, (float) kFooterH);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (0.0f, plateBottom, W, 1.0f);
    g.setColour (juce::Colour (0xff8a8178));
    g.setFont (juce::FontOptions (9.5f).withStyle ("Bold"));
    g.drawText ("BLANTO AUDIO   |   v1.0", juce::Rectangle<float> (20.0f, plateBottom, 300.0f, (float) kFooterH),
                juce::Justification::centredLeft, false);
    g.drawText ("4X OVERSAMPLED   |   VST3", juce::Rectangle<float> (W - 320.0f, plateBottom, 300.0f, (float) kFooterH),
                juce::Justification::centredRight, false);
}

void ClipperEditor::resized()
{
    gainKnob.setBounds (juce::Rectangle<int> (0, 0, kBigKnob, kBigKnob).withCentre (kGainCentre.toInt()));
    ceilKnob.setBounds (juce::Rectangle<int> (0, 0, kBigKnob, kBigKnob).withCentre (kCeilCentre.toInt()));
    kneeKnob.setBounds (juce::Rectangle<int> (0, 0, kKneeKnob, kKneeKnob).withCentre (kKneeCentre.toInt()));

    grMeter.setBounds (kGrBounds);
    outMeter.setBounds (kOutBounds);
    bypassSwitch.setBounds (kBypassBounds);
}
