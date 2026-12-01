/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
/* PIPAPO's own look: a midnight-blue powder-coated steel panel, warm white legends, each section under a gold bar,
 * black rubber knobs with a brushed aluminium cap and white dots round them, navy rubber buttons (the menu's and the
 * ON buttons ivory and lit amber from behind), round amber jewel LEDs, an amber display on a dark brown glass, brushed
 * aluminium end cheeks (Midnight, the look Tom chose; setTheme() keeps the other looks tried for the snapshots). The fonts are embedded (Fira Sans,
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
inline juce::Colour panel{0xff1e263d}, legend{0xffece7da}, dim{0xff98a0b4}, blue{0xffdcae3c}, led{0xffffa21a},
    oledBg{0xff160d07}, oled{0xffffb43c}, oledDim{0xff8a5a26};
inline juce::Colour knob{0xff1c1c20}, knobLine{0xffdcae3c}, rubberTop{0xff2e3854}, rubberBot{0xff171d2e}, btnText{0xffece7da},
    edge{0xff0b0f1a}, shadow{0xff05070d}, coatHi{0xffffffff}, coatLo{0xff000000}, warm{0xff252e48}, cool{0xff161d30},
    woodA{0xff4a2412}, woodB{0xff7a3e1f}, woodC{0xff653319}, woodD{0xff3c1d0f}, grainDark{0xff200d05}, grainLight{0xffa86a40},
    menuBg{0xff1a2136}, glow{0xfffffcf2};
inline float coatHiA = 0.09f, coatLoA = 0.42f, lampA = 0.09f, shadeA = 0.28f;
} // namespace col
/* the looks to choose from (the window's own; PEEK_THEME for the snapshots): 0 petrol, 1 aluminium, 2 midnight, 3 olive; 2 in use */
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
/* an end cheek of brushed aluminium (anodised dark), its edges bevelled, two screws (PIPAPO's since 1.5.1) */
void drawMetalCheek(juce::Graphics &, juce::Rectangle<float> r, int seed);
void drawTag(juce::Graphics &, juce::Rectangle<float> r);
/* the small wave symbols beside the LEDs */
enum class Sym { sine, tri, saw, square, rampDown, sh };
void drawSym(juce::Graphics &, Sym s, juce::Rectangle<float> r, float thick = 1.4f);
} // namespace pkui
