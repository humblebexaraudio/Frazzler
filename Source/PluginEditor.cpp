#include "PluginEditor.h"
#include "BinaryData.h"
#include "BexarLogo.h"

namespace frazzlerui
{
using juce::Colour;
using R = juce::Rectangle<float>;

// =============================================================================================
// Where each live control sits in the faceplate artwork (pixels of the 1688 x 932 image).
namespace geo
{
constexpr float knobRadius = 106.0f;
const juce::Point<float> knobCentre[5] = { { 231, 299 }, { 537, 299 }, { 842, 299 }, { 1149, 297 }, { 1456, 298 } };
const R lcd[5] = { { 142, 411, 179, 44 }, { 454, 412, 168, 43 }, { 759, 412, 164, 43 }, { 1065, 412, 164, 43 }, { 1374, 411, 163, 44 } };

const R ratio[8] = { { 72, 531, 166, 63 }, { 251, 531, 153, 63 }, { 419, 531, 153, 63 }, { 587, 531, 151, 63 },
                     { 753, 531, 150, 63 }, { 918, 531, 158, 63 }, { 1091, 531, 150, 63 }, { 1256, 531, 166, 63 } };
const R link { 1453, 531, 156, 63 };
const float ratioLedX[8] = { 153, 326, 493, 661, 827, 996, 1165, 1333 };
constexpr float linkLedX = 1528, ratioLedY = 517;

const R detector[4] = { { 72, 667, 186, 63 }, { 273, 667, 170, 63 }, { 458, 667, 172, 63 }, { 646, 667, 167, 63 } };
const R character[3] = { { 871, 667, 239, 63 }, { 1126, 667, 231, 63 }, { 1374, 667, 237, 64 } };
const float detectorLedX[4] = { 161, 353, 542, 727 };
const float characterLedX[3] = { 990, 1241, 1491 };
constexpr float switchLedY = 652;

const R meterWell { 82, 801, 1520, 70 };      // inner black well (the copper bezel stays from the artwork)
constexpr float segX0 = 100, segPitch = 62.27f, segW = 56, segY = 812, segH = 19;

const juce::Point<float> lamp { 1450, 66 };
const R finishSelector { 76, 886, 640, 36 };   // bottom left, between the screws
const R brand { 1100, 886, 512, 36 };          // bottom right
const R gate { 744, 886, 400, 36 };            // bottom middle: LED, GATE label, Off/Low/Med/High
const R powerSwitch { 1538, 18, 80, 96 };
}

// =============================================================================================
// Fonts. Oswald is embedded when the build could download it; otherwise system fonts are used.
static juce::Typeface::Ptr systemTypeface (std::initializer_list<std::pair<const char*, const char*>> candidates)
{
    const auto installed = juce::Font::findAllTypefaceNames();
    for (auto& [family, style] : candidates)
        if (installed.contains (family))
            if (auto tf = juce::Font (juce::FontOptions (family, style, 20.0f)).getTypefacePtr())
                return tf;
    return juce::Font (juce::FontOptions (20.0f).withStyle ("Bold")).getTypefacePtr();
}

juce::Font Fonts::numerals (float size)
{
    static juce::Typeface::Ptr tf = []() -> juce::Typeface::Ptr {
#if FRAZZLER_HAS_FONTS
        if (auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::Oswald_ttf, BinaryData::Oswald_ttfSize))
            return t;
#endif
        return systemTypeface ({ { "Avenir Next Condensed", "Demi Bold" }, { "DIN Condensed", "Bold" } });
    }();
    return juce::Font (juce::FontOptions (tf).withPointHeight (size));
}

juce::Font Fonts::label (float size)
{
    static juce::Typeface::Ptr tf = systemTypeface ({ { "Arial", "Bold" }, { "Helvetica Neue", "Bold" },
                                                      { "Helvetica", "Bold" }, { "DejaVu Sans", "Bold" } });
    return juce::Font (juce::FontOptions (tf).withPointHeight (size));
}

// =============================================================================================
static juce::ColourGradient radial (Colour inner, Colour outer, juce::Point<float> centre, float radius)
{
    return juce::ColourGradient (inner, centre, outer, centre.translated (radius, 0.0f), true);
}

static void glow (juce::Graphics& g, juce::Point<float> c, float r, Colour colour, float spread, float alpha)
{
    for (int i = 8; i >= 1; --i)
    {
        const float rr = r + spread * (float) i / 8.0f;
        g.setColour (colour.withAlpha (alpha * 0.22f * (1.0f - (float) i / 9.0f)));
        g.fillEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f);
    }
}

static void glowRect (juce::Graphics& g, R r, float corner, Colour colour, float spread, float alpha)
{
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (colour.withAlpha (alpha * 0.14f * (1.0f - (float) i / 7.0f)));
        g.fillRoundedRectangle (r.expanded (spread * (float) i / 6.0f), corner + spread * (float) i / 6.0f);
    }
}

// Amber glowing text, as on the readouts and lit buttons.
static void glowText (juce::Graphics& g, const juce::String& text, R r, Colour c, bool lit)
{
    if (lit)
    {
        g.setColour (Colour (0xffff8a00).withAlpha (0.16f));
        for (auto o : { juce::Point<float> (-2, 0), { 2, 0 }, { 0, -2 }, { 0, 2 }, { -1.4f, -1.4f }, { 1.4f, 1.4f } })
            g.drawText (text, r.translated (o.x, o.y), juce::Justification::centred, false);
    }
    g.setColour (c);
    g.drawText (text, r, juce::Justification::centred, false);
}

// =============================================================================================
// Lettering on each finish: dark ink on Burnt Orange and Silver, light ink on Gunmetal Blue.
// Lettering on each finish: light on the dark plates (Gunmetal Blue, Burnt Orange, Pecan, Enamel Black),
// dark on the light ones (black on Silver, navy on Glacier Blue, brown on Vintage and Enamel Cream).
static bool lightInk (int finish)
{
    return finish == FrazzlerAudioProcessor::GunmetalBlue || finish == FrazzlerAudioProcessor::BurntOrange
        || finish == FrazzlerAudioProcessor::Pecan || finish == FrazzlerAudioProcessor::EnamelBlack;
}
static Colour inkFor (int finish)
{
    if (lightInk (finish)) return Colour (0xffeeeae4);
    switch (finish)
    {
        case FrazzlerAudioProcessor::Vintage:     return Colour (0xff36220f);
        case FrazzlerAudioProcessor::EnamelCream: return Colour (0xff281c12);
        case FrazzlerAudioProcessor::GlacierBlue: return Colour (0xff0e1e2e);
        default:                                  return Colour (0xff141416);
    }
}
static bool isEnamel (int finish) { return finish == FrazzlerAudioProcessor::EnamelCream || finish == FrazzlerAudioProcessor::EnamelBlack; }
static Colour edgeFor (int finish) { return lightInk (finish) ? Colour (0x99000000) : Colour (0x59ffffff); }

// Finishes in the order they're offered (as on SoftSpoken). Stored values stay the same.
static const int finishOrder[] = { FrazzlerAudioProcessor::Silver, FrazzlerAudioProcessor::GunmetalBlue,
                                   FrazzlerAudioProcessor::BurntOrange, FrazzlerAudioProcessor::Vintage,
                                   FrazzlerAudioProcessor::GlacierBlue, FrazzlerAudioProcessor::Pecan,
                                   FrazzlerAudioProcessor::EnamelCream, FrazzlerAudioProcessor::EnamelBlack };

static void engravedText (juce::Graphics& g, const juce::String& text, const juce::Font& f, R r,
                          juce::Justification j, int finish)
{
    g.setFont (f);
    g.setColour (edgeFor (finish));
    g.drawText (text, r.translated (0.0f, 1.0f), j, false);
    g.setColour (inkFor (finish));
    g.drawText (text, r, j, false);
}

// The colours of each finish's metal, for the selector swatches (top, bottom).
static std::pair<Colour, Colour> swatchFor (int finish)
{
    switch (finish)
    {
        case FrazzlerAudioProcessor::GunmetalBlue: return { Colour (0xff5d7290), Colour (0xff2a3546) };
        case FrazzlerAudioProcessor::Silver:       return { Colour (0xffeceef2), Colour (0xffa4a8ae) };
        case FrazzlerAudioProcessor::Vintage:      return { Colour (0xffe6d4aa), Colour (0xff9c8658) };
        case FrazzlerAudioProcessor::GlacierBlue:  return { Colour (0xffcfe4f2), Colour (0xff86a8c0) };
        case FrazzlerAudioProcessor::Pecan:        return { Colour (0xff8e5a36), Colour (0xff4e2e18) };
        case FrazzlerAudioProcessor::EnamelCream:  return { Colour (0xfff6eedc), Colour (0xffd8c8a6) };
        case FrazzlerAudioProcessor::EnamelBlack:  return { Colour (0xff3a3a3e), Colour (0xff0a0a0c) };
        default:                                   return { Colour (0xffd8661c), Colour (0xff8e3a0c) };
    }
}

// =============================================================================================
KnobLookAndFeel::Metal KnobLookAndFeel::metalFor (int finish)
{
    switch (finish)
    {
        case FrazzlerAudioProcessor::GunmetalBlue: // blued steel
            return { Colour (0xffb4c4d8), Colour (0xff566a82), Colour (0xff121822), Colour (0xffc4d2e4),
                     Colour (0xff324052), Colour (0xff26303c), Colour (0xff080a0e), Colour (0xffdce6f2) };
        case FrazzlerAudioProcessor::Silver:       // brushed aluminium
            return { Colour (0xffececee), Colour (0xff9a9ca2), Colour (0xff34363a), Colour (0xfff2f2f4),
                     Colour (0xff55575c), Colour (0xff3a3c40), Colour (0xff101113), Colour (0xffffffff) };
        case FrazzlerAudioProcessor::Vintage:      // dark polished brass
            return { Colour (0xffe2c27e), Colour (0xff8a6630), Colour (0xff2a1c0a), Colour (0xffeacb88),
                     Colour (0xff5a4018), Colour (0xff3a2a14), Colour (0xff120c04), Colour (0xfff6e2b0) };
        case FrazzlerAudioProcessor::GlacierBlue:  // cool satin aluminium
            return { Colour (0xffe8f0f6), Colour (0xff92a2b0), Colour (0xff2c343c), Colour (0xffeef4f8),
                     Colour (0xff4e5a66), Colour (0xff36404a), Colour (0xff0e1014), Colour (0xffffffff) };
        case FrazzlerAudioProcessor::Pecan:        // dark bronze
            return { Colour (0xffb08460), Colour (0xff6a4830), Colour (0xff22160e), Colour (0xffc09468),
                     Colour (0xff42291a), Colour (0xff342216), Colour (0xff0e0906), Colour (0xffd8b088) };
        case FrazzlerAudioProcessor::EnamelCream:  // polished chrome
        case FrazzlerAudioProcessor::EnamelBlack:
            return { Colour (0xfff6f6f8), Colour (0xffa8aab0), Colour (0xff2a2c30), Colour (0xfffafafc),
                     Colour (0xff5a5c62), Colour (0xff3c3e42), Colour (0xff0c0d0f), Colour (0xffffffff) };
        case FrazzlerAudioProcessor::BurntOrange:
        default:                                   // polished bronze
            return { Colour (0xffc19168), Colour (0xff7a5539), Colour (0xff2b1d14), Colour (0xffd2a070),
                     Colour (0xff4e3220), Colour (0xff3a271a), Colour (0xff120b07), Colour (0xffe0b890) };
    }
}

// =============================================================================================
// Knob: black skirt with cream numbers (turns with the knob), bronze knurled ring, machined
// bronze cap. Drawn on a 232 px grid centred in the slider; radii match the artwork.
void KnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float, float, juce::Slider&)
{
    constexpr float grid = 232.0f;
    const float s = (float) juce::jmin (w, h) / grid;
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::scale (s).translated ((float) x + ((float) w - grid * s) * 0.5f,
                                                                 (float) y + ((float) h - grid * s) * 0.5f));

    const juce::Point<float> c (grid * 0.5f, grid * 0.5f);
    const float rSkirt = geo::knobRadius, rNum = 84.0f, rKnurl = 66.0f, rKnurlIn = 56.5f, rCap = 55.0f;
    const float rot = juce::degreesToRadians (300.0f * pos - 150.0f);
    auto circle = [&] (float r) { return R (c.x - r, c.y - r, r * 2.0f, r * 2.0f); };

    // contact shadow (the artwork already has the long cast shadow)
    juce::Path skirt; skirt.addEllipse (circle (rSkirt));
    juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 6, { 1, 3 }).drawForPath (g, skirt);

    // skirt
    juce::ColourGradient sk = radial (Colour (0xff1d1915), Colour (0xff070605), c.translated (-14.0f, -18.0f), rSkirt * 1.15f);
    sk.addColour (0.7, Colour (0xff131110));
    g.setGradientFill (sk);
    g.fillPath (skirt);
    // outer bevel: warm highlight on the top-left edge, darker bottom-right
    g.setGradientFill (juce::ColourGradient (Colour (0x80a07a5a), c.x - rSkirt, c.y - rSkirt,
                                            Colour (0x10000000), c.x + rSkirt * 0.4f, c.y + rSkirt * 0.4f, false));
    g.drawEllipse (circle (rSkirt - 1.5f), 2.5f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawEllipse (circle (rSkirt), 1.2f);

    // numbers 0..10
    g.setFont (Fonts::numerals (19.0f));
    g.setColour (Colour (0xffeadcc0));
    for (int n = 0; n <= 10; ++n)
    {
        const float a = juce::degreesToRadians (150.0f - 30.0f * (float) n) + rot;
        juce::Graphics::ScopedSaveState ns (g);
        g.addTransform (juce::AffineTransform::rotation (a, c.x, c.y));
        g.drawText (juce::String (n), R (c.x - 16.0f, c.y - rNum - 12.0f, 32.0f, 24.0f), juce::Justification::centred, false);
    }

    // inner shadow where the knurled ring sits in the skirt
    juce::Path ring; ring.addEllipse (circle (rKnurl));
    juce::DropShadow (juce::Colours::black.withAlpha (0.85f), 9, { 2, 4 }).drawForPath (g, ring);

    // knurled ring: dark base with rows of rounded metal ridges
    g.setGradientFill (radial (metal.ringIn, metal.ringOut, c, rKnurl));
    g.fillPath (ring);
    constexpr int ridges = 72;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = rot + juce::MathConstants<float>::twoPi * (float) i / (float) ridges;
        // lit from the top left: brighter ridges facing the light
        const float facing = 0.5f + 0.5f * std::cos (a + juce::degreesToRadians (45.0f));
        const Colour ridge = metal.ridgeDark.interpolatedWith (metal.ridgeLit, facing);
        juce::Path p;
        p.addRoundedRectangle (-1.7f, -rKnurl + 1.5f, 3.4f, rKnurl - rKnurlIn - 2.5f, 1.6f);
        g.setColour (ridge);
        g.fillPath (p, juce::AffineTransform::rotation (a).translated (c));
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (circle (rKnurl), 1.0f);

    // cap: machined metal, lit from the top left
    juce::Path cap; cap.addEllipse (circle (rCap));
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 5, { 1, 2 }).drawForPath (g, cap);
    juce::ColourGradient cg (metal.capHi, c.x - rCap * 0.7f, c.y - rCap * 0.8f,
                             metal.capLo, c.x + rCap * 0.7f, c.y + rCap * 0.8f, false);
    cg.addColour (0.45, metal.capMid);
    g.setGradientFill (cg);
    g.fillPath (cap);
    // concentric machining rings (fixed: a turned cap looks the same at any angle)
    for (float r = 2.0f; r < rCap - 1.0f; r += 1.6f)
    {
        g.setColour ((int) (r * 10.0f) % 3 == 0 ? Colour (0x14ffffff) : Colour (0x12000000));
        g.drawEllipse (circle (r), 0.8f);
    }
    // radial sheen
    g.setGradientFill (radial (Colour (0x55ffe2c0), Colour (0x00ffe2c0), c.translated (-rCap * 0.35f, -rCap * 0.4f), rCap * 0.9f));
    g.fillPath (cap);
    g.setGradientFill (radial (Colour (0x00000000), Colour (0x66000000), c.translated (-rCap * 0.15f, -rCap * 0.2f), rCap * 1.2f));
    g.fillPath (cap);
    // cap rim
    g.setColour (Colour (0xff1a110b));
    g.drawEllipse (circle (rCap), 1.6f);
    g.setGradientFill (juce::ColourGradient (metal.rimLight.withAlpha (0.56f), c.x - rCap, c.y - rCap,
                                            metal.rimLight.withAlpha (0.0f), c.x, c.y, false));
    g.drawEllipse (circle (rCap - 1.4f), 1.0f);
}

// =============================================================================================
void Lcd::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff050302));
    g.fillRoundedRectangle (r, 5.0f);
    g.setGradientFill (juce::ColourGradient (Colour (0xff120d0a), 0.0f, r.getY(), Colour (0xff1b1410), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r.reduced (1.5f), 4.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.9f), 0.0f, r.getY(),
                                            juce::Colours::transparentBlack, 0.0f, r.getY() + 10.0f, false));
    g.fillRoundedRectangle (r.reduced (1.5f), 4.0f);
    g.setColour (Colour (0x55c08a5a));
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);

    const bool on = powerParam->load() > 0.5f;
    g.setFont (Fonts::label (21.0f));
    glowText (g, slider.getTextFromValue (slider.getValue()), r.translated (0.0f, 1.0f),
              on ? Colour (0xffffb21e) : Colour (0xff4a3420), on);
}

// =============================================================================================
PanelButton::PanelButton (const juce::String& name, bool isGreen, std::atomic<float>* power)
    : juce::Button (name), green (isGreen), powerParam (power)
{
}

void PanelButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const bool pressed = getToggleState();
    const bool lit = pressed && powerParam->load() > 0.5f;
    const auto outer = getLocalBounds().toFloat();
    const float corner = 7.0f;

    // dark surround (covers the artwork's button completely)
    g.setColour (Colour (0xff0a0705));
    g.fillRoundedRectangle (outer, corner);

    auto face = outer.reduced (3.0f);
    if (pressed || down)
        face = face.translated (0.0f, 1.0f);

    if (lit)
        glowRect (g, face, corner, green ? Colour (0xff3cff7a) : Colour (0xffff9a1a), 4.0f, 0.5f);

    juce::ColourGradient fill = pressed
        ? juce::ColourGradient (Colour (0xff15100d), 0.0f, face.getY(), Colour (0xff221a15), 0.0f, face.getBottom(), false)
        : juce::ColourGradient (Colour (0xff3a2f28), 0.0f, face.getY(), Colour (0xff1c1612), 0.0f, face.getBottom(), false);
    if (! pressed)
        fill.addColour (0.5, Colour (0xff2a221d));
    g.setGradientFill (fill);
    g.fillRoundedRectangle (face, corner - 2.0f);

    // subtle grain
    juce::Random rng ((juce::int64) getName().hashCode());
    for (int i = 0; i < 40; ++i)
    {
        g.setColour (rng.nextBool() ? Colour (0x08ffffff) : Colour (0x0c000000));
        const float yy = face.getY() + 3.0f + rng.nextFloat() * (face.getHeight() - 6.0f);
        const float xx = face.getX() + 4.0f + rng.nextFloat() * (face.getWidth() - 30.0f);
        g.fillRect (xx, yy, 6.0f + rng.nextFloat() * 22.0f, 1.0f);
    }

    if (pressed)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.75f), 0.0f, face.getY(),
                                                juce::Colours::transparentBlack, 0.0f, face.getY() + 12.0f, false));
        g.fillRoundedRectangle (face, corner - 2.0f);
    }
    else
    {
        g.setColour (Colour (0x30ffe0c0));
        g.drawLine (face.getX() + 6.0f, face.getY() + 1.0f, face.getRight() - 6.0f, face.getY() + 1.0f, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawLine (face.getX() + 6.0f, face.getBottom() - 1.0f, face.getRight() - 6.0f, face.getBottom() - 1.0f, 1.5f);
    }
    if (highlighted && ! pressed)
    {
        g.setColour (Colour (0x0affe0c0));
        g.fillRoundedRectangle (face, corner - 2.0f);
    }
    g.setColour (Colour (0xff080504));
    g.drawRoundedRectangle (face, corner - 2.0f, 1.2f);

    g.setFont (Fonts::label (22.0f));
    const Colour textCol = lit ? (green ? Colour (0xff7dffa6) : Colour (0xffffb21e))
                               : (pressed ? Colour (0xffb79a74) : Colour (0xffe6dccb));
    glowText (g, getButtonText(), face.translated (0.0f, 1.0f), textCol, lit);

    if (hasKeyboardFocus (true))
    {
        g.setColour (Colour (0xfffff0d8));
        g.drawRoundedRectangle (outer.expanded (2.0f), corner + 2.0f, 2.0f);
    }
}

// =============================================================================================
void MiniButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const bool on = getToggleState();
    const bool lit = on && powerParam->load() > 0.5f;
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    if (down) r = r.translated (0.0f, 1.0f);

    juce::Path p; p.addRoundedRectangle (r, 5.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 4, { 0, 2 }).drawForPath (g, p);
    g.setGradientFill (on ? juce::ColourGradient (Colour (0xff15100d), 0.0f, r.getY(), Colour (0xff221a15), 0.0f, r.getBottom(), false)
                          : juce::ColourGradient (Colour (0xff3a2f28), 0.0f, r.getY(), Colour (0xff1c1612), 0.0f, r.getBottom(), false));
    g.fillPath (p);
    if (highlighted && ! on) { g.setColour (Colour (0x0affe0c0)); g.fillPath (p); }
    g.setColour (Colour (0xff080504));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    // LED dot
    const juce::Point<float> c (r.getX() + 11.0f, r.getCentreY());
    if (lit) glow (g, c, 3.0f, Colour (0xffffa020), 6.0f, 1.0f);
    g.setColour (lit ? Colour (0xffffc23a) : Colour (0xff3a2a20));
    g.fillEllipse (c.x - 3.2f, c.y - 3.2f, 6.4f, 6.4f);

    g.setFont (Fonts::label (13.0f));
    g.setColour (lit ? Colour (0xffffb21e) : (on ? Colour (0xffb79a74) : Colour (0xffe6dccb)));
    g.drawText (getButtonText(), r.withTrimmedLeft (16.0f), juce::Justification::centred, false);
}

// =============================================================================================
void Led::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const bool on = isLit();

    if (kind == Kind::red)
    {
        // Pilot lamp: chrome bezel with a red jewel
        constexpr float rb = 25.0f, rj = 17.0f;
        juce::Path bez; bez.addEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);
        juce::DropShadow (Colour (0x99200800), 8, { 2, 5 }).drawForPath (g, bez);
        if (on) glow (g, c, rb, Colour (0xffff3010), 34.0f, 1.0f);
        juce::ColourGradient bg = radial (Colour (0xfff0e8e2), Colour (0xff4a3a34), c.translated (-9, -10), rb * 1.6f);
        bg.addColour (0.45, Colour (0xffa59490));
        g.setGradientFill (bg);
        g.fillPath (bez);
        g.setColour (Colour (0xff2a1a14));
        g.drawEllipse (c.x - rj - 2, c.y - rj - 2, (rj + 2) * 2, (rj + 2) * 2, 2.0f);
        juce::ColourGradient jw = on ? radial (Colour (0xfffff2a0), Colour (0xff9a0c00), c.translated (-2, -2), rj * 1.1f)
                                     : radial (Colour (0xff8a3020), Colour (0xff2a0602), c.translated (-3, -4), rj * 1.2f);
        jw.addColour (on ? 0.35 : 0.5, on ? Colour (0xffff3a10) : Colour (0xff4a0e06));
        g.setGradientFill (jw);
        g.fillEllipse (c.x - rj, c.y - rj, rj * 2, rj * 2);
        g.setColour (juce::Colours::white.withAlpha (on ? 0.6f : 0.35f));
        g.fillEllipse (c.x - rj * 0.55f, c.y - rj * 0.7f, rj * 0.55f, rj * 0.35f);
        return;
    }

    constexpr float rb = 10.5f, r = 7.5f;
    // bezel (also hides the artwork's LED)
    g.setGradientFill (radial (Colour (0xff3a2a20), Colour (0xff0c0806), c.translated (-3, -3), rb * 1.4f));
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);
    g.setColour (Colour (0x40ffd0a0));
    g.drawEllipse (c.x - rb + 0.5f, c.y - rb + 1.0f, rb * 2 - 1, rb * 2 - 1, 0.8f);

    if (on)
    {
        const bool gr = kind == Kind::green;
        glow (g, c, r, gr ? Colour (0xff40ff80) : Colour (0xffffa020), 14.0f, 1.0f);
        juce::ColourGradient b = radial (gr ? Colour (0xffe8ffe8) : Colour (0xfffff6c8),
                                         gr ? Colour (0xff0c8a38) : Colour (0xffd86a00), c.translated (-1.5f, -2.0f), r * 1.2f);
        b.addColour (0.4, gr ? Colour (0xff5cff8c) : Colour (0xffffc23a));
        g.setGradientFill (b);
    }
    else
    {
        g.setGradientFill (radial (Colour (0xff4a3a32), Colour (0xff120c09), c.translated (-2.0f, -2.5f), r * 1.3f));
    }
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.55f : 0.25f));
    g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.7f, r * 0.7f, r * 0.45f);
}

// =============================================================================================
void PowerSwitch::paintButton (juce::Graphics& g, bool, bool)
{
    // 80 x 96 box; nut centred at (40, 48)
    const bool on = getToggleState();
    const juce::Point<float> c (40.0f, 48.0f);

    juce::Path nut; nut.addEllipse (c.x - 28, c.y - 28, 56, 56);
    juce::DropShadow (Colour (0xa0200800), 10, { 3, 7 }).drawForPath (g, nut);
    juce::ColourGradient ng = radial (Colour (0xffd8ccc4), Colour (0xff3a2e28), c.translated (-10, -12), 46.0f);
    ng.addColour (0.5, Colour (0xff8a7c74));
    g.setGradientFill (ng);
    g.fillPath (nut);
    // stepped rings
    g.setColour (Colour (0xff2a201b));
    g.drawEllipse (c.x - 22, c.y - 22, 44, 44, 2.0f);
    g.setGradientFill (radial (Colour (0xffb0a49c), Colour (0xff2a201c), c.translated (-6, -7), 28.0f));
    g.fillEllipse (c.x - 19, c.y - 19, 38, 38);
    g.setGradientFill (radial (Colour (0xff2e2622), Colour (0xff050302), c.translated (-2, -2), 14.0f));
    g.fillEllipse (c.x - 11, c.y - 11, 22, 22);

    // bat handle, pivoting at the centre: up = on, down = off
    const auto t = juce::AffineTransform::rotation (on ? 0.0f : juce::MathConstants<float>::pi, c.x, c.y);
    juce::Path shaft, ball;
    shaft.startNewSubPath (c.x - 7.0f, c.y);
    shaft.lineTo (c.x - 4.5f, c.y - 34.0f);
    shaft.lineTo (c.x + 4.5f, c.y - 34.0f);
    shaft.lineTo (c.x + 7.0f, c.y);
    shaft.closeSubPath();
    ball.addEllipse (c.x - 8.5f, c.y - 44.0f, 17.0f, 17.0f);
    juce::Path both; both.addPath (shaft); both.addPath (ball); both.applyTransform (t);
    juce::DropShadow (Colour (0xb0200800), 5, { 4, 6 }).drawForPath (g, both);

    juce::Graphics::ScopedSaveState st (g);
    g.addTransform (t);
    juce::ColourGradient sg (Colour (0xff5a4e48), c.x - 7.0f, 0.0f, Colour (0xff4a3e38), c.x + 7.0f, 0.0f, false);
    sg.addColour (0.35, Colour (0xfff2ebe6));
    sg.addColour (0.6, Colour (0xffb8aca6));
    g.setGradientFill (sg);
    g.fillPath (shaft);
    juce::ColourGradient bg = radial (juce::Colours::white, Colour (0xff5a4e48), { c.x - 3.0f, c.y - 39.0f }, 13.0f);
    bg.addColour (0.45, Colour (0xffc8beb8));
    g.setGradientFill (bg);
    g.fillPath (ball);
}

// =============================================================================================
// FINISH label, eight small round swatches, then the name of the current finish.
juce::Rectangle<float> FinishSelector::pillBounds (int slot) const
{
    constexpr float labelW = 84.0f, d = 20.0f, pitch = 29.0f;
    return { labelW + (float) slot * pitch, 8.0f, d, d };
}

void FinishSelector::paint (juce::Graphics& g)
{
    engravedText (g, "FINISH", Fonts::label (15.0f).withExtraKerningFactor (0.12f),
                  { 0.0f, 0.0f, 82.0f, 36.0f }, juce::Justification::centredLeft, selected);

    for (int slot = 0; slot < FrazzlerAudioProcessor::NumFinishes; ++slot)
    {
        const int f = finishOrder[slot];
        const auto r = pillBounds (slot);
        const auto c = r.getCentre();
        const bool on = f == selected;
        juce::Path p; p.addEllipse (r);
        juce::DropShadow (juce::Colours::black.withAlpha (0.55f), 4, { 0, 2 }).drawForPath (g, p);
        if (on)
            glow (g, c, r.getWidth() * 0.5f, Colour (0xffffa020), 6.0f, 1.0f);

        auto [top, bottom] = swatchFor (f);
        g.setGradientFill (juce::ColourGradient (top, c.x, r.getY(), bottom, c.x, r.getBottom(), false));
        g.fillPath (p);
        if (isEnamel (f))
        {
            // glossy: a bright curved reflection near the top
            g.setGradientFill (radial (juce::Colours::white.withAlpha (0.65f), juce::Colours::white.withAlpha (0.0f),
                                       c.translated (-3.0f, -4.5f), r.getWidth() * 0.42f));
            g.fillEllipse (r.reduced (2.0f));
        }
        else
        {
            juce::Graphics::ScopedSaveState st (g);       // brushed streaks
            g.reduceClipRegion (p);
            juce::Random rng (f + 7);
            for (int k = 0; k < 7; ++k)
            {
                g.setColour (rng.nextBool() ? Colour (0x1affffff) : Colour (0x14000000));
                g.fillRect (r.getX() + rng.nextFloat() * r.getWidth() * 0.5f, r.getY() + 2.0f + rng.nextFloat() * (r.getHeight() - 4.0f),
                            4.0f + rng.nextFloat() * 10.0f, 1.0f);
            }
            g.setGradientFill (radial (juce::Colours::white.withAlpha (0.28f), juce::Colours::white.withAlpha (0.0f),
                                       c.translated (-3.0f, -4.0f), r.getWidth() * 0.5f));
            g.fillEllipse (r);
        }

        if (on)
        {
            g.setColour (Colour (0xffffb21e));
            g.drawEllipse (r.expanded (2.5f), 2.0f);
        }
        g.setColour (Colour (0xdd0a0705));
        g.drawEllipse (r.reduced (0.5f), 1.0f);
    }

    const float nameX = pillBounds (FrazzlerAudioProcessor::NumFinishes - 1).getRight() + 14.0f;
    engravedText (g, FrazzlerAudioProcessor::finishNames()[selected].toUpperCase(),
                  Fonts::label (13.0f).withExtraKerningFactor (0.06f),
                  { nameX, 0.0f, (float) getWidth() - nameX, 36.0f }, juce::Justification::centredLeft, selected);
}

void FinishSelector::mouseUp (const juce::MouseEvent& e)
{
    for (int slot = 0; slot < FrazzlerAudioProcessor::NumFinishes; ++slot)
        if (pillBounds (slot).expanded (4.0f).contains (e.position) && onSelect != nullptr)
            onSelect (finishOrder[slot]);
}

// =============================================================================================
void GainReductionMeter::setValue (float grDb)
{
    const float prev = shown;
    shown = grDb > shown ? shown + (grDb - shown) * 0.6f : shown + (grDb - shown) * 0.15f;
    const bool p = powerParam->load() > 0.5f;
    if (std::abs (prev - shown) > 0.01f || p != lastPower)
    {
        lastPower = p;
        repaint();
    }
}

void GainReductionMeter::paint (juce::Graphics& g)
{
    // local coordinates are the artwork's, offset by the well's top-left
    const auto well = getLocalBounds().toFloat();
    const auto ox = geo::meterWell.getX(), oy = geo::meterWell.getY();
    g.setColour (Colour (0xff0b0603));
    g.fillRoundedRectangle (well, 9.0f);
    g.setGradientFill (juce::ColourGradient (Colour (0xff000000), 0.0f, 0.0f, Colour (0x00000000), 0.0f, 14.0f, false));
    g.fillRoundedRectangle (well, 9.0f);

    const bool power = powerParam->load() > 0.5f;
    for (int i = 0; i < 24; ++i)
    {
        const Colour c = i < 10 ? Colour (0xffffae1a) : (i < 18 ? Colour (0xffff6a14) : Colour (0xffff3a24));
        const R r (geo::segX0 + (float) i * geo::segPitch - ox, geo::segY - oy, geo::segW, geo::segH);
        const bool on = power && (float) i < shown;
        if (on)
        {
            glowRect (g, r, 3.0f, c, 7.0f, 0.9f);
            g.setColour (c);
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.4f).reduced (2.0f, 1.0f), 2.0f);
        }
        else
        {
            g.setColour (c.withAlpha (0.10f));
            g.fillRoundedRectangle (r, 3.0f);
        }
    }

    g.setFont (Fonts::label (17.0f));
    g.setColour (Colour (0xffeadcc4));
    for (int db : { 0, 3, 6, 10, 15, 20, 24 })
    {
        const float x = (db < 24 ? geo::segX0 + (float) db * geo::segPitch
                                 : geo::segX0 + 23.0f * geo::segPitch + geo::segW) - ox;
        const auto just = db == 0 ? juce::Justification::centredLeft
                        : db == 24 ? juce::Justification::centredRight : juce::Justification::centred;
        const float left = db == 0 ? x + 1.0f : (db == 24 ? x - 40.0f : x - 20.0f);
        g.drawText (juce::String (db), R (left, 841.0f - oy, 40.0f, 22.0f), just, false);
    }
}

// =============================================================================================
Faceplate::Faceplate (FrazzlerAudioProcessor& p)
    : proc (p), powerParam (p.apvts.getRawParameterValue ("power")), meter (powerParam)
{
    setFinish (proc.getFinish());

    const char* ids[] = { "input", "attack", "release", "output", "mix" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setLookAndFeel (&knobLnf);
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        k.slider.setRotaryParameters (juce::degreesToRadians (-150.0f), juce::degreesToRadians (150.0f), true);
        k.slider.setMouseDragSensitivity (240);
        k.slider.setTitle (juce::String (ids[i]).toUpperCase());
        addAndMakeVisible (k.slider);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
        if (auto* param = proc.apvts.getParameter (ids[i]))
            k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

        k.lcd = std::make_unique<Lcd> (k.slider, powerParam);
        addAndMakeVisible (*k.lcd);
        auto* lcd = k.lcd.get();
        k.slider.onValueChange = [lcd] { lcd->repaint(); };
    }

    addChoiceButtons (ratioButtons, "ratio", FrazzlerAudioProcessor::ratioNames());
    addChoiceButtons (detectorButtons, "detector", { "NORMAL", "HP", "BAND", "HP+BAND" });
    addChoiceButtons (characterButtons, "character", { "CLEAN", "DIST 2", "DIST 3" });

    linkButton = std::make_unique<PanelButton> ("LINK", true, powerParam);
    linkButton->setClickingTogglesState (true);
    addAndMakeVisible (*linkButton);
    linkAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "link", *linkButton);

    for (auto* b : ratioButtons)     addLed (Led::Kind::amber, *b);
    addLed (Led::Kind::green, *linkButton);
    for (auto* b : detectorButtons)  addLed (Led::Kind::amber, *b);
    for (auto* b : characterButtons) addLed (Led::Kind::amber, *b);

    auto* power = powerParam;
    pilotLamp = std::make_unique<Led> (Led::Kind::red, [power] { return power->load() > 0.5f; });
    addAndMakeVisible (*pilotLamp);

    powerSwitch.setTitle ("Power");
    addAndMakeVisible (powerSwitch);
    powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "power", powerSwitch);

    addAndMakeVisible (meter);

    finishSelector.setTitle ("Faceplate finish");
    finishSelector.setSelected (finish);
    finishSelector.onSelect = [this] (int f)
    {
        proc.setFinish (f);
        setFinish (f);
    };
    addAndMakeVisible (finishSelector);

    {   // noise gate: Off / Low / Med / High
        auto* param = proc.apvts.getParameter ("gate");
        const auto& names = FrazzlerAudioProcessor::gateNames();
        for (int i = 0; i < names.size(); ++i)
        {
            auto* b = gateButtons.add (new MiniButton (names[i], powerParam));
            b->setTitle ("Noise gate " + names[i]);
            b->onClick = [param, i]
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
                param->endChangeGesture();
            };
            addAndMakeVisible (b);
        }
        auto* gateDb = &proc.gateDb;   // 'power' is the pointer set up for the pilot lamp above
        gateLed = std::make_unique<Led> (Led::Kind::amber, [power, gateDb] { return power->load() > 0.5f && gateDb->load() < -3.0f; });
        addAndMakeVisible (*gateLed);
    }

    setSize (designW, designH);
    timerCallback();
    for (auto* l : leds) l->repaint();
    startTimerHz (30);
}

Faceplate::~Faceplate()
{
    stopTimer();
    for (auto& k : knobs)
        k.slider.setLookAndFeel (nullptr);
}

void Faceplate::addChoiceButtons (juce::OwnedArray<PanelButton>& buttons, const juce::String& paramId,
                                  const juce::StringArray& names)
{
    auto* param = proc.apvts.getParameter (paramId);
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new PanelButton (names[i], false, powerParam));
        b->onClick = [param, i]
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
            param->endChangeGesture();
        };
        addAndMakeVisible (b);
    }
}

void Faceplate::addLed (Led::Kind kind, juce::Button& button)
{
    auto* power = powerParam;
    auto* b = &button;
    auto* led = leds.add (new Led (kind, [b, power] { return b->getToggleState() && power->load() > 0.5f; }));
    addAndMakeVisible (led);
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
    {
        const int g = (int) proc.apvts.getRawParameterValue ("gate")->load();
        for (int i = 0; i < gateButtons.size(); ++i)
            if (gateButtons[i]->getToggleState() != (i == g))
                gateButtons[i]->setToggleState (i == g, juce::dontSendNotification);
    }

    const bool power = powerParam->load() > 0.5f;
    if (power != lastPower)
    {
        lastPower = power;
        for (auto& k : knobs) k.lcd->repaint();
        for (auto* b : ratioButtons) b->repaint();
        for (auto* b : detectorButtons) b->repaint();
        for (auto* b : characterButtons) b->repaint();
        linkButton->repaint();
        for (auto* b : gateButtons) b->repaint();
    }
    if (proc.getFinish() != finish)
        setFinish (proc.getFinish());
    for (auto* l : leds) l->refresh();
    gateLed->refresh();
    pilotLamp->refresh();
    meter.setValue (proc.gainReductionDb.load());
}

void Faceplate::setFinish (int f)
{
    if (f == finish)
        return;
    finish = f;
    switch (f)
    {
        case FrazzlerAudioProcessor::GunmetalBlue: background = juce::ImageCache::getFromMemory (BinaryData::gunmetal_jpg, BinaryData::gunmetal_jpgSize); break;
        case FrazzlerAudioProcessor::Silver:    background = juce::ImageCache::getFromMemory (BinaryData::silver_jpg, BinaryData::silver_jpgSize); break;
        case FrazzlerAudioProcessor::Vintage:   background = juce::ImageCache::getFromMemory (BinaryData::vintage_jpg, BinaryData::vintage_jpgSize); break;
        case FrazzlerAudioProcessor::GlacierBlue: background = juce::ImageCache::getFromMemory (BinaryData::glacier_jpg, BinaryData::glacier_jpgSize); break;
        case FrazzlerAudioProcessor::Pecan:       background = juce::ImageCache::getFromMemory (BinaryData::pecan_jpg,   BinaryData::pecan_jpgSize);   break;
        case FrazzlerAudioProcessor::EnamelCream: background = juce::ImageCache::getFromMemory (BinaryData::cream_jpg,   BinaryData::cream_jpgSize);   break;
        case FrazzlerAudioProcessor::EnamelBlack: background = juce::ImageCache::getFromMemory (BinaryData::black_jpg,   BinaryData::black_jpgSize);   break;
        default:                                background = juce::ImageCache::getFromMemory (BinaryData::orange_jpg, BinaryData::orange_jpgSize); break;
    }
    knobLnf.metal = KnobLookAndFeel::metalFor (f);
    finishSelector.setSelected (f);
    repaint();
    for (auto& k : knobs)
        k.slider.repaint();
}

// Right-click anywhere on the faceplate (or click the FRAZZLER logo) to choose the finish.
void Faceplate::mouseDown (const juce::MouseEvent& e)
{
    const R logo (70, 25, 430, 80);
    if (e.mods.isPopupMenu() || logo.contains (e.position))
        showFinishMenu();
}

void Faceplate::showFinishMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("Faceplate finish");
    const auto& names = FrazzlerAudioProcessor::finishNames();
    for (int f : finishOrder)
        m.addItem (f + 1, names[f], true, f == finish);

    juce::Component::SafePointer<Faceplate> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                     [safe] (int result)
                     {
                         if (safe == nullptr || result <= 0)
                             return;
                         safe->proc.setFinish (result - 1);
                         safe->setFinish (result - 1);
                     });
}

void Faceplate::paint (juce::Graphics& g)
{
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    else
        g.fillAll (Colour (0xffb64c12));

    // The faceplates are clean metal, so the panel draws the controls' shadows itself.
    const auto shadow = juce::Colours::black;

    for (auto c : geo::knobCentre)            // knobs: long soft cast shadow + contact shadow
    {
        juce::Path p; p.addEllipse (c.x - geo::knobRadius, c.y - geo::knobRadius, geo::knobRadius * 2, geo::knobRadius * 2);
        juce::DropShadow (shadow.withAlpha (0.45f), 26, { 9, 16 }).drawForPath (g, p);
        juce::DropShadow (shadow.withAlpha (0.35f), 8, { 2, 5 }).drawForPath (g, p);
    }

    auto raised = [&] (R r, float corner)     // buttons
    {
        juce::Path p; p.addRoundedRectangle (r, corner);
        juce::DropShadow (shadow.withAlpha (0.45f), 12, { 0, 7 }).drawForPath (g, p);
        juce::DropShadow (shadow.withAlpha (0.35f), 3, { 0, 2 }).drawForPath (g, p);
    };
    for (auto& r : geo::ratio)     raised (r, 7.0f);
    raised (geo::link, 7.0f);
    for (auto& r : geo::detector)  raised (r, 7.0f);
    for (auto& r : geo::character) raised (r, 7.0f);

    auto recessed = [&] (R r, float corner)   // readouts and meter: set into the plate
    {
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawRoundedRectangle (r.translated (0.0f, 1.5f).expanded (1.0f), corner + 1.0f, 1.2f);
        g.setColour (shadow.withAlpha (0.45f));
        g.drawRoundedRectangle (r.translated (0.0f, -1.0f).expanded (1.0f), corner + 1.0f, 1.2f);
    };
    for (auto& r : geo::lcd) recessed (r.expanded (1.0f), 5.0f);

    // meter bezel: a darker frame around the well
    const R bezel (73, 794, 1538, 83);
    recessed (bezel, 11.0f);
    g.setColour (shadow.withAlpha (0.55f));
    g.fillRoundedRectangle (bezel, 11.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.10f), 0.0f, bezel.getY(),
                                            juce::Colours::white.withAlpha (0.0f), 0.0f, bezel.getBottom(), false));
    g.fillRoundedRectangle (bezel, 11.0f);

    {
        // [bear] HUMBLE BEXAR AUDIO: cream-outline bear on Gunmetal Blue and Polished Enamel Black
        const auto brandFont = Fonts::label (17.0f).withExtraKerningFactor (0.22f);
        const bool darkFinish = finish == FrazzlerAudioProcessor::GunmetalBlue || finish == FrazzlerAudioProcessor::EnamelBlack;
        const auto textArea = bexar::drawBearBeforeLabel (g, "HUMBLE BEXAR AUDIO", brandFont, geo::brand,
                                                          juce::Justification::centredRight, darkFinish);
        engravedText (g, "HUMBLE BEXAR AUDIO", brandFont, textArea, juce::Justification::centredRight, finish);
    }
    engravedText (g, "GATE", Fonts::label (15.0f).withExtraKerningFactor (0.12f),
                  { geo::gate.getX() + 30.0f, geo::gate.getY(), 64.0f, 36.0f }, juce::Justification::centredLeft, finish);
}

void Faceplate::resized()
{
    for (int i = 0; i < 5; ++i)
    {
        const auto c = geo::knobCentre[i];
        knobs[(size_t) i].slider.setBounds (R (c.x - 116.0f, c.y - 116.0f, 232.0f, 232.0f).toNearestInt());
        knobs[(size_t) i].lcd->setBounds (geo::lcd[i].expanded (1.0f).toNearestInt());
    }

    for (int i = 0; i < 8; ++i) ratioButtons[i]->setBounds (geo::ratio[i].expanded (1.0f).toNearestInt());
    linkButton->setBounds (geo::link.expanded (1.0f).toNearestInt());
    for (int i = 0; i < 4; ++i) detectorButtons[i]->setBounds (geo::detector[i].expanded (1.0f).toNearestInt());
    for (int i = 0; i < 3; ++i) characterButtons[i]->setBounds (geo::character[i].expanded (1.0f).toNearestInt());

    auto ledAt = [] (float x, float y) { return R (x - 22.0f, y - 22.0f, 44.0f, 44.0f).toNearestInt(); };
    int n = 0;
    for (int i = 0; i < 8; ++i) leds[n++]->setBounds (ledAt (geo::ratioLedX[i], geo::ratioLedY));
    leds[n++]->setBounds (ledAt (geo::linkLedX, geo::ratioLedY));
    for (int i = 0; i < 4; ++i) leds[n++]->setBounds (ledAt (geo::detectorLedX[i], geo::switchLedY));
    for (int i = 0; i < 3; ++i) leds[n++]->setBounds (ledAt (geo::characterLedX[i], geo::switchLedY));

    pilotLamp->setBounds (R (geo::lamp.x - 70.0f, geo::lamp.y - 60.0f, 140.0f, 120.0f).toNearestInt());
    powerSwitch.setBounds (geo::powerSwitch.toNearestInt());
    meter.setBounds (geo::meterWell.toNearestInt());
    finishSelector.setBounds (geo::finishSelector.toNearestInt());
    gateLed->setBounds (R (geo::gate.getX() + 12.0f - 22.0f, geo::gate.getCentreY() - 22.0f, 44.0f, 44.0f).toNearestInt());
    for (int i = 0; i < gateButtons.size(); ++i)
        gateButtons[i]->setBounds (R (geo::gate.getX() + 96.0f + (float) i * 74.0f, geo::gate.getY() + 5.0f, 68.0f, 26.0f).toNearestInt());

    // the LEDs sit above the buttons so their glow isn't clipped
    for (auto* l : leds) l->toFront (false);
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
    setSize (1266, 699);
}

void FrazzlerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1714));
}

void FrazzlerAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) frazzlerui::designW;
    faceplate.setTopLeftPosition (0, 0);
    faceplate.setTransform (juce::AffineTransform::scale (s));
}
