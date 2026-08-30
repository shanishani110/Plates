/*
    AboutView.h
    ------------------
    Plates' ABOUT screen -- the wordmark, a one-line description, the
    build version, the "Developed by Shani Arshad" credit, and the
    required CloudSeedCore engine license line (Ghost Note Audio ask that
    their engine be credited wherever it's used -- see
    Source/cloudseed-core/LICENSE.txt).

    Same "flip the whole UI" pattern the rest of the family (Shaverb,
    PixelPump, ANALOG SIXTY, Chronos Hybrid, CloudShade) already uses for
    their own About screens: this Component fills the editor's full
    bounds and is shown/hidden by PluginEditor's own About button -- see
    aboutButtonClicked() in PluginEditor.cpp. This file doesn't know
    anything about how it gets toggled; it just draws itself.
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class AboutView : public juce::Component
{
public:
    AboutView();

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Cached layout, computed once in resized().
    juce::Rectangle<float> plateBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AboutView)
};
