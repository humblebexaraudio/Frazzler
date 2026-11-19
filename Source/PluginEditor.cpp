#include "PluginEditor.h"

#if FRAZZLER_HAS_FONTS
 #include "BinaryData.h"
#endif

namespace frazzlerui
{
using juce::Colour;

namespace col
{
const Colour ink        { 0xff140a04 };   // engraved panel text
const Colour inkLight   { 0x66ffdebe };   // 1 px light edge under engraved text
const Colour bodyBg     { 0xff1b1714 };
const Colour lcdOn      { 0xffffbe55 };
const Colour lcdOff     { 0xff4a3a26 };
const Colour btnTextOff { 0xffece2cc };
const Colour btnAmber   { 0xffffc65c };
const Colour btnGreen   { 0xff8dffb0 };
}

// =============================================================================================
// Fonts: Oswald and IBM Plex Mono are embedded at build time (see CMakeLists.txt). If they
// couldn't be downloaded, similar system fonts are used.
static juce::Typeface::Ptr loadTypeface ([[maybe_unused]] int which)
{
#if FRAZZLER_HAS_FONTS
    switch (which)
    {
        case 0: return juce::Typeface::createSystemTypefaceFor (BinaryData::Oswald_ttf, BinaryData::Oswald_ttfSize);
        case 1: return juce::Typeface::createSystemTypefaceFor (BinaryData::OswaldBold_ttf, BinaryData::OswaldBold_ttfSize);
        case 2: return juce::Typeface::createSystemTypefaceFor (BinaryData::PlexMono_ttf, BinaryData::PlexMono_ttfSize);
        default: break;
    }
#endif
    return {};
}

// Returns the first of the given families/styles that's installed, else the default font.
static juce::Typeface::Ptr systemTypeface (std::initializer_list<std::pair<const char*, const char*>> candidates,
                                           const juce::String& fallbackStyle)
{
    const auto installed = juce::Font::findAllTypefaceNames();
    for (auto& [family, style] : candidates)
        if (installed.contains (family))
            if (auto tf = juce::Font (juce::FontOptions (family, style, 20.0f)).getTypefacePtr())
                return tf;
    return juce::Font (juce::FontOptions (20.0f).withStyle (fallbackStyle)).getTypefacePtr();
}

juce::Font Fonts::oswald (float size, bool bold, float kerning)
{
    static juce::Typeface::Ptr semi = [] {
        if (auto tf = loadTypeface (0)) return tf;
        return systemTypeface ({ { "Avenir Next Condensed", "Demi Bold" }, { "DIN Condensed", "Bold" } }, "Bold");
    }();
    static juce::Typeface::Ptr heavy = [] {
        if (auto tf = loadTypeface (1)) return tf;
        return systemTypeface ({ { "Avenir Next Condensed", "Bold" }, { "DIN Condensed", "Bold" } }, "Bold");
    }();
    auto tf = bold ? heavy : semi;
    juce::FontOptions o = tf != nullptr ? juce::FontOptions (tf) : juce::FontOptions();
    return juce::Font (o.withPointHeight (size).withKerningFactor (kerning));
}

juce::Font Fonts::mono (float size, float kerning)
{
    static juce::Typeface::Ptr plex = [] {
        if (auto tf = loadTypeface (2)) return tf;
        return systemTypeface ({ { "Menlo", "Bold" }, { "SF Mono", "Semibold" }, { "Consolas", "Bold" } }, "Bold");
    }();
    juce::FontOptions o = plex != nullptr ? juce::FontOptions (plex) : juce::FontOptions();
    return juce::Font (o.withPointHeight (size).withKerningFactor (kerning));
}

// =============================================================================================
// Drawing helpers
static void engraved (juce::Graphics& g, const juce::String& text, const juce::Font& f,
                      juce::Rectangle<float> r, juce::Justification j)
{
    g.setFont (f);
    g.setColour (col::inkLight);
    g.drawText (text, r.translated (0.0f, 1.0f), j, false);
    g.setColour (col::ink);
    g.drawText (text, r, j, false);
}

static float drawEngravedAtBaseline (juce::Graphics& g, const juce::String& text, const juce::Font& f,
                                     float x, float baseline)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, text, x, baseline);
    g.setColour (col::inkLight);
    ga.draw (g, juce::AffineTransform::translation (0.0f, 1.0f));
    g.setColour (col::ink);
    ga.draw (g);
    return ga.getBoundingBox (0, -1, true).getWidth();
}

static juce::ColourGradient radial (Colour inner, Colour outer, juce::Point<float> centre, float radius)
{
    return juce::ColourGradient (inner, centre, outer, centre.translated (radius, 0.0f), true);
}

// Soft glow: stacked translucent circles.
static void glowCircle (juce::Graphics& g, juce::Point<float> c, float r, Colour colour, float spread, float alpha)
{
    for (int i = 6; i >= 1; --i)
    {
        const float rr = r + spread * (float) i / 6.0f;
        g.setColour (colour.withAlpha (alpha * (1.0f - (float) i / 7.0f) * 0.35f));
        g.fillEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f);
    }
}

static void drawLed (juce::Graphics& g, juce::Point<float> c, bool on, bool green)
{
    constexpr float r = 6.0f;
    if (on)
    {
        const Colour glow = green ? Colour (0xff50ff82) : Colour (0xffffbe28);
        glowCircle (g, c, r, glow, 12.0f, 0.9f);
        juce::ColourGradient grad = radial (green ? Colour (0xfff0ffe0) : Colour (0xfffff7cc),
                                            green ? Colour (0xff12a84a) : Colour (0xffff8a00),
                                            c.translated (-1.2f, -1.8f), r * 1.15f);
        grad.addColour (0.4, green ? Colour (0xff6cff98) : Colour (0xffffd23a));
        g.setGradientFill (grad);
    }
    else
    {
        g.setGradientFill (radial (Colour (0xff6e3b1f), Colour (0xff2b1206), c.translated (-1.2f, -1.8f), r * 1.1f));
    }
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
    if (! on)
    {
        g.setColour (Colour (0x73ffd6b0));
        g.drawEllipse (c.x - r, c.y - r + 0.5f, r * 2.0f, r * 2.0f, 0.8f);
    }
}

static void drawScrew (juce::Graphics& g, float x, float y, float r1, float r2)
{
    const juce::Rectangle<float> b (x, y, 22.0f, 22.0f);
    const auto c = b.getCentre();
    g.setColour (Colour (0x47ffdcbe));
    g.fillEllipse (b.translated (0.0f, 1.0f));
    g.setColour (Colour (0x475a1e00));
    g.drawEllipse (b.expanded (1.0f), 2.0f);
    juce::ColourGradient grad = radial (Colour (0xfff6f6f6), Colour (0xff5e5e5e), { x + 7.7f, y + 6.6f }, 16.0f);
    grad.addColour (0.42, Colour (0xffb4b4b4));
    g.setGradientFill (grad);
    g.fillEllipse (b);
    g.setColour (Colour (0xff3b3b3b));
    for (float deg : { r1, r2 })
    {
        juce::Path slot;
        slot.addRoundedRectangle (-7.0f, -1.0f, 14.0f, 2.0f, 1.0f);
        g.fillPath (slot, juce::AffineTransform::rotation (juce::degreesToRadians (deg)).translated (c));
    }
}

static void drawLcdWell (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    g.setColour (Colour (0x80ffd6b0));
    g.fillRoundedRectangle (r.translated (0.0f, 1.0f), radius);
    g.setColour (Colour (0x80501800));
    g.fillRoundedRectangle (r.translated (0.0f, -1.0f), radius);
    g.setGradientFill (juce::ColourGradient (Colour (0xff0a0807), r.getX(), r.getY(),
                                            Colour (0xff15110e), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
    // inner shadow along the top edge
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.85f), r.getX(), r.getY(),
                                juce::Colours::transparentBlack, r.getX(), r.getY() + 9.0f, false);
    g.setGradientFill (shade);
    g.fillRoundedRectangle (r, radius);
}

// =============================================================================================
// Knob: black skirt with numbers 0-10 that turns with the knob, knurled ring and machined cap.
void KnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float, float, juce::Slider&)
{
    // The knob is drawn on a 184 px grid inside a 230 px box, leaving room for its shadow.
    const float s = (float) juce::jmin (w, h) / 230.0f;
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::translation (23.0f, 23.0f)
                        .scaled (s)
                        .translated ((float) x + ((float) w - 230.0f * s) * 0.5f,
                                     (float) y + ((float) h - 230.0f * s) * 0.5f));

    const juce::Point<float> c (92.0f, 92.0f);
    const float rot = juce::degreesToRadians (300.0f * pos - 150.0f);
    const auto rotAround = juce::AffineTransform::rotation (rot, c.x, c.y);

    // Skirt shadow
    juce::Path skirt;
    skirt.addEllipse (4.0f, 4.0f, 176.0f, 176.0f);
    juce::DropShadow (Colour (0x8c3c1000), 20, { 7, 13 }).drawForPath (g, skirt);
    juce::DropShadow (Colour (0x733c1000), 5, { 2, 4 }).drawForPath (g, skirt);

    // Skirt
    juce::ColourGradient sk = radial (Colour (0xff1c1c1c), Colour (0xff0a0a0a), c, 88.0f);
    sk.addColour (0.58, Colour (0xff1c1c1c));
    g.setGradientFill (sk);
    g.fillPath (skirt);

    // Numbers 0..10 (rotate with the knob)
    g.setColour (Colour (0xffecdfc2));
    g.setFont (Fonts::oswald (14.0f));
    for (int n = 0; n <= 10; ++n)
    {
        const float a = juce::degreesToRadians (150.0f - 30.0f * (float) n) + rot;
        juce::Graphics::ScopedSaveState ns (g);
        g.addTransform (juce::AffineTransform::rotation (a, c.x, c.y));
        g.drawText (juce::String (n), juce::Rectangle<float> (c.x - 13.0f, c.y - 71.0f - 9.0f, 26.0f, 18.0f),
                    juce::Justification::centred, false);
    }

    // Skirt gloss + rim
    g.setGradientFill (radial (juce::Colours::white.withAlpha (0.16f), juce::Colours::white.withAlpha (0.0f),
                               { 4.0f + 176.0f * 0.34f, 4.0f + 176.0f * 0.24f }, 176.0f * 0.58f));
    g.fillPath (skirt);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), 0.0f, 4.0f,
                                            juce::Colours::black.withAlpha (0.55f), 0.0f, 180.0f, false));
    g.strokePath (skirt, juce::PathStrokeType (2.0f));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (3.5f, 3.5f, 177.0f, 177.0f, 1.0f);

    // Cap shadow
    juce::Path ring;
    ring.addEllipse (36.0f, 36.0f, 112.0f, 112.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 10, { 5, 9 }).drawForPath (g, ring);
    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 2, { 1, 2 }).drawForPath (g, ring);

    // Knurled ring: repeating 6 degree pattern of light / dark / mid ridges
    g.setColour (Colour (0xff0c0c0c));
    g.fillPath (ring);
    for (int k = 0; k < 60; ++k)
    {
        const float base = juce::degreesToRadians ((float) k * 6.0f);
        juce::Path light, mid;
        light.addPieSegment (36.0f, 36.0f, 112.0f, 112.0f, base, base + juce::degreesToRadians (2.0f), 0.0f);
        mid.addPieSegment (36.0f, 36.0f, 112.0f, 112.0f, base + juce::degreesToRadians (5.0f), base + juce::degreesToRadians (6.0f), 0.0f);
        g.setColour (Colour (0xff3c3c3c));
        g.fillPath (light, rotAround);
        g.setColour (Colour (0xff262626));
        g.fillPath (mid, rotAround);
    }

    // Cap with fine machined rings
    juce::ColourGradient cap = radial (Colour (0xff1e1e1e), Colour (0xff0b0b0b), c, 47.0f);
    cap.addColour (0.7, Colour (0xff141414));
    g.setGradientFill (cap);
    g.fillEllipse (45.0f, 45.0f, 94.0f, 94.0f);
    g.setColour (juce::Colours::white.withAlpha (0.03f));
    for (float r = 2.0f; r < 47.0f; r += 3.0f)
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.0f);

    // Cap gloss
    g.setGradientFill (radial (juce::Colours::white.withAlpha (0.30f), juce::Colours::white.withAlpha (0.0f),
                               { 36.0f + 112.0f * 0.32f, 36.0f + 112.0f * 0.26f }, 112.0f * 0.58f));
    g.fillPath (ring);
    g.setGradientFill (radial (juce::Colours::black.withAlpha (0.35f), juce::Colours::black.withAlpha (0.0f),
                               { 36.0f + 112.0f * 0.70f, 36.0f + 112.0f * 0.82f }, 112.0f * 0.55f));
    g.fillPath (ring);
    g.setColour (juce::Colours::white.withAlpha (0.3f));
    g.drawEllipse (36.5f, 36.5f, 111.0f, 111.0f, 1.0f);

    // Cap rim
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (44.5f, 44.5f, 95.0f, 95.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawEllipse (44.5f, 45.5f, 95.0f, 95.0f, 1.0f);
}

// =============================================================================================
void Lcd::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.0f, 1.0f);
    drawLcdWell (g, r, 5.0f);

    const bool on = powerParam->load() > 0.5f;
    const auto text = slider.getTextFromValue (slider.getValue());
    g.setFont (Fonts::mono (19.0f));
    if (on)
    {
        g.setColour (Colour (0xffffaa28).withAlpha (0.18f));
        for (auto off : { juce::Point<float> (-1.5f, 0.0f), { 1.5f, 0.0f }, { 0.0f, -1.5f }, { 0.0f, 1.5f } })
            g.drawText (text, r.translated (off.x, off.y), juce::Justification::centred, false);
    }
    g.setColour (on ? col::lcdOn : col::lcdOff);
    g.drawText (text, r, juce::Justification::centred, false);
}

// =============================================================================================
PanelButton::PanelButton (const juce::String& name, bool greenLed, std::atomic<float>* power, float size)
    : juce::Button (name), green (greenLed), powerParam (power), fontSize (size)
{
}

void PanelButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const bool pressed = getToggleState();
    const bool lit = pressed && powerParam->load() > 0.5f;
    const auto bounds = getLocalBounds().toFloat();

    drawLed (g, { bounds.getCentreX(), 6.0f }, lit, green);

    auto r = bounds.withTrimmedTop (21.0f).reduced (0.0f, 0.0f).withTrimmedBottom (3.0f);
    if (pressed || down)
        r = r.translated (0.0f, 2.0f);

    if (! pressed)
    {
        juce::Path p; p.addRoundedRectangle (r, 7.0f);
        juce::DropShadow (Colour (0x803c1000), 6, { 0, 6 }).drawForPath (g, p);
        g.setColour (Colour (0xff090909));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 7.0f);
    }
    else
    {
        g.setColour (Colour (0x733c1000));
        g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 7.0f);
    }

    juce::ColourGradient bg = pressed
        ? juce::ColourGradient (Colour (0xff151515), 0.0f, r.getY(), Colour (0xff232323), 0.0f, r.getBottom(), false)
        : juce::ColourGradient (Colour (0xff353535), 0.0f, r.getY(), Colour (0xff131313), 0.0f, r.getBottom(), false);
    if (! pressed)
        bg.addColour (0.6, Colour (0xff1c1c1c));
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 7.0f);

    if (pressed)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.8f), 0.0f, r.getY(),
                                                juce::Colours::transparentBlack, 0.0f, r.getY() + 10.0f, false));
        g.fillRoundedRectangle (r, 7.0f);
    }
    else
    {
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 6.0f, r.getRight() - 6.0f);
    }
    if (highlighted && ! pressed)
    {
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        g.fillRoundedRectangle (r, 7.0f);
    }

    g.setColour (Colour (0xff050505));
    g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, 1.0f);

    g.setFont (Fonts::oswald (fontSize, false, 0.06f));
    g.setColour (lit ? (green ? col::btnGreen : col::btnAmber) : col::btnTextOff);
    g.drawText (getButtonText(), r, juce::Justification::centred, false);

    if (hasKeyboardFocus (true))
    {
        g.setColour (Colour (0xfffff3d6));
        g.drawRoundedRectangle (r.expanded (3.0f), 9.0f, 2.0f);
    }
}

// =============================================================================================
void PowerSwitch::paintButton (juce::Graphics& g, bool, bool)
{
    // 48 x 64 grid
    const bool on = getToggleState();

    juce::Path nutBase; nutBase.addEllipse (4.0f, 12.0f, 40.0f, 40.0f);
    juce::DropShadow (Colour (0x803c1000), 8, { 3, 6 }).drawForPath (g, nutBase);
    juce::ColourGradient ng = radial (Colour (0xfff2f2f2), Colour (0xff5a5a5a), { 18.0f, 26.0f }, 30.0f);
    ng.addColour (0.45, Colour (0xffb0b0b0));
    g.setGradientFill (ng);
    g.fillPath (nutBase);

    juce::Path hex;
    const float hx = 11.0f, hy = 19.0f, hs = 26.0f;
    hex.startNewSubPath (hx + hs * 0.25f, hy + hs * 0.03f);
    hex.lineTo (hx + hs * 0.75f, hy + hs * 0.03f);
    hex.lineTo (hx + hs, hy + hs * 0.5f);
    hex.lineTo (hx + hs * 0.75f, hy + hs * 0.97f);
    hex.lineTo (hx + hs * 0.25f, hy + hs * 0.97f);
    hex.lineTo (hx, hy + hs * 0.5f);
    hex.closeSubPath();
    juce::ColourGradient hg (Colour (0xfffafafa), hx, hy, Colour (0xff6a6a6a), hx + hs, hy + hs, false);
    hg.addColour (0.55, Colour (0xff9a9a9a));
    g.setGradientFill (hg);
    g.fillPath (hex);

    g.setGradientFill (radial (Colour (0xff3a3a3a), Colour (0xff050505), { 22.6f, 29.9f }, 9.0f));
    g.fillEllipse (17.0f, 25.0f, 14.0f, 14.0f);

    // Handle, pivoting at (24, 32): up = on, down = off
    const auto t = juce::AffineTransform::rotation (on ? 0.0f : juce::MathConstants<float>::pi, 24.0f, 32.0f);
    juce::Path shaft, ball;
    shaft.addRoundedRectangle (20.0f, 8.0f, 8.0f, 24.0f, 3.0f);
    ball.addEllipse (17.0f, 0.0f, 14.0f, 14.0f);
    juce::Path handle; handle.addPath (shaft); handle.addPath (ball);
    handle.applyTransform (t);
    juce::DropShadow (Colour (0x8c280a00), 4, { 3, 5 }).drawForPath (g, handle);
    juce::ColourGradient sg (Colour (0xff6d6d6d), 20.0f, 0.0f, Colour (0xff6a6a6a), 28.0f, 0.0f, false);
    sg.addColour (0.4, Colour (0xfff5f5f5));
    sg.addColour (0.6, Colour (0xffc4c4c4));
    {
        juce::Graphics::ScopedSaveState st (g);
        g.addTransform (t);
        g.setGradientFill (sg);
        g.fillPath (shaft);
        juce::ColourGradient bgrad = radial (juce::Colours::white, Colour (0xff6a6a6a), { 21.9f, 4.2f }, 11.0f);
        bgrad.addColour (0.45, Colour (0xffc8c8c8));
        g.setGradientFill (bgrad);
        g.fillPath (ball);
    }

    if (hasKeyboardFocus (true))
    {
        g.setColour (Colour (0xfffff3d6));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 6.0f, 2.0f);
    }
}

// =============================================================================================
void GainReductionMeter::setValue (float grDb)
{
    const float prev = shown;
    shown = grDb > shown ? shown + (grDb - shown) * 0.6f : shown + (grDb - shown) * 0.15f;
    if (std::abs (prev - shown) > 0.01f)
        repaint();
}

void GainReductionMeter::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    drawLcdWell (g, b, 8.0f);
    g.setColour (Colour (0xff2b1a10));
    g.drawRoundedRectangle (b.reduced (1.0f), 8.0f, 2.0f);

    const bool power = powerParam->load() > 0.5f;
    const auto area = b.reduced (22.0f, 0.0f);
    constexpr int segs = 24;
    constexpr float gap = 5.0f;
    const float segW = (area.getWidth() - gap * (segs - 1)) / (float) segs;
    const float y = 16.0f;

    for (int i = 0; i < segs; ++i)
    {
        const Colour c = i < 10 ? Colour (0xffffb238) : (i < 18 ? Colour (0xffff6a1f) : Colour (0xffff3b2f));
        const bool on = power && (float) i < shown;
        const juce::Rectangle<float> r (area.getX() + (float) i * (segW + gap), y, segW, 16.0f);
        if (on)
        {
            for (int k = 3; k >= 1; --k)
            {
                g.setColour (c.withAlpha (0.12f));
                g.fillRoundedRectangle (r.expanded ((float) k * 2.0f), 4.0f);
            }
            g.setColour (c);
        }
        else
        {
            g.setColour (c.withAlpha (0.12f));
        }
        g.fillRoundedRectangle (r, 2.0f);
    }

    g.setColour (Colour (0xffd6c8ad));
    g.setFont (Fonts::mono (13.0f));
    for (int db : { 0, 3, 6, 10, 15, 20, 24 })
    {
        const float x = area.getX() + (float) db / 24.0f * area.getWidth();
        const auto just = db == 0 ? juce::Justification::centredLeft
                        : db == 24 ? juce::Justification::centredRight : juce::Justification::centred;
        const float left = db == 0 ? x : (db == 24 ? x - 40.0f : x - 20.0f);
        g.drawText (juce::String (db), juce::Rectangle<float> (left, y + 22.0f, 40.0f, 22.0f), just, false);
    }

    // glass sheen
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.07f), 0.0f, b.getY(),
                                            juce::Colours::white.withAlpha (0.0f), 0.0f, b.getY() + b.getHeight() * 0.45f, false));
    g.fillRoundedRectangle (b.reduced (2.0f), 6.0f);
}

// =============================================================================================
// Layout on the 1520 x 840 grid
namespace layout
{
constexpr float padX = 72.0f;
constexpr float contentW = 1376.0f;
constexpr float knobTop = 128.0f;
constexpr float ratioTop = 438.0f;
constexpr float switchesTop = 567.0f;
constexpr float meterTop = 692.0f;
inline float knobCentreX (int i) { return padX + contentW / 5.0f * ((float) i + 0.5f); }
}

Faceplate::Faceplate (FrazzlerAudioProcessor& p)
    : proc (p), powerParam (p.apvts.getRawParameterValue ("power")), meter (powerParam)
{
    const char* ids[]   = { "input", "attack", "release", "output", "mix" };
    const char* names[] = { "INPUT", "ATTACK", "RELEASE", "OUTPUT", "MIX" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.name = names[i];
        k.slider.setLookAndFeel (&knobLnf);
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        k.slider.setRotaryParameters (juce::degreesToRadians (-150.0f), juce::degreesToRadians (150.0f), true);
        k.slider.setMouseDragSensitivity (220);
        k.slider.setTitle (names[i]);
        addAndMakeVisible (k.slider);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
        if (auto* param = proc.apvts.getParameter (ids[i]))
            k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

        k.lcd = std::make_unique<Lcd> (k.slider, powerParam);
        addAndMakeVisible (*k.lcd);
        auto* lcd = k.lcd.get();
        k.slider.onValueChange = [lcd] { lcd->repaint(); };
    }

    addChoiceButtons (ratioButtons, "ratio", FrazzlerAudioProcessor::ratioNames(), 19.0f);
    addChoiceButtons (detectorButtons, "detector", { "NORMAL", "HP", "BAND", "HP+BAND" }, 18.0f);
    addChoiceButtons (characterButtons, "character", { "CLEAN", "DIST 2", "DIST 3" }, 18.0f);

    linkButton = std::make_unique<PanelButton> ("LINK", true, powerParam, 19.0f);
    linkButton->setClickingTogglesState (true);
    addAndMakeVisible (*linkButton);
    linkAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "link", *linkButton);

    addAndMakeVisible (powerSwitch);
    powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "power", powerSwitch);

    addAndMakeVisible (meter);

    setSize (designW, designH);
    timerCallback();
    startTimerHz (30);
}

Faceplate::~Faceplate()
{
    stopTimer();
    for (auto& k : knobs)
        k.slider.setLookAndFeel (nullptr);
}

void Faceplate::addChoiceButtons (juce::OwnedArray<PanelButton>& buttons, const juce::String& paramId,
                                  const juce::StringArray& names, float fontSize)
{
    auto* param = proc.apvts.getParameter (paramId);
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new PanelButton (names[i], false, powerParam, fontSize));
        b->onClick = [param, i]
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
            param->endChangeGesture();
        };
        addAndMakeVisible (b);
    }
}

void Faceplate::timerCallback()
{
    auto sync = [this] (juce::OwnedArray<PanelButton>& buttons, const char* id)
    {
        const int idx = (int) proc.apvts.getRawParameterValue (id)->load();
        for (int i = 0; i < buttons.size(); ++i)
            if (buttons[i]->getToggleState() != (i == idx))
                buttons[i]->setToggleState (i == idx, juce::dontSendNotification);
    };
    sync (ratioButtons, "ratio");
    sync (detectorButtons, "detector");
    sync (characterButtons, "character");

    const bool power = powerParam->load() > 0.5f;
    if (power != lastPower)
    {
        lastPower = power;
        repaint(); // LEDs, readouts and the pilot lamp all change
    }
    meter.setValue (proc.gainReductionDb.load());
}

void Faceplate::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.fillAll (col::bodyBg);

    // --- Faceplate -------------------------------------------------------------------------
    juce::Path plate;
    plate.addRoundedRectangle (bounds, 14.0f);
    {
        juce::Graphics::ScopedSaveState st (g);
        g.reduceClipRegion (plate);

        juce::ColourGradient base (Colour (0xffde6517), 0.0f, 0.0f, Colour (0xffcf5a0c), 0.0f, bounds.getHeight(), false);
        base.addColour (0.55, Colour (0xffd55e10));
        g.setGradientFill (base);
        g.fillRect (bounds);

        // brushed / anodised texture
        for (int yy = 0; yy < designH; yy += 3)
        {
            g.setColour (Colour (0x09ffe0dc));
            g.fillRect (0.0f, (float) yy, bounds.getWidth(), 1.0f);
            g.setColour (Colour (0x09461400));
            g.fillRect (0.0f, (float) yy + 1.0f, bounds.getWidth(), 1.0f);
        }
        for (int yy = 0; yy < designH; yy += 17)
        {
            juce::ColourGradient band (juce::Colours::white.withAlpha (0.0f), 0.0f, (float) yy,
                                       juce::Colours::black.withAlpha (0.02f), 0.0f, (float) yy + 11.0f, false);
            band.addColour (7.0 / 11.0, juce::Colours::white.withAlpha (0.025f));
            g.setGradientFill (band);
            g.fillRect (0.0f, (float) yy, bounds.getWidth(), 11.0f);
        }

        // warm light from the top left
        // (an ellipse 70% x 60% of the panel, centred on the top edge at 28% across)
        const float cx = bounds.getWidth() * 0.28f;
        const float rx = bounds.getWidth() * 0.7f, ry = bounds.getHeight() * 0.6f;
        g.addTransform (juce::AffineTransform::scale (1.0f, ry / rx, cx, 0.0f));
        g.setGradientFill (juce::ColourGradient (Colour (0x33ffd6aa), cx, 0.0f, Colour (0x00ffd6aa), cx + rx * 0.7f, 0.0f, true));
        g.fillRect (0.0f, 0.0f, bounds.getWidth(), bounds.getHeight() * rx / ry);
    }

    // edge bevels
    g.setColour (Colour (0x8cffe4c4)); g.fillRect (14.0f, 0.0f, bounds.getWidth() - 28.0f, 2.0f);
    g.setColour (Colour (0x73461600)); g.fillRect (14.0f, bounds.getHeight() - 3.0f, bounds.getWidth() - 28.0f, 3.0f);
    g.setColour (Colour (0x40ffdcbe)); g.fillRect (0.0f, 14.0f, 2.0f, bounds.getHeight() - 28.0f);
    g.setColour (Colour (0x4d461600)); g.fillRect (bounds.getWidth() - 2.0f, 14.0f, 2.0f, bounds.getHeight() - 28.0f);

    // screws
    drawScrew (g, 20.0f, 20.0f, 28.0f, 118.0f);
    drawScrew (g, 1478.0f, 20.0f, 64.0f, 154.0f);
    drawScrew (g, 20.0f, 798.0f, 101.0f, 191.0f);
    drawScrew (g, 1478.0f, 798.0f, 12.0f, 102.0f);

    // --- Header ----------------------------------------------------------------------------
    {
        const auto title = Fonts::oswald (62.0f, true, 0.06f);
        const float baseline = 62.0f + (title.getAscent() - title.getDescent()) * 0.5f;
        const float w = drawEngravedAtBaseline (g, "FRAZZLER", title, layout::padX, baseline);
        drawEngravedAtBaseline (g, "CHARACTER COMPRESSOR", Fonts::oswald (17.0f, false, 0.34f),
                                layout::padX + w + 28.0f, baseline);
    }

    // pilot lamp
    {
        const bool on = powerParam->load() > 0.5f;
        const juce::Rectangle<float> lamp (1300.0f, 45.0f, 34.0f, 34.0f);
        juce::Path lp; lp.addEllipse (lamp);
        juce::DropShadow (Colour (0x803c1000), 6, { 2, 4 }).drawForPath (g, lp);
        juce::ColourGradient bezel = radial (Colour (0xfff4f4f4), Colour (0xff555555), { 1311.9f, 55.2f }, 26.0f);
        bezel.addColour (0.45, Colour (0xffa8a8a8));
        g.setGradientFill (bezel);
        g.fillPath (lp);

        const juce::Point<float> jc (1317.0f, 62.0f);
        if (on)
            glowCircle (g, jc, 12.0f, Colour (0xffff461e), 20.0f, 1.0f);
        juce::ColourGradient jewel = on ? radial (Colour (0xffffe2d6), Colour (0xffa01200), { 1315.8f, 60.6f }, 14.0f)
                                        : radial (Colour (0xff8a3426), Colour (0xff2a0703), { 1315.8f, 60.6f }, 14.0f);
        jewel.addColour (on ? 0.4 : 0.6, on ? Colour (0xffff4a1c) : Colour (0xff4a1008));
        g.setGradientFill (jewel);
        g.fillEllipse (1305.0f, 50.0f, 24.0f, 24.0f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (1309.0f, 53.0f, 8.0f, 5.0f);
    }
    {
        const auto f = Fonts::oswald (14.0f, false, 0.14f);
        engraved (g, "ON",  f, { 1300.0f, 30.0f, 82.0f, 20.0f }, juce::Justification::centredRight);
        engraved (g, "OFF", f, { 1300.0f, 74.0f, 82.0f, 20.0f }, juce::Justification::centredRight);
    }

    // divider
    g.setColour (Colour (0x73ffd6b0));
    g.fillRect (layout::padX, 105.0f, layout::contentW, 1.0f);
    g.setColour (Colour (0xff7a2f06));
    g.fillRect (layout::padX, 104.0f, layout::contentW, 2.0f);

    // --- Knob labels and pointers ----------------------------------------------------------
    for (int i = 0; i < 5; ++i)
    {
        const float cx = layout::knobCentreX (i);
        engraved (g, knobs[(size_t) i].name, Fonts::oswald (18.0f, false, 0.16f),
                  { cx - 100.0f, layout::knobTop, 200.0f, 26.0f }, juce::Justification::centred);
        juce::Path tri;
        tri.addTriangle (cx - 7.0f, 160.0f, cx + 7.0f, 160.0f, cx, 170.0f);
        g.setColour (col::inkLight);
        g.fillPath (tri, juce::AffineTransform::translation (0.0f, 1.0f));
        g.setColour (col::ink);
        g.fillPath (tri);
    }

    // --- Section labels --------------------------------------------------------------------
    const auto labelFont = Fonts::oswald (16.0f, false, 0.16f);
    engraved (g, "RATIO", labelFont, { layout::padX, layout::ratioTop, 300.0f, 24.0f }, juce::Justification::centredLeft);
    engraved (g, "DETECTOR", labelFont, { layout::padX, layout::switchesTop, 300.0f, 24.0f }, juce::Justification::centredLeft);
    engraved (g, "CHARACTER", labelFont, { layout::padX + 660.0f + 56.0f, layout::switchesTop, 300.0f, 24.0f },
              juce::Justification::centredLeft);
    engraved (g, "GAIN REDUCTION (dB)", labelFont, { layout::padX, layout::meterTop, 400.0f, 24.0f },
              juce::Justification::centredLeft);
}

void Faceplate::resized()
{
    using namespace layout;

    for (int i = 0; i < 5; ++i)
    {
        const float cx = knobCentreX (i);
        knobs[(size_t) i].slider.setBounds (juce::Rectangle<float> (cx - 115.0f, 176.0f - 23.0f, 230.0f, 230.0f).toNearestInt());
        knobs[(size_t) i].lcd->setBounds (juce::Rectangle<float> (cx - 75.0f, 376.0f, 150.0f, 40.0f).toNearestInt());
    }

    // Ratio row: 8 buttons + LINK (140 wide, 22 extra margin), 14 px gaps
    const float ratioW = (contentW - 140.0f - 22.0f - 14.0f * 8.0f) / 8.0f;
    const float rowY = ratioTop + 32.0f;
    for (int i = 0; i < ratioButtons.size(); ++i)
        ratioButtons[i]->setBounds (juce::Rectangle<float> (padX + (float) i * (ratioW + 14.0f), rowY, ratioW, 78.0f).toNearestInt());
    linkButton->setBounds (juce::Rectangle<float> (padX + contentW - 140.0f, rowY, 140.0f, 78.0f).toNearestInt());

    const float colW = (contentW - 56.0f) / 2.0f;
    const float swY = switchesTop + 32.0f;
    const float detW = (colW - 14.0f * 3.0f) / 4.0f;
    for (int i = 0; i < detectorButtons.size(); ++i)
        detectorButtons[i]->setBounds (juce::Rectangle<float> (padX + (float) i * (detW + 14.0f), swY, detW, 74.0f).toNearestInt());
    const float charW = (colW - 14.0f * 2.0f) / 3.0f;
    const float charX = padX + colW + 56.0f;
    for (int i = 0; i < characterButtons.size(); ++i)
        characterButtons[i]->setBounds (juce::Rectangle<float> (charX + (float) i * (charW + 14.0f), swY, charW, 74.0f).toNearestInt());

    powerSwitch.setBounds (1400, 30, 48, 64);
    meter.setBounds (juce::Rectangle<float> (padX, meterTop + 32.0f, contentW, 74.0f).toNearestInt());
}
} // namespace frazzlerui

// =============================================================================================
FrazzlerAudioProcessorEditor::FrazzlerAudioProcessorEditor (FrazzlerAudioProcessor& p)
    : AudioProcessorEditor (&p), faceplate (p)
{
    addAndMakeVisible (faceplate);
    setResizable (true, true);
    setResizeLimits (frazzlerui::designW / 2, frazzlerui::designH / 2, frazzlerui::designW, frazzlerui::designH);
    getConstrainer()->setFixedAspectRatio ((double) frazzlerui::designW / (double) frazzlerui::designH);
    setSize (1140, 630);
}

void FrazzlerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (frazzlerui::col::bodyBg);
}

void FrazzlerAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) frazzlerui::designW;
    faceplate.setTopLeftPosition (0, 0);
    faceplate.setTransform (juce::AffineTransform::scale (s));
}
