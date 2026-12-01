/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
#include "Look.h"
#include "BinaryData.h"
#include <map>

namespace pkui
{
/* the fonts and the tag: plain pointers, made when first drawn and freed when the last editor closes. Never function
 * statics: those are freed while the host unloads the DLL, under Windows' loader lock (PROPHET 67's lesson) */
struct Store
{
    juce::Typeface::Ptr t[4];
    juce::Image tag;
    std::map<int, juce::Image> coat;     /* the powder coat's tile, per pixel density */
};
static Store *store = nullptr;
static Store &get()
{
    if (store == nullptr)
    {
        store = new Store();
        store->t[0] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
        store->t[1] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        store->t[2] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansExtraBold_ttf, BinaryData::FiraSansExtraBold_ttfSize);
        store->t[3] = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
        store->tag = juce::ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
    }
    return *store;
}
UiResources::~UiResources()
{
    /* (the last editor closed: the fonts, the coat and the tag let go here, on the message thread, never when the
     * host unloads the plugin: on Windows that runs under the loader's lock, and freeing fonts there hung FL Studio) */
    delete store;
    store = nullptr;
    juce::Typeface::clearTypefaceCache();
    juce::ImageCache::releaseUnusedImages();
}

juce::Font font(Face f, float height) { return juce::Font(juce::FontOptions(get().t[(int)f]).withHeight(height)); }

float textWidth(const juce::Font &f, const juce::String &t)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText(f, t, 0.0f, 0.0f);
    return ga.getBoundingBox(0, -1, true).getWidth();
}

Look::Look()
{
    using namespace juce;
    setColour(ResizableWindow::backgroundColourId, col::panel);
    setColour(PopupMenu::backgroundColourId, col::menuBg);
    setColour(PopupMenu::textColourId, col::legend);
    setColour(PopupMenu::highlightedBackgroundColourId, col::blue);
    setColour(PopupMenu::highlightedTextColourId, Colours::white);
    setColour(PopupMenu::headerTextColourId, col::dim);
    setColour(AlertWindow::backgroundColourId, col::menuBg);
    setColour(AlertWindow::textColourId, col::legend);
    setColour(AlertWindow::outlineColourId, col::blue);
    setColour(TextEditor::backgroundColourId, col::menuBg.brighter(0.15f));
    setColour(TextEditor::textColourId, col::legend);
    setColour(TextEditor::outlineColourId, col::dim);
    setColour(TextEditor::focusedOutlineColourId, col::blue);
    setColour(TextButton::buttonColourId, col::rubberTop);
    setColour(TextButton::textColourOffId, col::btnText);
    setColour(TextButton::textColourOnId, col::btnText);
}

juce::Typeface::Ptr Look::getTypefaceForFont(const juce::Font &) { return get().t[0]; }

void Look::drawPopupMenuBackground(juce::Graphics &g, int w, int h)
{
    g.fillAll(findColour(juce::PopupMenu::backgroundColourId));
    g.setColour(col::blue.withAlpha(0.7f));
    g.drawRect(0, 0, w, h, 1);
}

/* ------------------------------------------------------------------------------- the knob --- */
/* The Peak's knob seen from above: white dots round it, a black rubber skirt with fine ribs, and on top a brushed
 * aluminium cap (spun: its sheen in two opposite arcs), the black line cut into it */
void drawKnob(juce::Graphics &g, juce::Rectangle<float> r, bool bipolar, bool endless, bool big)
{
    using namespace juce;
    const float d = jmin(r.getWidth(), r.getHeight()), R = d * 0.5f;
    const Point<float> c = r.getCentre();
    const float a0 = -2.45f, a1 = 2.45f;
    if (!endless) {                      /* the dots */
        g.setColour(col::legend.withAlpha(0.92f));
        int n = big ? 15 : 11;
        for (int i = 0; i < n; i++) {
            float a = a0 + (a1 - a0) * (float)i / (float)(n - 1);
            float s = (bipolar && i == n / 2) ? d * 0.05f : d * 0.034f;
            g.fillEllipse(Rectangle<float>(s, s).withCentre(c.getPointOnCircumference(R * 0.95f, a)));
        }
    }
    const float rs = R * 0.80f;          /* the skirt */
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.7f), c.x, c.y + rs * 0.25f, Colours::transparentBlack, c.x,
                                     c.y + rs * 1.45f, true));
    g.fillEllipse(Rectangle<float>(rs * 2.6f, rs * 2.6f).withCentre(c.translated(rs * 0.06f, rs * 0.2f)));
    g.setColour(Colour(0xff0a0a0b));
    g.fillEllipse(Rectangle<float>(rs * 2.0f, rs * 2.0f).withCentre(c));
    const int ribs = big ? 48 : 36;
    for (int i = 0; i < ribs; i++) {
        float a = MathConstants<float>::twoPi * (float)i / (float)ribs;
        float lit = 0.5f + 0.5f * std::cos(a + 2.2f);
        g.setColour(Colours::white.withAlpha(0.03f + 0.09f * lit));
        g.drawLine(Line<float>(c.getPointOnCircumference(rs * 0.84f, a), c.getPointOnCircumference(rs * 0.99f, a)),
                   jmax(0.8f, d * 0.016f));
    }
    g.setColour(Colours::white.withAlpha(0.10f));
    g.drawEllipse(Rectangle<float>(rs * 2.0f, rs * 2.0f).withCentre(c).reduced(0.5f), 0.8f);
    /* the cap */
    const float rc = rs * 0.70f;
    auto cap = Rectangle<float>(rc * 2.0f, rc * 2.0f).withCentre(c);
    g.setColour(Colour(0xff9da1a5));
    g.fillEllipse(cap);
    const int slices = 64;
    for (int i = 0; i < slices; i++) {
        float a = MathConstants<float>::twoPi * (float)i / (float)slices, a2 = a + MathConstants<float>::twoPi / (float)slices + 0.01f;
        float k = 0.5f + 0.5f * std::cos(2.0f * (a + 0.7f));
        float v = 0.55f + 0.42f * std::pow(k, 2.2f);
        Path p;
        p.addPieSegment(cap, a, a2, 0.0f);
        g.setColour(Colour::fromFloatRGBA(v, v, v * 1.015f, 1.0f));
        g.fillPath(p);
    }
    Random rnd(big ? 77 : 11);
    for (int i = 0; i < 26; i++) {       /* the spun lines */
        float rr = rc * (0.15f + 0.83f * rnd.nextFloat());
        g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.05f + 0.05f * rnd.nextFloat()));
        g.drawEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c), 0.5f);
    }
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.25f), c.x - rc * 0.6f, c.y - rc * 0.7f, Colours::transparentWhite,
                                     c.x + rc * 0.2f, c.y + rc * 0.2f, false));
    g.fillEllipse(cap);
    g.setColour(Colours::black.withAlpha(0.55f));
    g.drawEllipse(cap, 1.0f);
}

void drawKnobPointer(juce::Graphics &g, juce::Rectangle<float> r, float pos, bool endless)
{
    using namespace juce;
    const float d = jmin(r.getWidth(), r.getHeight()), rc = d * 0.5f * 0.80f * 0.70f;
    const Point<float> c = r.getCentre();
    const float ang = endless ? pos * MathConstants<float>::twoPi : -2.45f + pos * 4.9f;
    auto p0 = c.getPointOnCircumference(rc * 0.35f, ang), p1 = c.getPointOnCircumference(rc * 1.0f, ang);
    g.setColour(Colour(0xff111111));
    g.drawLine({p0, p1}, jmax(1.6f, d * 0.05f));
}

/* ---------------------------------------------------------------------------- the button --- */
void drawButton(juce::Graphics &g, juce::Rectangle<float> r, BtnStyle s, bool on, bool down, bool over)
{
    using namespace juce;
    g.setColour(col::shadow.withAlpha(0.45f));     /* its shadow on the panel */
    g.fillRoundedRectangle(r.translated(0.8f, 2.0f).expanded(0.8f), 4.0f);
    auto face = r.translated(0.0f, down ? 0.8f : 0.0f);
    if (s == BtnStyle::pale) {
        if (on) {                                         /* lit from behind: amber */
            g.setGradientFill(ColourGradient(Colour(0xffffa020).withAlpha(0.45f), face.getCentreX(), face.getCentreY(), Colour(0x00ffa020),
                                             face.getRight() + face.getWidth() * 0.4f, face.getCentreY(), true));
            g.fillEllipse(face.expanded(face.getWidth() * 0.45f, face.getHeight() * 1.0f));
            g.setGradientFill(ColourGradient(Colour(0xfffff0c8), face.getCentreX(), face.getCentreY(), Colour(0xffffa62a), face.getRight(), face.getBottom(), true));
        } else
            g.setGradientFill(ColourGradient(Colour(0xfffbf6ea), face.getX(), face.getY(), Colour(0xffd9cfbb), face.getX(), face.getBottom(), false));
        g.fillRoundedRectangle(face, 4.0f);
        g.setColour(col::edge.withAlpha(0.55f));
        g.drawRoundedRectangle(face, 4.0f, 1.0f);
        g.setColour(Colours::white.withAlpha(0.7f));
        g.drawLine(face.getX() + 3.0f, face.getY() + 1.2f, face.getRight() - 3.0f, face.getY() + 1.2f, 1.0f);
    } else {                                              /* rubber */
        g.setGradientFill(ColourGradient(col::rubberTop, face.getX(), face.getY(), col::rubberBot, face.getX(), face.getBottom(), false));
        g.fillRoundedRectangle(face, 4.0f);
        g.setColour(Colours::white.withAlpha(0.2f));
        g.drawLine(face.getX() + 3.0f, face.getY() + 1.2f, face.getRight() - 3.0f, face.getY() + 1.2f, 1.0f);
        g.setColour(col::edge.withAlpha(0.7f));
        g.drawRoundedRectangle(face, 4.0f, 1.0f);
    }
    if (over && !down) {
        g.setColour(Colours::white.withAlpha(0.12f));
        g.fillRoundedRectangle(face, 4.0f);
    }
}

/* a round jewel LED in a dark brown bezel: amber when lit (w: the old pill's width; the jewel is smaller and round) */
void drawLed(juce::Graphics &g, juce::Point<float> c, float w, float level)
{
    using namespace juce;
    level = jlimit(0.0f, 1.0f, level);
    const float d = w * 0.52f;
    auto body = Rectangle<float>(d, d).withCentre(c);
    if (level > 0.02f) {
        g.setGradientFill(ColourGradient(Colour(0xffffa020).withAlpha(0.5f * level), c.x, c.y, Colour(0x00ffa020), c.x + d * 1.6f, c.y, true));
        g.fillEllipse(Rectangle<float>(d * 3.2f, d * 3.2f).withCentre(c));
    }
    g.setColour(Colour(0xff2a1d12));
    g.fillEllipse(body.expanded(1.6f));
    g.setGradientFill(ColourGradient(Colour(0xff6b4a2a).interpolatedWith(Colour(0xfffff0b0), level), c.x - d * 0.2f, c.y - d * 0.25f,
                                     Colour(0xff3a2412).interpolatedWith(Colour(0xffff8a10), level), c.x + d * 0.3f, c.y + d * 0.4f, true));
    g.fillEllipse(body);
    g.setColour(Colours::white.withAlpha(0.25f + 0.4f * level));
    g.fillEllipse(Rectangle<float>(d * 0.32f, d * 0.24f).withCentre(c.translated(-d * 0.18f, -d * 0.2f)));
}

/* ---------------------------------------------------------------------------- the slider --- */
void drawSliderBack(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    float cx = r.getCentreX();
    g.setColour(col::legend.withAlpha(0.8f));        /* the scale: dots on one side, a long line every fifth */
    const int n = 11;
    float top = r.getY() + 8.0f, bot = r.getBottom() - 8.0f;
    for (int i = 0; i < n; i++) {
        float y = top + (bot - top) * (float)i / (float)(n - 1);
        if (i % 5 == 0)
            g.fillRect(Rectangle<float>(cx - 26.0f, y - 0.8f, 14.0f, 1.6f));
        else
            g.fillEllipse(Rectangle<float>(3.2f, 3.2f).withCentre({cx - 18.0f, y}));
        g.fillEllipse(Rectangle<float>(2.4f, 2.4f).withCentre({cx + 17.0f, y}));
    }
    auto slot = Rectangle<float>(6.0f, r.getHeight() - 4.0f).withCentre(r.getCentre());
    g.setColour(col::coatHi.withAlpha(0.25f));
    g.fillRoundedRectangle(slot.expanded(2.0f).translated(0.6f, 0.8f), 3.5f);
    g.setColour(col::edge);
    g.fillRoundedRectangle(slot.expanded(1.5f), 3.0f);
    g.setColour(col::edge.brighter(0.4f));
    g.fillRoundedRectangle(slot.withWidth(1.2f).translated(4.0f, 0.0f), 0.5f);
}
void drawSliderCap(juce::Graphics &g, juce::Rectangle<float> r, float pos)
{
    using namespace juce;
    float top = r.getY() + 8.0f, bot = r.getBottom() - 8.0f;
    float y = bot - (bot - top) * jlimit(0.0f, 1.0f, pos);
    auto cap = Rectangle<float>(30.0f, 20.0f).withCentre({r.getCentreX(), y});
    g.setColour(col::shadow.withAlpha(0.5f));
    g.fillRoundedRectangle(cap.translated(1.2f, 4.0f).expanded(1.0f), 4.0f);
    g.setGradientFill(ColourGradient(col::knob.brighter(0.25f), cap.getX(), cap.getY(), col::knob.darker(0.25f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle(cap, 4.0f);
    g.setColour(col::edge.withAlpha(0.6f));
    g.drawRoundedRectangle(cap, 4.0f, 1.0f);
    g.setColour(col::blue);
    g.fillRect(cap.reduced(5.0f, 0.0f).withHeight(2.2f).withY(cap.getCentreY() - 1.1f));
    g.setColour(Colours::white.withAlpha(0.6f));
    g.drawLine(cap.getX() + 4.0f, cap.getY() + 1.2f, cap.getRight() - 4.0f, cap.getY() + 1.2f, 1.0f);
}

/* ------------------------------------------------------------------- sections and the face --- */
void drawLegend(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float size, juce::Justification j)
{
    g.setColour(col::legend);
    g.setFont(font(Face::label, size));
    g.drawFittedText(t, r.toNearestInt(), j, 2, 0.8f);
}

void drawSection(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &title, bool arrow, bool zoom)
{
    using namespace juce;
    /* a field a shade deeper than the panel, a fine brown line round it, rounded; the name on a terracotta tab */
    g.setColour(col::shadow.withAlpha(0.08f));
    g.fillRoundedRectangle(r.reduced(1.0f), 5.0f);
    g.setColour(col::edge.withAlpha(0.45f));
    g.drawRoundedRectangle(r.reduced(1.0f), 5.0f, 1.1f);
    g.setColour(col::blue);
    g.fillRoundedRectangle(r.reduced(1.0f).withHeight(3.0f), 1.5f);
    g.setColour(col::legend);
    g.setFont(font(Face::title, 17.0f));
    g.drawText(title, r.withTrimmedTop(6.0f).withTrimmedLeft(7.0f).withHeight(20.0f), Justification::centredLeft, false);
    if (arrow) {
        Path p;
        float x = r.getRight() - 16.0f, y = r.getY() + 9.0f;
        p.addTriangle(x, y, x, y + 12.0f, x + 10.0f, y + 6.0f);
        g.setColour(col::blue);
        g.fillPath(p);
    }
    if (zoom && title.isNotEmpty()) {   /* a small magnifier after the name: a click on either shows the section large */
        auto t = sectionTab(r, title);
        const Point<float> c(t.getRight() - 8.0f, t.getCentreY() - 1.0f);
        g.setColour(col::legend.withAlpha(0.55f));
        g.drawEllipse(Rectangle<float>(8.0f, 8.0f).withCentre(c), 1.5f);
        g.drawLine(c.x + 2.9f, c.y + 2.9f, c.x + 5.6f, c.y + 5.6f, 2.0f);
    }
}

juce::Rectangle<float> sectionTab(juce::Rectangle<float> r, const juce::String &title)
{
    using namespace juce;
    GlyphArrangement ga;
    ga.addLineOfText(font(Face::title, 17.0f), title, 0.0f, 0.0f);
    float w = ga.getBoundingBox(0, -1, true).getWidth();
    auto t = Rectangle<float>(r.getX() + 3.0f, r.getY() + 5.0f, w + 30.0f, 22.0f);
    if (t.getRight() > r.getRight() - 2.0f)   /* (a narrow section: the magnifier in its corner, under the name) */
        t = Rectangle<float>(r.getX() + 3.0f, r.getY() + 5.0f, r.getWidth() - 5.0f, 42.0f);
    return t;
}

/* ---------------------------------------------------------------------------------- the coat --- */
/* The panel's finish: a cream textured powder coat on steel, a dense, even field of tiny round bumps,
 * each about a panel unit across and lit from the upper left (a bright crown, a dark foot), the pigment's own grain
 * between them: at arm's length a soft matte black metal, close up a fine pebbling. Made at the pixel density it is
 * shown at (an 8K screen gets its own), kept per density, tiling seamlessly. */
static juce::Image makeCoat(float sc)
{
    using namespace juce;
    const int T = 512;
    std::vector<float> h((size_t)(T * T), 0.0f);
    Random rnd(7719);
    const float spacing = jmax(1.6f, 1.05f * sc);
    const int n = (int)((float)T / spacing);
    const float cell = (float)T / (float)n;
    for (int gy = 0; gy < n; gy++)
        for (int gx = 0; gx < n; gx++) {
            float cx = ((float)gx + 0.2f + 0.6f * rnd.nextFloat()) * cell, cy = ((float)gy + 0.2f + 0.6f * rnd.nextFloat()) * cell;
            float rad = cell * (0.42f + 0.18f * rnd.nextFloat()), amp = 0.7f + 0.5f * rnd.nextFloat();
            int x0 = (int)std::floor(cx - rad * 1.8f), x1 = (int)std::ceil(cx + rad * 1.8f);
            int y0 = (int)std::floor(cy - rad * 1.8f), y1 = (int)std::ceil(cy + rad * 1.8f);
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    float dx = ((float)x - cx) / rad, dy = ((float)y - cy) / rad, e = dx * dx + dy * dy;
                    if (e < 3.2f)
                        h[(size_t)(((y % T + T) % T) * T + ((x % T + T) % T))] += amp * std::exp(-e);
                }
        }
    Image im(Image::ARGB, T, T, true);
    Image::BitmapData bd(im, Image::BitmapData::writeOnly);
    const float LX = -0.55f, LY = -0.68f, LZ = 0.48f, ln = std::sqrt(LX * LX + LY * LY + LZ * LZ);
    const float lx = LX / ln, ly = LY / ln, lz = LZ / ln, k = 0.9f;
    const float soft = jlimit(0.55f, 1.0f, sc * 0.5f);   /* (at one pixel a unit the bumps are pixels: quieter) */
    for (int y = 0; y < T; y++)
        for (int x = 0; x < T; x++) {
            float dx = h[(size_t)(y * T + (x + 1) % T)] - h[(size_t)(y * T + (x + T - 1) % T)];
            float dy = h[(size_t)(((y + 1) % T) * T + x)] - h[(size_t)(((y + T - 1) % T) * T + x)];
            float nx = -dx * k, ny = -dy * k, nl = std::sqrt(nx * nx + ny * ny + 1.0f);
            float v = (nx * lx + ny * ly + lz) / nl - lz + (rnd.nextFloat() - 0.5f) * 0.05f;
            Colour c = v > 0.0f ? col::coatHi.withAlpha(soft * jmin(col::coatHiA, v * 0.5f)) : col::coatLo.withAlpha(soft * jmin(col::coatLoA, -v * 0.8f));
            bd.setPixelColour(x, y, c);
        }
    return im;
}

void drawPanelFace(juce::Graphics &g, juce::Rectangle<float> r, float sc)
{
    using namespace juce;
    /* the coat's cream, a little warmer and cooler in large soft patches (the coat thicker and thinner) */
    g.setColour(col::panel);
    g.fillRect(r);
    Random rnd(1923);
    for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 30000.0f); i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        float s = 40.0f + rnd.nextFloat() * 180.0f;
        Colour c = rnd.nextFloat() < 0.5f ? col::warm : col::cool;
        ColourGradient cg(c.withAlpha(0.08f), x, y, c.withAlpha(0.0f), x + s, y, true);
        g.setGradientFill(cg);
        g.fillEllipse(x - s, y - s, s * 2.0f, s * 2.0f);
    }
    /* the coat, at this density */
    {
        auto &cache = get().coat;
        int key = jlimit(4, 32, (int)std::lround(sc * 4.0f));
        auto it = cache.find(key);
        if (it == cache.end())
            it = cache.emplace(key, makeCoat((float)key / 4.0f)).first;
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(r.toNearestInt());
        float k = 4.0f / (float)key;
        g.setFillType(FillType(it->second, AffineTransform::scale(k).translated(r.getX(), r.getY())));
        g.fillRect(r);
    }
    /* the light across the sheet: a lamp above the upper left, its glow seen only there; darker toward the lower right */
    g.setGradientFill(ColourGradient(Colour(0x00ffffff), r.getX(), r.getY(), col::shadow.withAlpha(col::shadeA), r.getRight(),
                                     r.getBottom(), false));
    g.fillRect(r);
    {
        const float lx = r.getX() + r.getWidth() * 0.27f, ly = r.getY() + r.getHeight() * 0.18f;
        ColourGradient lamp(col::glow.withAlpha(col::lampA), lx, ly, col::glow.withAlpha(0.0f), lx + r.getWidth() * 0.22f, ly, true);
        g.setGradientFill(lamp);
        g.fillEllipse(lx - r.getWidth() * 0.22f, ly - r.getWidth() * 0.12f, r.getWidth() * 0.44f, r.getWidth() * 0.24f);
    }
}

/* A few years of use, over the print: gentle. */
/* A few years of use, over the print: the coat rubbed glossy round the knobs played most, light scuffs, fine
 * scratches (most along the hand's way across the panel), a few chips at the edges, the print worn thin in pin-holes.
 * Gentle: a cared-for instrument, not a relic. px: one screen pixel in panel units (hairlines a pixel wide). Fixed
 * seeds: the same panel every time. */
void drawWear(juce::Graphics &g, juce::Rectangle<float> r, float px, const std::vector<juce::Point<float>> &played)
{
    using namespace juce;
    Random rnd(4242);
    auto P = [&](float mx, float my) { return Point<float>(r.getX() + mx * r.getWidth(), r.getY() + my * r.getHeight()); };
    /* round the knobs played most: the coat polished in a ring, fine circular scratches from the fingers */
    for (auto c : played) {
        float rr = 30.0f + rnd.nextFloat() * 8.0f;
        ColourGradient cg(Colours::white.withAlpha(0.0f), c.x, c.y, Colours::white.withAlpha(0.0f), c.x + rr * 1.6f, c.y, true);
        cg.addColour(0.62, col::coatHi.withAlpha(0.02f + 0.02f * rnd.nextFloat()));
        g.setGradientFill(cg);
        g.fillEllipse(Rectangle<float>(rr * 3.2f, rr * 3.2f).withCentre(c));
        for (int k = 0; k < 26; k++) {
            float a0 = rnd.nextFloat() * 6.283f, len = 0.3f + rnd.nextFloat() * 1.1f, rad = rr * (0.85f + rnd.nextFloat() * 0.6f);
            Path p;
            p.addCentredArc(c.x, c.y, rad, rad, 0.0f, a0, a0 + len, true);
            g.setColour(col::coatHi.withAlpha(0.04f + 0.05f * rnd.nextFloat()));
            g.strokePath(p, PathStrokeType(px));
        }
    }
    /* light scuffs */
    for (int i = 0; i < 9; i++) {
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        float w = 30.0f + rnd.nextFloat() * 120.0f, h = w * (0.2f + rnd.nextFloat() * 0.3f), ang = rnd.nextFloat() * 3.14f;
        Graphics::ScopedSaveState s(g);
        g.addTransform(AffineTransform::rotation(ang, c.x, c.y));
        float a = 0.025f + 0.04f * rnd.nextFloat();
        g.setGradientFill(ColourGradient(col::legend.interpolatedWith(col::panel, 0.5f).withAlpha(a), c.x, c.y, col::legend.interpolatedWith(col::panel, 0.5f).withAlpha(0.0f), c.x + w * 0.5f, c.y, true));
        g.fillEllipse(c.x - w * 0.5f, c.y - h * 0.5f, w, h);
        for (int k = 0; k < 10; k++) {
            float yy = c.y + (rnd.nextFloat() - 0.5f) * h * 0.8f, xx = c.x + (rnd.nextFloat() - 0.5f) * w * 0.6f;
            g.setColour(col::legend.interpolatedWith(col::panel, 0.5f).withAlpha(a * 0.9f));
            g.drawLine(xx - w * 0.2f, yy, xx + w * 0.2f, yy, px);
        }
    }
    /* fine scratches: a groove's shadow and its lit lip */
    for (int i = 0; i < 260; i++) {
        auto a = P(rnd.nextFloat(), rnd.nextFloat());
        float len = rnd.nextFloat() < 0.85f ? 4.0f + rnd.nextFloat() * 30.0f : 30.0f + rnd.nextFloat() * 120.0f;
        float ang = rnd.nextFloat() < 0.6f ? -0.3f + rnd.nextFloat() * 0.6f : rnd.nextFloat() * 3.14f;
        auto b = a + Point<float>(std::cos(ang), std::sin(ang)) * len;
        Path p;
        p.startNewSubPath(a);
        p.quadraticTo((a + b) * 0.5f + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * len * 0.15f, b);
        float w = px * (1.0f + rnd.nextFloat() * 0.6f);
        PathStrokeType st(w, PathStrokeType::curved, PathStrokeType::rounded);
        g.setColour(col::coatLo.withAlpha(0.18f));
        g.strokePath(p, st, AffineTransform::translation(w * 0.7f, w * 0.7f));
        g.setColour(col::coatHi.withAlpha(len > 50.0f ? 0.06f + 0.05f * rnd.nextFloat() : 0.10f + 0.12f * rnd.nextFloat()));
        g.strokePath(p, st);
    }
    /* a few chips at the edges, bare steel with a dark lip */
    for (int i = 0; i < 12; i++) {
        float t = rnd.nextFloat();
        int side = rnd.nextInt(2);
        Point<float> c = side == 0 ? P(t, 0.0f) : P(t, 1.0f);
        c.y += (side == 0 ? 1.0f : -1.0f) * rnd.nextFloat() * 3.0f;
        Path chip;
        int n = 7 + rnd.nextInt(4);
        float s = 0.6f + rnd.nextFloat() * rnd.nextFloat() * 2.0f;
        for (int k = 0; k < n; k++) {
            float a = (float)k / (float)n * 6.283f;
            auto q = c + Point<float>(std::cos(a), std::sin(a)) * s * (0.45f + rnd.nextFloat() * 0.7f);
            if (k)
                chip.lineTo(q);
            else
                chip.startNewSubPath(q);
        }
        chip.closeSubPath();
        g.setColour(Colours::black.withAlpha(0.5f));
        g.strokePath(chip, PathStrokeType(px * 1.4f));
        g.setGradientFill(ColourGradient(Colour(0xffc8c9c4), c.x - s, c.y - s, Colour(0xff626360), c.x + s, c.y + s, false));
        g.fillPath(chip);
    }
    /* the print worn: pin-holes of the coat over it */
    const int n = (int)(r.getWidth() * r.getHeight() * 0.0025f / jmax(0.25f, px));
    for (int i = 0; i < n; i++) {
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        float s = px * (0.8f + rnd.nextFloat() * 1.4f);
        g.setColour(col::panel.withAlpha(0.5f + 0.5f * rnd.nextFloat()));
        g.fillEllipse(c.x, c.y, s, s * (0.6f + rnd.nextFloat() * 0.8f));
    }
}

void drawWood(juce::Graphics &g, juce::Rectangle<float> r, int seed)
{
    using namespace juce;
    ColourGradient base(col::woodA, r.getX(), 0.0f, col::woodD, r.getRight(), 0.0f, false);
    base.addColour(0.35, col::woodB);
    base.addColour(0.7, col::woodC);
    g.setGradientFill(base);
    g.fillRect(r);
    Random rnd(seed);
    for (int i = 0; i < 34; i++) {
        float x0 = r.getX() + rnd.nextFloat() * r.getWidth(), amp = 1.0f + rnd.nextFloat() * 3.5f,
              f = 0.004f + rnd.nextFloat() * 0.01f, ph = rnd.nextFloat() * 6.28f;
        Path p;
        p.startNewSubPath(x0, r.getY());
        for (float y = r.getY(); y <= r.getBottom(); y += 12.0f)
            p.lineTo(x0 + amp * std::sin(y * f + ph) + 1.2f * std::sin(y * f * 3.7f + ph * 2.0f), y);
        bool dark = rnd.nextFloat() < 0.7f;
        g.setColour(dark ? col::grainDark.withAlpha(0.16f + 0.2f * rnd.nextFloat())
                         : col::grainLight.withAlpha(0.10f + 0.12f * rnd.nextFloat()));
        g.strokePath(p, PathStrokeType(0.5f + rnd.nextFloat() * 1.6f));
    }
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), r.getX(), 0.0f, Colours::transparentWhite, r.getX() + r.getWidth() * 0.3f, 0.0f, false));
    g.fillRect(r);
}

void drawMetalCheek(juce::Graphics &g, juce::Rectangle<float> r, int seed)
{
    using namespace juce;
    Random rnd(seed);
    /* the metal: a cool grey, lighter where the lamp (upper left) catches it */
    ColourGradient base(Colour(0xff8c9096), r.getX(), r.getY(), Colour(0xff4a4e55), r.getX(), r.getBottom(), false);
    base.addColour(0.18, Colour(0xffb4b8bd));
    base.addColour(0.55, Colour(0xff767a80));
    g.setGradientFill(base);
    g.fillRect(r);
    /* the brushing: fine lines along the cheek, each a little lighter or darker */
    for (int i = 0; i < (int)(r.getWidth() * 3.0f); i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth();
        float y0 = r.getY() + rnd.nextFloat() * r.getHeight() * 0.3f, y1 = y0 + r.getHeight() * (0.4f + 0.6f * rnd.nextFloat());
        g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.03f + 0.06f * rnd.nextFloat()));
        g.drawLine(x, y0, x + (rnd.nextFloat() - 0.5f) * 0.6f, jmin(y1, r.getBottom()), 0.5f + rnd.nextFloat() * 0.6f);
    }
    /* the light across it: a soft vertical sheen */
    ColourGradient sheen(Colours::white.withAlpha(0.0f), r.getX(), 0.0f, Colours::white.withAlpha(0.0f), r.getRight(), 0.0f, false);
    sheen.addColour(0.35, Colours::white.withAlpha(0.16f));
    g.setGradientFill(sheen);
    g.fillRect(r);
    /* the bevelled edges */
    g.setColour(Colours::white.withAlpha(0.35f));
    g.fillRect(r.withWidth(1.2f));
    g.setColour(Colours::black.withAlpha(0.45f));
    g.fillRect(r.withLeft(r.getRight() - 1.4f));
    g.setColour(Colours::white.withAlpha(0.22f));
    g.fillRect(r.withHeight(1.0f));
    g.setColour(Colours::black.withAlpha(0.4f));
    g.fillRect(r.withTop(r.getBottom() - 1.2f));
    /* two screws, near the top and the bottom, their slots at odd angles */
    for (float fy : {0.06f, 0.94f}) {
        const Point<float> c(r.getCentreX(), r.getY() + r.getHeight() * fy);
        const float rr = jmin(7.0f, r.getWidth() * 0.2f);
        g.setColour(Colours::black.withAlpha(0.45f));
        g.fillEllipse(Rectangle<float>(rr * 2.3f, rr * 2.3f).withCentre(c.translated(0.6f, 1.0f)));
        g.setGradientFill(ColourGradient(Colour(0xffe4e6e8), c.x - rr, c.y - rr, Colour(0xff5c6066), c.x + rr, c.y + rr, false));
        g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c));
        g.setColour(Colours::black.withAlpha(0.5f));
        g.drawEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c), 0.7f);
        const float a = rnd.nextFloat() * 3.14f;
        auto d = Point<float>(std::cos(a), std::sin(a)) * rr * 0.8f;
        g.setColour(Colour(0xff26292d));
        g.drawLine(Line<float>(c - d, c + d), rr * 0.32f);
        g.setColour(Colours::white.withAlpha(0.3f));
        g.drawLine(Line<float>(c - d, c + d).withShortenedStart(0.5f), 0.5f);
    }
}

void drawTag(juce::Graphics &g, juce::Rectangle<float> r)
{
    const juce::Image &tag = get().tag;
    if (tag.isNull())
        return;
    auto fit = juce::RectanglePlacement(juce::RectanglePlacement::centred).appliedTo(tag.getBounds().toFloat(), r);
    g.setColour(col::legend);
    g.drawImage(tag, fit, juce::RectanglePlacement::stretchToFit, true);
}

void drawSym(juce::Graphics &g, Sym s, juce::Rectangle<float> r, float thick)
{
    using namespace juce;
    Path p;
    float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), ym = r.getCentreY(), w = r.getWidth();
    switch (s) {
    case Sym::sine:
        p.startNewSubPath(x0, ym);
        for (int i = 1; i <= 16; i++)
            p.lineTo(x0 + w * (float)i / 16.0f, ym - (y1 - y0) * 0.5f * std::sin((float)i / 16.0f * 6.2832f));
        break;
    case Sym::tri:
        p.startNewSubPath(x0, y1);
        p.lineTo(x0 + w * 0.5f, y0);
        p.lineTo(x1, y1);
        break;
    case Sym::saw:
        p.startNewSubPath(x0, y1);
        p.lineTo(x1, y0);
        p.lineTo(x1, y1);
        break;
    case Sym::rampDown:
        p.startNewSubPath(x0, y1);
        p.lineTo(x0, y0);
        p.lineTo(x1, y1);
        break;
    case Sym::square:
        p.startNewSubPath(x0, y1);
        p.lineTo(x0, y0);
        p.lineTo(x0 + w * 0.5f, y0);
        p.lineTo(x0 + w * 0.5f, y1);
        p.lineTo(x1, y1);
        p.lineTo(x1, y0);
        break;
    case Sym::sh:
        p.startNewSubPath(x0, ym);
        p.lineTo(x0 + w * 0.25f, ym);
        p.lineTo(x0 + w * 0.25f, y0);
        p.lineTo(x0 + w * 0.5f, y0);
        p.lineTo(x0 + w * 0.5f, y1);
        p.lineTo(x0 + w * 0.75f, y1);
        p.lineTo(x0 + w * 0.75f, ym);
        p.lineTo(x1, ym);
        break;
    }
    g.setColour(col::legend);
    g.strokePath(p, PathStrokeType(thick, PathStrokeType::mitered, PathStrokeType::square));
}

/* ------------------------------------------------------------------------------- the themes --- */
const char *themeName(int t)
{
    static const char *const N[NTHEME] = {"Petrol", "Aluminium", "Midnight", "Olive"};
    return N[juce::jlimit(0, NTHEME - 1, t)];
}

void setTheme(int t)
{
    using juce::Colour;
    using namespace col;
    const Colour walnut[4] = {Colour(0xff4a2412), Colour(0xff7a3e1f), Colour(0xff653319), Colour(0xff3c1d0f)};
    auto wood = [](const Colour *w) { woodA = w[0]; woodB = w[1]; woodC = w[2]; woodD = w[3]; };
    wood(walnut);
    grainDark = Colour(0xff200d05);
    grainLight = Colour(0xffa86a40);
    led = Colour(0xffffa21a);
    oledBg = Colour(0xff160d07);
    oled = Colour(0xffffb43c);
    oledDim = Colour(0xff8a5a26);
    glow = Colour(0xfffffcf2);
    coatHi = Colour(0xffffffff);
    coatLo = Colour(0xff000000);
    switch (juce::jlimit(0, NTHEME - 1, t)) {
    case 0:   /* deep petrol, cream print, mustard bars, cream knobs with a dark line */
        panel = Colour(0xff1d4b52); legend = Colour(0xfff1e8d6); dim = Colour(0xff9fb8b8); blue = Colour(0xffe8a33a);
        knob = Colour(0xffe6d9bd); knobLine = Colour(0xff2a2620); rubberTop = Colour(0xff2f646b); rubberBot = Colour(0xff183b40);
        btnText = legend; edge = Colour(0xff0c1f22); shadow = Colour(0xff041012); warm = Colour(0xff25585f); cool = Colour(0xff153a40);
        menuBg = Colour(0xff163b40); coatHiA = 0.10f; coatLoA = 0.40f; lampA = 0.10f; shadeA = 0.28f;
        break;
    case 1: { /* light aluminium grey, black print, signal red bars, black knobs with a white line, light oak */
        panel = Colour(0xffc9cccd); legend = Colour(0xff1b1c1e); dim = Colour(0xff5d6164); blue = Colour(0xffd8382b);
        knob = Colour(0xff2a2b2d); knobLine = Colour(0xfff4f4f2); rubberTop = Colour(0xffe9ebec); rubberBot = Colour(0xffb7bbbe);
        btnText = legend; edge = Colour(0xff3a3d40); shadow = Colour(0xff1a1c1e); warm = Colour(0xffd3d5d6); cool = Colour(0xffbfc3c5);
        menuBg = Colour(0xffe4e6e7); coatHiA = 0.22f; coatLoA = 0.14f; lampA = 0.22f; shadeA = 0.14f;
        const Colour oak[4] = {Colour(0xffa0703e), Colour(0xffc99a5e), Colour(0xffb5844c), Colour(0xff8a5d30)};
        wood(oak);
        grainDark = Colour(0xff5a3412);
        grainLight = Colour(0xffe8c08a);
        break;
    }
    case 2:   /* midnight blue, warm white print, gold bars, black knobs with a gold line */
        panel = Colour(0xff1e263d); legend = Colour(0xffece7da); dim = Colour(0xff98a0b4); blue = Colour(0xffdcae3c);
        knob = Colour(0xff1c1c20); knobLine = Colour(0xffdcae3c); rubberTop = Colour(0xff2e3854); rubberBot = Colour(0xff171d2e);
        btnText = legend; edge = Colour(0xff0b0f1a); shadow = Colour(0xff05070d); warm = Colour(0xff252e48); cool = Colour(0xff161d30);
        menuBg = Colour(0xff1a2136); coatHiA = 0.09f; coatLoA = 0.42f; lampA = 0.09f; shadeA = 0.28f;
        break;
    default:  /* olive drab, cream print, orange bars, black knobs with a white line */
        panel = Colour(0xff565c40); legend = Colour(0xfff1ecd8); dim = Colour(0xffb7b99c); blue = Colour(0xffe8702a);
        knob = Colour(0xff222220); knobLine = Colour(0xfff1ecd8); rubberTop = Colour(0xff6b7151); rubberBot = Colour(0xff3d422c);
        btnText = legend; edge = Colour(0xff1f2214); shadow = Colour(0xff10120a); warm = Colour(0xff626849); cool = Colour(0xff484d33);
        menuBg = Colour(0xff40452f); coatHiA = 0.12f; coatLoA = 0.38f; lampA = 0.10f; shadeA = 0.25f;
        break;
    }
    if (store != nullptr)
        store->coat.clear();   /* (the coat's tile has the theme's colours in it) */
}

} // namespace pkui
