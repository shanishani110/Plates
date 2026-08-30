/*
    PluginEditor.h
    ---------------
    Plates' interface -- a compact single-view panel matching the new,
    16-parameter Dattorro-topology control set described in
    PluginProcessor.h: one row of the controls you reach for while
    listening (Input / Plate / Output), a second row of the deeper
    tone/texture controls you set once and leave (Modulation / Tone),
    and the Freeze/Bypass performance switches pinned below both rows so
    they're always visible -- same overall shape as CloudShade's editor,
    just with five zones instead of seven, and no Reseed button: Dattorro's
    fixed topology has no per-instance texture seed for one to reroll (see
    PluginProcessor.h's big comment).

    The header carries "SHANI ARSHAD" centred above the "PLATES" wordmark
    at all times, plus the small "i" About button in the corner -- same
    pattern as every other plugin in the family. The preset bar (LOAD /
    prev / LCD / next / SAVE) and the whole user-preset system are a
    direct, byte-for-byte port of CloudShade's own (just retargeted at
    PlatesAudioProcessor and .platespreset files) -- that system already
    proved itself there, so it isn't being redesigned here.
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "CustomLookAndFeel.h"
#include "AboutView.h"

//==============================================================================
class PlatesAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    explicit PlatesAudioProcessorEditor (PlatesAudioProcessor&);
    ~PlatesAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Lets clicking the preset LCD itself open the same LOAD menu the
    // LOAD button does -- registered as a mouse listener on presetLcdLabel
    // (see the constructor) rather than overriding anything on the label
    // itself, since juce::Label has no built-in onClick.
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct KnobWithLabel
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        juce::Label  label;
    };

    void setupKnob (KnobWithLabel&, const juce::String& labelText);
    void setupFader (juce::Slider&, juce::Label&, const juce::String& labelText);
    void setupSwitch (juce::ToggleButton&, juce::Label&, const juce::String& labelText);
    void setupZoneTitle (juce::Label&, const juce::String& text);

    // Draws "PLATES" centred in `bounds` in the light-orange accent
    // colour, at the given font size -- shared by the header (see
    // wordmarkBounds below).
    static void paintWordmark (juce::Graphics&, juce::Rectangle<int> bounds, float fontSize);

    void refreshPresetDisplay();
    void aboutButtonClicked();
    void setNormalControlsVisible (bool visible);

    // ---- LOAD/SAVE (user presets -- see PluginProcessor.h's
    // getUserPresetsFolder() and friends) ----
    // Opens a small AlertWindow with a text field asking for a name, and
    // saves the current sound under it on confirmation. enterModalState()
    // doesn't block, which is why the dialog is kept as a member
    // (savePresetDialog below) rather than a purely local variable -- it
    // has to stay alive until its own callback runs.
    void showSavePresetDialog();

    // Builds and shows a PopupMenu of the factory presets, an "Import
    // from file..." item, and every PlatesAudioProcessor::
    // getUserPresetNames() entry -- picking one loads it and refreshes
    // the LCD.
    void showLoadPresetMenu();

    // Lets the user browse anywhere on disk for a .platespreset file
    // (not just what's already in the standard presets folder), copies
    // it in via processorRef.importUserPreset(), and refreshes the LCD.
    void importPresetFromFile();

    PlatesAudioProcessor& processorRef;

    // Declared before any component that points at it, so it's destroyed
    // after every one of them.
    PlatesLookAndFeel lookAndFeel;

    // ---- Cached zone/panel bounds, computed in resized(), drawn in paint() ----
    juce::Rectangle<int> headerBounds, presetBarBounds, mainPanelBounds, footerBounds;
    juce::Rectangle<int> inputZone, plateZone, outputZone;
    juce::Rectangle<int> modulationZone, toneZone;

    // ---- Header ----
    juce::Label bylineLabel; // "Shani Arshad"
    // "PLATES" itself isn't a juce::Label -- it's drawn directly in
    // paint() (see paintWordmark()), the same technique the rest of the
    // plugin family uses for its own wordmark. wordmarkBounds is cached
    // here in resized() so paint() knows where to draw it.
    juce::Rectangle<int> wordmarkBounds;
    juce::TextButton aboutButton;

    // ---- Preset display ----
    juce::TextButton prevPresetButton, nextPresetButton;
    juce::TextButton loadPresetButton { "LOAD" }, savePresetButton { "SAVE" };
    juce::Label presetLcdLabel;

    // Kept alive here rather than as a local in showSavePresetDialog() --
    // AlertWindow::enterModalState() returns immediately rather than
    // blocking, so a local juce::AlertWindow would otherwise go out of
    // scope (and be destroyed) before the user ever gets to answer it.
    // deleteWhenDismissed is left false in showSavePresetDialog() itself,
    // so JUCE doesn't delete this out from under its own callback --
    // the callback resets it manually once it's done reading the typed
    // name back out.
    std::unique_ptr<juce::AlertWindow> savePresetDialog;

    // Kept alive the same way and for the same reason as savePresetDialog
    // above -- FileChooser::launchAsync() is likewise non-blocking.
    std::unique_ptr<juce::FileChooser> presetImportChooser;

    // ---- Row 1: Input ----
    juce::Label inputTitle;
    KnobWithLabel inputLevelKnob, predelayKnob, bandwidthKnob, diffusionKnob;

    // ---- Row 1: Plate ----
    juce::Label plateTitle;
    KnobWithLabel sizeKnob, decayKnob, decayDiffusionKnob, dampingKnob;

    // ---- Row 1: Output ----
    juce::Label outputTitle;
    juce::Slider mixSlider, widthSlider;
    juce::Label mixLabel, widthLabel;

    // Persistent "NN%" readout above the Mix fader -- unlike the Width
    // fader (which only shows its value in the drag popup), Mix always
    // shows its current percentage so you can read the dry/wet balance
    // at a glance. Kept in sync with the slider (both user drags AND
    // host automation/preset loads) via mixSlider.onValueChange -- see
    // the constructor. Same technique as CloudShade's own mixValueLabel.
    juce::Label mixValueLabel;

    // ---- Row 2: Modulation ----
    juce::Label modulationTitle;
    KnobWithLabel modDepthKnob, modRateKnob;

    // ---- Row 2: Tone -- post-tank Low Cut/High Cut trim, this plugin's
    // own addition (not part of Dattorro's design -- see
    // PluginProcessor.h) ----
    juce::Label toneTitle;
    KnobWithLabel lowCutKnob, highCutKnob;

    // ---- Performance (always visible, below both rows) ----
    juce::Label performanceCaption;
    juce::ToggleButton freezeSwitch, bypassSwitch;
    juce::Label freezeLabel, bypassLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> inputLevelAttachment, predelayAttachment, bandwidthAttachment, diffusionAttachment,
                                       sizeAttachment, decayAttachment, decayDiffusionAttachment, dampingAttachment,
                                       modDepthAttachment, modRateAttachment,
                                       lowCutAttachment, highCutAttachment,
                                       mixAttachment, widthAttachment;
    std::unique_ptr<ButtonAttachment> freezeAttachment, bypassAttachment;

    // ---- ABOUT screen -- see AboutView.h. Same "flip the whole UI"
    // pattern as the rest of the plugin family: aboutButton toggles
    // between the normal control view and aboutView, which fills this
    // editor's whole fixed bounds while shown. ----
    AboutView aboutView;
    bool showingAbout = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlatesAudioProcessorEditor)
};
