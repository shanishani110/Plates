/*
    CustomLookAndFeel.h
    --------------------
    Plates' own look -- a neutral dark-charcoal chassis with a single
    orange accent, the same "neutral chassis plus one accent colour"
    language CloudShade uses (cyan-on-navy there), just with the navy
    swapped for true neutral grey and the accent swapped to orange. This
    replaces an earlier warm-brown chassis version, which read as too
    monochrome/brown rather than a neutral panel with an orange accent
    on top of it. The drawing code itself is adapted straight from
    CloudShadeLookAndFeel (same shapes, same structure) since that
    approach was already proven there -- only the colours and the role
    each colour plays have changed:

        CloudShade's navy background/panel -> Plates' neutral grey background/panel
        CloudShade's cyan   (primary accent)  -> Plates' lightOrange
        CloudShade's amber  (LCD / 2nd accent) -> Plates' darkOrange
        CloudShade's line   (text/white)       -> Plates' line (still white)

        .knob            -> drawRotarySlider()   (circle + radial glow + pointer)
        .fader-track/fill -> drawLinearSlider()   (vertical bar, orange fill from the bottom)
        .switch / .led    -> drawToggleButton()   (pill outline, sliding glow dot)
        .about-btn / chevrons -> drawButtonBackground() (round/pill outline, same family)

    One instance is shared by every control in the editor, same as
    CloudShade -- a single light-orange accent everywhere, with dark
    orange reserved for the LCD preset readout (drawn as a plain
    juce::Label rather than through this class -- see PluginEditor.cpp).
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace PlatesColours
{
    static const juce::Colour background   { 0xff141414 }; // near-black neutral grey, no colour cast
    static const juce::Colour panel        { 0xff1c1c1c }; // knob/button/switch bodies
    static const juce::Colour panelAlt     { 0xff262626 }; // main panel body (the big rounded rectangle) + menus
    static const juce::Colour line         { 0xfffff6ec }; // white/cream text
    static const juce::Colour lightOrange  { 0xffffb066 }; // primary accent (knob pointers, borders) -- unchanged
    static const juce::Colour darkOrange   { 0xffcc5c00 }; // secondary accent (LCD readout, highlights) -- unchanged
    static const juce::Colour muted        { 0xff8f8f8f }; // neutral grey for off-states (was a brown-ish tan)
    static const juce::Colour borderFaint  { 0x24fff6ec }; // faint white border (alpha ~0.14)
    static const juce::Colour borderFaint2 { 0x38fff6ec }; // slightly stronger faint border (alpha ~0.22)
    static const juce::Colour lcdBackground{ 0xff0a0a0a }; // darkest of all -- behind the LCD digits
}

//==============================================================================
// The one embedded display font the plugin family shares: Bebas Neue,
// used for the "SHANI ARSHAD" byline (header + About screen credit) so it
// renders identically everywhere, regardless of whether that font happens
// to be installed on the machine running the plugin. See
// PlatesFonts::getBebasNeueTypeface() in CustomLookAndFeel.cpp.
namespace PlatesFonts
{
    juce::Typeface::Ptr getBebasNeueTypeface();
}

//==============================================================================
class PlatesLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PlatesLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                            float sliderPosProportional, float rotaryStartAngle,
                            float rotaryEndAngle, juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                            float sliderPos, float minSliderPos, float maxSliderPos,
                            const juce::Slider::SliderStyle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                            bool shouldDrawButtonAsHighlighted,
                            bool shouldDrawButtonAsDown) override;

    // Shared by every plain juce::TextButton in the editor (the About
    // button, the preset LCD's prev/next chevrons, and Reseed) -- draws
    // the same pill/circle orange-outline shape the toggle switches use,
    // so every clickable control in the plugin reads as one visual family.
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    // The LOAD menu (see PluginEditor.cpp's showLoadPresetMenu()) is a
    // real OS-level popup window, not a child component of the editor --
    // so it draws with LookAndFeel_V4's own default look/size unless
    // this is explicitly given to PopupMenu::setLookAndFeel() before the
    // menu is shown (see the constructor's PopupMenu colours above for
    // the rest of the theming; this covers the font, since the base
    // class's own default -- 17pt -- reads noticeably bigger than
    // everything else in the plugin).
    juce::Font getPopupMenuFont() override;
};
