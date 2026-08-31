#include "CustomLookAndFeel.h"
#include <BinaryData.h>

//==============================================================================
juce::Typeface::Ptr PlatesFonts::getBebasNeueTypeface()
{
    static juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor (
        BinaryData::BebasNeueRegular_ttf, BinaryData::BebasNeueRegular_ttfSize);
    return typeface;
}

//==============================================================================
PlatesLookAndFeel::PlatesLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, PlatesColours::line);
    setColour (juce::Label::textColourId, PlatesColours::line);
    setColour (juce::ResizableWindow::backgroundColourId, PlatesColours::background);
    setColour (juce::TextButton::buttonColourId, PlatesColours::panelAlt);
    setColour (juce::TextButton::textColourOffId, PlatesColours::lightOrange);
    setColour (juce::TextButton::textColourOnId, PlatesColours::lightOrange);

    // ---- LOAD menu (PopupMenu) -- same warm orange/white language as
    // everything else, rather than the OS's own default popup styling. ----
    setColour (juce::PopupMenu::backgroundColourId, PlatesColours::panelAlt);
    setColour (juce::PopupMenu::textColourId, PlatesColours::line);
    setColour (juce::PopupMenu::headerTextColourId, PlatesColours::muted);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, PlatesColours::lightOrange.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, PlatesColours::lightOrange);
}

juce::Font PlatesLookAndFeel::getPopupMenuFont()
{
    return juce::Font (juce::FontOptions (14.0f, juce::Font::plain));
}

//==============================================================================
void PlatesLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Soft outer halo -- a wide low-alpha fill behind the knob body,
    // reads as a warm glow around the pointer without an expensive blur.
    g.setColour (PlatesColours::lightOrange.withAlpha (0.12f));
    g.fillEllipse (centre.x - radius * 1.2f, centre.y - radius * 1.2f, radius * 2.4f, radius * 2.4f);

    // Knob body -- radial gradient from a light-orange-tinted highlight
    // (upper-left, as if lit from above) down to the dark panel colour,
    // giving the knob a brushed-metal plate feel.
    juce::ColourGradient bodyGradient (PlatesColours::lightOrange.withAlpha (0.30f),
                                        centre.x - radius * 0.3f, centre.y - radius * 0.4f,
                                        PlatesColours::panel.withAlpha (0.98f),
                                        centre.x, centre.y, true);
    g.setGradientFill (bodyGradient);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (PlatesColours::lightOrange);
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.6f);

    // Pointer -- a single glowing line from near the centre out toward
    // the rim, rotated to the current value. Drawn twice (a soft wide
    // pass then a bright white core pass) to fake the glow.
    const float lineInner = radius * 0.12f;
    const float lineOuter = radius * 0.82f;
    const auto rotation = juce::AffineTransform::rotation (toAngle).translated (centre.x, centre.y);

    juce::Point<float> p1 (0.0f, -lineInner), p2 (0.0f, -lineOuter);
    p1.applyTransform (rotation);
    p2.applyTransform (rotation);

    g.setColour (PlatesColours::lightOrange.withAlpha (0.5f));
    g.drawLine ({ p1, p2 }, 3.4f);
    g.setColour (PlatesColours::line);
    g.drawLine ({ p1, p2 }, 1.6f);
}

//==============================================================================
void PlatesLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float minSliderPos, float maxSliderPos,
                                           const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    juce::ignoreUnused (minSliderPos, maxSliderPos, style, slider);

    // Used only for the Output zone's vertical faders (Early/Late level)
    // -- an orange-bordered track, filled from the bottom up to the
    // current value, same as a real physical fader.
    auto trackBounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);

    g.setColour (PlatesColours::panel.withAlpha (0.7f));
    g.fillRoundedRectangle (trackBounds, 4.0f);

    // sliderPos here is the Y pixel of the current value for a vertical
    // slider (JUCE convention: smaller Y = higher value) -- fill from
    // that point down to the bottom of the track.
    auto filled = trackBounds.withTop (juce::jlimit (trackBounds.getY(), trackBounds.getBottom(), sliderPos));
    g.setColour (PlatesColours::lightOrange.withAlpha (0.55f));
    g.fillRoundedRectangle (filled, 4.0f);

    g.setColour (PlatesColours::lightOrange);
    g.drawRoundedRectangle (trackBounds.reduced (1.0f), 4.0f, 1.6f);

    // A brighter cap line right at the fill's top edge -- reads as the
    // fader cap/handle without needing a separate thumb shape.
    g.setColour (PlatesColours::line);
    g.drawLine (trackBounds.getX() + 2.0f, filled.getY(), trackBounds.getRight() - 2.0f, filled.getY(), 2.0f);
}

//==============================================================================
void PlatesLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted, bool)
{
    // Freeze and Bypass draw through here -- a pill-shaped outline with
    // a glowing dot that slides from the left (off) to the right (on).
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool isOn = button.getToggleState();

    g.setColour (PlatesColours::panel.withAlpha (0.75f));
    g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.5f);

    g.setColour (isOn ? PlatesColours::lightOrange
                       : (shouldDrawButtonAsHighlighted ? PlatesColours::muted
                                                         : PlatesColours::lightOrange.withAlpha (0.55f)));
    g.drawRoundedRectangle (bounds.reduced (0.5f), bounds.getHeight() * 0.5f, 1.6f);

    const float ledDiameter = bounds.getHeight() * 0.44f;
    const float ledY = bounds.getCentreY() - ledDiameter * 0.5f;
    const float margin = bounds.getHeight() * 0.18f;
    const float ledX = isOn ? bounds.getRight() - ledDiameter - margin : bounds.getX() + margin;

    g.setColour (PlatesColours::lightOrange.withAlpha (isOn ? 0.4f : 0.12f));
    g.fillEllipse (ledX - 3.0f, ledY - 3.0f, ledDiameter + 6.0f, ledDiameter + 6.0f);
    g.setColour (isOn ? PlatesColours::lightOrange : PlatesColours::muted);
    g.fillEllipse (ledX, ledY, ledDiameter, ledDiameter);
}

//==============================================================================
void PlatesLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    // Shared by the About button, the preset LCD's prev/next chevrons,
    // Load/Save, and Reseed -- a plain pill/circle outline in the same
    // orange-wireframe family as the toggle switches above, just without
    // the LED dot (these are momentary actions, not on/off state).
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);

    g.setColour (PlatesColours::panel.withAlpha (shouldDrawButtonAsDown ? 0.95f : 0.75f));
    g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.5f);

    g.setColour (shouldDrawButtonAsHighlighted ? PlatesColours::lightOrange
                                                : PlatesColours::lightOrange.withAlpha (0.6f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), bounds.getHeight() * 0.5f, 1.4f);
}
