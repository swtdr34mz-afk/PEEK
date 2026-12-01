/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
/* PIPAPO's own look: an olive-drab powder-coated steel panel, cream legends, each section under an orange bar, black
 * bakelite knobs with a cream line, olive rubber buttons (the menu's and the ON buttons ivory and lit amber from
 * behind), round amber jewel LEDs, black slider caps, an amber display on a dark brown glass, walnut end cheeks
 * (Olive, the look Tom chose; setTheme() keeps the other looks tried for the snapshots). The fonts are embedded (Fira Sans,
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
/* the colours of the theme in use (setTheme): blue is the sections' accent (the name kept from the first look) */
inline juce::Colour panel{0xff565c40}, legend{0xfff1ecd8}, dim{0xffb7b99c}, blue{0xffe8702a}, led{0xffffa21a},
    oledBg{0xff160d07}, oled{0xffffb43c}, oledDim{0xff8a5a26};
inline juce::Colour knob{0xff222220}, knobLine{0xfff1ecd8}, rubberTop{0xff6b7151}, rubberBot{0xff3d422c}, btnText{0xfff1ecd8},
    edge{0xff1f2214}, shadow{0xff10120a}, coatHi{0xffffffff}, coatLo{0xff000000}, warm{0xff626849}, cool{0xff484d33},
    woodA{0xff4a2412}, woodB{0xff7a3e1f}, woodC{0xff653319}, woodD{0xff3c1d0f}, grainDark{0xff200d05}, grainLight{0xffa86a40},
    menuBg{0xff40452f}, glow{0xfffffcf2};
inline float coatHiA = 0.12f, coatLoA = 0.38f, lampA = 0.10f, shadeA = 0.25f;
} // namespace col
/* the looks to choose from (the window's own; PEEK_THEME for the snapshots): 0 petrol, 1 aluminium, 2 midnight, 3 olive (the one in use) */
void setTheme(int t);
const char *themeName(int t);
constexpr int NTHEME = 4;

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
