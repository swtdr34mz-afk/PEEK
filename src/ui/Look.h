/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
/* PIPAPO's own look, light and warm: a cream powder-coated steel panel, dark brown legends, each section under a
 * terracotta bar, chocolate-brown bakelite knobs with an ivory line and brown dots round them, putty-coloured rubber
 * buttons (the menu's and the ON buttons ivory and lit amber from behind), round amber jewel LEDs, ivory slider caps
 * in brown slots, an amber display on a dark brown glass, light oak end cheeks. The fonts are embedded (Fira Sans,
 * Anonymous Pro: SIL OFL, fonts/). */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <vector>

namespace pkui
{
/* the print's size: the desktop panel prints its small legends larger than set, readable at the window's usual size;
 * the MPC skin's pictures keep 1 */
inline float printScale = 1.0f;

namespace col
{
/* (blue: the sections' accent, now terracotta; the name kept so the code reads as before) */
const juce::Colour panel{0xffe8e0cf}, legend{0xff2e2620}, dim{0xff7d7064}, blue{0xffc4572f}, led{0xffffa21a},
    oledBg{0xff160d07}, oled{0xffffb43c}, oledDim{0xff8a5a26};
}

enum class Face { label, title, logo, mono };

struct UiResources
{
    UiResources() = default;
    ~UiResources();
};
juce::Font font(Face f, float height);
float textWidth(const juce::Font &, const juce::String &);

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font &) override;
    juce::Font getPopupMenuFont() override { return font(Face::label, 15.0f); }
    void drawPopupMenuBackground(juce::Graphics &, int w, int h) override;
};

/* a knob in r (square), its body without the line (kept as a picture) and its line; big: the FREQUENCY knob */
void drawKnob(juce::Graphics &, juce::Rectangle<float> r, bool bipolar, bool endless, bool big);
void drawKnobPointer(juce::Graphics &, juce::Rectangle<float> r, float pos, bool endless);
/* a button: dark rubber, or pale (backlit: lit glows white, or red for PATCH-like ones) */
enum class BtnStyle { rubber, pale };
void drawButton(juce::Graphics &, juce::Rectangle<float> r, BtnStyle s, bool on, bool down, bool over);
/* a pill LED */
void drawLed(juce::Graphics &, juce::Point<float> c, float w, float level);
/* a slider: its slot, the scale, the cap at pos 0..1 */
void drawSliderBack(juce::Graphics &, juce::Rectangle<float> r);
void drawSliderCap(juce::Graphics &, juce::Rectangle<float> r, float pos);
/* a section: its blue bar along the top and its name under it (left), the frame's hairline */
void drawSection(juce::Graphics &, juce::Rectangle<float> r, const juce::String &title, bool arrow = false, bool zoom = false);
juce::Rectangle<float> sectionTab(juce::Rectangle<float> r, const juce::String &title);   /* its name and magnifier (a click: zoom) */
void drawLegend(juce::Graphics &, const juce::String &, juce::Rectangle<float>, float size = 12.0f,
                juce::Justification j = juce::Justification::centred);
void drawPanelFace(juce::Graphics &, juce::Rectangle<float> r, float sc);
void drawWear(juce::Graphics &, juce::Rectangle<float> r, float px, const std::vector<juce::Point<float>> &played);
void drawWood(juce::Graphics &, juce::Rectangle<float> r, int seed);
void drawTag(juce::Graphics &, juce::Rectangle<float> r);
/* the small wave symbols beside the LEDs */
enum class Sym { sine, tri, saw, square, rampDown, sh };
void drawSym(juce::Graphics &, Sym s, juce::Rectangle<float> r, float thick = 1.4f);
} // namespace pkui
