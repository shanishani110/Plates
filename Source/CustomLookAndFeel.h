/*
    CustomLookAndFeel.h
    --------------------
    Plates' own look -- a warm "light orange on dark orange, white text"
    palette, chosen to read as a physical plate reverb unit (brushed
    warm-metal panel) rather than reusing CloudShade's cyan/navy
    wireframe language. The drawing code itself is adapted straight from
    CloudShadeLookAndFeel (same shapes, same structure) since that
    approach was already proven there -- only the colours and the role
    each colour plays have changed:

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
    // Palette rebuilt around a single requested accent, #ff991c -- every
    // "dark part" below is that exact hue/saturation (H=33 deg, S=100%)
    // just carried to a lower lightness, rather than the old separate
    // warm-brown family, so the whole panel now reads as one consistent
    // orange rather than orange-on-brown.
    static const juce::Colour background   { 0xff331c00 }; // darkest -- outer editor background
    static const juce::Colour panel        { 0xff663800 }; // dark -- knob/button/switch bodies
    static const juce::Colour panelAlt     { 0xffff991c }; // main panel body (the requested colour, at full brightness)
    static const juce::Colour line         { 0xfffff6ec }; // white/cream text
    static const juce::Colour lightOrange  { 0xffffb066 }; // primary accent (knob pointers, borders)
    static const juce::Colour darkOrange   { 0xffcc5c00 }; // secondary accent (LCD readout, highlights)
    static const juce::Colour muted        { 0xffb08968 }; // muted tan for off-states
    static const juce::Colour borderFaint  { 0x24fff6ec }; // faint white border (alpha ~0.14)
    static const juce::Colour borderFaint2 { 0x38fff6ec }; // slightly stronger faint border (alpha ~0.22)
    static const juce::Colour lcdBackground{ 0xff170d00 }; // darkest of all -- behind the LCD digits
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
