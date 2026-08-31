#include "AboutView.h"
#include "CustomLookAndFeel.h"

namespace
{
    const juce::String descriptionText = "Classic Plate Reverb -- Dattorro Engine";

    const juce::String licenseText =
        "Reverb engine built from the published topology in "
        "Jon Dattorro's 1997 AES paper \"Effect Design Part 1: "
        "Reverberator and Other Filters\" -- an independent implementation, "
        "not derived from any third-party reverb library.";
}

//==============================================================================
AboutView::AboutView() = default;

void AboutView::resized()
{
    auto area = getLocalBounds().toFloat();
    const float plateWidth  = juce::jmin (480.0f, area.getWidth() - 40.0f);
    const float plateHeight = juce::jmin (320.0f, area.getHeight() - 40.0f);
    plateBounds = juce::Rectangle<float> (plateWidth, plateHeight).withCentre (area.getCentre());
}

void AboutView::paint (juce::Graphics& g)
{
    // Same near-opaque dark scrim + panel the rest of the plugin family
    // uses for its own About overlay.
    g.setColour (PlatesColours::lcdBackground.withAlpha (0.97f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 10.0f);

    g.setColour (PlatesColours::lightOrange.withAlpha (0.5f));
    g.drawRoundedRectangle (plateBounds.reduced (0.5f), 8.0f, 1.4f);

    auto content = plateBounds.reduced (24.0f);

    // ---- Wordmark: "PLATES" in the light-orange accent colour, matching
    // the header's own brand-block treatment exactly (see
    // PluginEditor.cpp's paintWordmark()). ----
    auto wordmarkArea = content.removeFromTop (46.0f);
    auto wordmarkFont = juce::Font (juce::FontOptions (30.0f, juce::Font::bold)).withExtraKerningFactor (0.08f);

    juce::GlyphArrangement measuring;
    measuring.addLineOfText (wordmarkFont, "PLATES", 0.0f, 0.0f);
    const float totalWidth = measuring.getBoundingBox (0, -1, true).getWidth();
    const float startX = wordmarkArea.getCentreX() - totalWidth * 0.5f;
    const float baselineY = wordmarkArea.getCentreY() + wordmarkFont.getHeight() * 0.32f;

    juce::GlyphArrangement wordmarkGlyphs;
    wordmarkGlyphs.addLineOfText (wordmarkFont, "PLATES", startX, baselineY);
    g.setColour (PlatesColours::lightOrange);
    wordmarkGlyphs.draw (g);

    content.removeFromTop (6.0f);

    // ---- Description ----
    g.setColour (PlatesColours::muted);
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    g.drawText (descriptionText, content.removeFromTop (22.0f).toNearestInt(), juce::Justification::centred, false);

    // ---- Version ----
    g.setColour (PlatesColours::muted);
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    g.drawText ("Version " + juce::String (JucePlugin_VersionString), content.removeFromTop (20.0f).toNearestInt(),
                juce::Justification::centred, false);

    content.removeFromTop (14.0f);

    // ---- Developer credit -- Bebas Neue, matching the header byline's
    // treatment of the company name (see PlatesFonts) ----
    g.setColour (PlatesColours::line);
    g.setFont (juce::Font (juce::FontOptions (PlatesFonts::getBebasNeueTypeface())).withHeight (16.0f));
    g.drawText ("DEVELOPED BY SHANI ARSHAD", content.removeFromTop (22.0f).toNearestInt(),
                juce::Justification::centred, false);

    content.removeFromTop (16.0f);

    // ---- Engine credit -- Plates' reverb is a from-scratch
    // implementation of Dattorro's published plate design, so this
    // credits the paper rather than any third-party library. ----
    g.setColour (PlatesColours::muted);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawFittedText (licenseText, content.toNearestInt(), juce::Justification::centredTop, 4);
}
