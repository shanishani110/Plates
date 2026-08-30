#include "PluginEditor.h"
#include "Presets.h"

//==============================================================================
PlatesAudioProcessorEditor::PlatesAudioProcessorEditor (PlatesAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p)
{
    // One shared look-and-feel, set on the editor itself rather than on
    // every individual control -- JUCE components fall back to their
    // parent's look-and-feel when they don't have one of their own set
    // directly, so this one call is all every knob/slider/button/toggle
    // below needs to pick up PlatesLookAndFeel's drawing.
    setLookAndFeel (&lookAndFeel);

    // ---- Header ----
    bylineLabel.setText ("SHANI ARSHAD", juce::dontSendNotification);
    bylineLabel.setJustificationType (juce::Justification::centred);
    bylineLabel.setColour (juce::Label::textColourId, PlatesColours::muted);
    bylineLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)).withExtraKerningFactor (0.16f));
    addAndMakeVisible (bylineLabel);
    // wordmarkBounds itself is drawn directly in paint() -- see paintWordmark().

    aboutButton.setButtonText ("i");
    aboutButton.setTooltip ("About Plates");
    aboutButton.onClick = [this] { aboutButtonClicked(); };
    addAndMakeVisible (aboutButton);

    // ---- Preset display ----
    prevPresetButton.setButtonText (juce::CharPointer_UTF8 ("\xe2\x80\xb9")); // "<"
    prevPresetButton.onClick = [this]
    {
        const auto count = (int) getFactoryPresets().size();
        if (count == 0)
            return;
        int index = processorRef.getCurrentPresetIndex() - 1;
        if (index < 0)
            index = count - 1;
        processorRef.loadFactoryPreset (index);
        refreshPresetDisplay();
    };
    addAndMakeVisible (prevPresetButton);

    nextPresetButton.setButtonText (juce::CharPointer_UTF8 ("\xe2\x80\xba")); // ">"
    nextPresetButton.onClick = [this]
    {
        const auto count = (int) getFactoryPresets().size();
        if (count == 0)
            return;
        int index = processorRef.getCurrentPresetIndex() + 1;
        if (index >= count)
            index = 0;
        processorRef.loadFactoryPreset (index);
        refreshPresetDisplay();
    };
    addAndMakeVisible (nextPresetButton);

    loadPresetButton.setTooltip ("Load a saved preset, browse the factory library, or import a preset file");
    loadPresetButton.onClick = [this] { showLoadPresetMenu(); };
    addAndMakeVisible (loadPresetButton);

    savePresetButton.setTooltip ("Save the current sound as a new preset");
    savePresetButton.onClick = [this] { showSavePresetDialog(); };
    addAndMakeVisible (savePresetButton);

    presetLcdLabel.setJustificationType (juce::Justification::centred);
    presetLcdLabel.setColour (juce::Label::backgroundColourId, PlatesColours::lcdBackground);
    presetLcdLabel.setColour (juce::Label::outlineColourId, PlatesColours::darkOrange.withAlpha (0.4f));
    presetLcdLabel.setColour (juce::Label::textColourId, PlatesColours::darkOrange);
    presetLcdLabel.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::plain)).withExtraKerningFactor (0.08f));
    // Clicking the LCD itself opens the same LOAD menu the LOAD button
    // does -- addMouseListener registers this editor as an ADDITIONAL
    // listener on presetLcdLabel (it doesn't replace the label's own
    // handling), and mouseUp() below checks which component the event
    // actually landed on.
    presetLcdLabel.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    presetLcdLabel.setTooltip ("Click to load a preset");
    presetLcdLabel.addMouseListener (this, false);
    addAndMakeVisible (presetLcdLabel);
    refreshPresetDisplay();

    // ---- Row 1: Input ----
    setupZoneTitle (inputTitle, "INPUT");
    setupKnob (inputMixKnob, "Input\nMix");
    setupKnob (lowCutKnob,   "Low\nCut");
    setupKnob (highCutKnob,  "High\nCut");

    // ---- Row 1: Plate ----
    setupZoneTitle (plateTitle, "PLATE");
    setupKnob (predelayKnob,  "Pre-\ndelay");
    setupKnob (sizeKnob,      "Size");
    setupKnob (decayKnob,     "Decay");
    setupKnob (diffusionKnob, "Diffu-\nsion");

    // ---- Row 1: Output ----
    setupZoneTitle (outputTitle, "OUTPUT");
    setupFader (mixSlider,      mixLabel,      "Mix");
    setupFader (widthSlider,    widthLabel,    "Width");
    setupFader (earlyOutSlider, earlyOutLabel, "Early");
    setupFader (lateOutSlider,  lateOutLabel,  "Late");

    // Mix's persistent "NN%" readout -- see the member comment in
    // PluginEditor.h. onValueChange fires for BOTH a manual drag and a
    // programmatic slider.setValue() (host automation, preset load,
    // undo/redo all flow through mixAttachment's own setValue() call,
    // which uses sendNotificationSync -- see JUCE's SliderParameterAttachment),
    // so this one callback keeps the readout right in every case, not
    // just while dragging.
    mixValueLabel.setJustificationType (juce::Justification::centred);
    mixValueLabel.setColour (juce::Label::textColourId, PlatesColours::lightOrange);
    mixValueLabel.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    addAndMakeVisible (mixValueLabel);

    mixSlider.onValueChange = [this]
    {
        mixValueLabel.setText (juce::String (juce::roundToInt (mixSlider.getValue() * 100.0)) + "%",
                                juce::dontSendNotification);
    };

    // ---- Row 2: Modulation ----
    setupZoneTitle (modulationTitle, "MODULATION");
    setupKnob (modAmountKnob, "Mod\nAmount");
    setupKnob (modRateKnob,   "Mod\nRate");

    // ---- Row 2: Tone ----
    setupZoneTitle (toneTitle, "TONE");
    setupKnob (lowShelfKnob,  "Low\nShelf");
    setupKnob (highShelfKnob, "High\nShelf");
    setupKnob (dampingKnob,   "Damp-\ning");

    // ---- Performance (always visible) ----
    performanceCaption.setText ("PERFORMANCE", juce::dontSendNotification);
    performanceCaption.setJustificationType (juce::Justification::centred);
    performanceCaption.setColour (juce::Label::textColourId, PlatesColours::muted);
    performanceCaption.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)).withExtraKerningFactor (0.1f));
    addAndMakeVisible (performanceCaption);

    setupSwitch (freezeSwitch, freezeLabel, "Freeze");
    setupSwitch (bypassSwitch, bypassLabel, "Bypass");

    reseedButton.setButtonText ("Reseed");
    reseedButton.setTooltip ("Roll new random values into the plate's diffusion texture seeds");
    reseedButton.onClick = [this] { processorRef.reseedTexture(); };
    addAndMakeVisible (reseedButton);

    // ---- Parameter attachments ----
    auto& state = processorRef.apvts;
    inputMixAttachment = std::make_unique<SliderAttachment> (state, ParamIDs::inputMix, inputMixKnob.slider);
    lowCutAttachment   = std::make_unique<SliderAttachment> (state, ParamIDs::lowCut,   lowCutKnob.slider);
    highCutAttachment  = std::make_unique<SliderAttachment> (state, ParamIDs::highCut,  highCutKnob.slider);

    predelayAttachment  = std::make_unique<SliderAttachment> (state, ParamIDs::predelay,  predelayKnob.slider);
    sizeAttachment      = std::make_unique<SliderAttachment> (state, ParamIDs::size,      sizeKnob.slider);
    decayAttachment      = std::make_unique<SliderAttachment> (state, ParamIDs::decay,     decayKnob.slider);
    diffusionAttachment = std::make_unique<SliderAttachment> (state, ParamIDs::diffusion, diffusionKnob.slider);

    modAmountAttachment = std::make_unique<SliderAttachment> (state, ParamIDs::modAmount, modAmountKnob.slider);
    modRateAttachment   = std::make_unique<SliderAttachment> (state, ParamIDs::modRate,   modRateKnob.slider);

    lowShelfAttachment  = std::make_unique<SliderAttachment> (state, ParamIDs::lowShelf,  lowShelfKnob.slider);
    highShelfAttachment = std::make_unique<SliderAttachment> (state, ParamIDs::highShelf, highShelfKnob.slider);
    dampingAttachment   = std::make_unique<SliderAttachment> (state, ParamIDs::damping,   dampingKnob.slider);

    mixAttachment      = std::make_unique<SliderAttachment> (state, ParamIDs::mix,      mixSlider);
    widthAttachment     = std::make_unique<SliderAttachment> (state, ParamIDs::width,    widthSlider);
    earlyOutAttachment = std::make_unique<SliderAttachment> (state, ParamIDs::earlyOut, earlyOutSlider);
    lateOutAttachment  = std::make_unique<SliderAttachment> (state, ParamIDs::lateOut,  lateOutSlider);

    freezeAttachment = std::make_unique<ButtonAttachment> (state, ParamIDs::freeze, freezeSwitch);
    bypassAttachment = std::make_unique<ButtonAttachment> (state, ParamIDs::bypass, bypassSwitch);

    // ---- ABOUT screen -- see AboutView.h and aboutButtonClicked()/
    // setNormalControlsVisible() below. Added last so it sits above every
    // other control in z-order; starts hidden. ----
    addAndMakeVisible (aboutView);
    aboutView.setVisible (false);
    setNormalControlsVisible (true);

    setResizable (false, false);
    setSize (900, 600);
}

PlatesAudioProcessorEditor::~PlatesAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

//==============================================================================
void PlatesAudioProcessorEditor::setupKnob (KnobWithLabel& knob, const juce::String& labelText)
{
    knob.slider.setPopupDisplayEnabled (true, true, this);

    knob.label.setText (labelText, juce::dontSendNotification);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setColour (juce::Label::textColourId, PlatesColours::muted);
    knob.label.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::plain)).withExtraKerningFactor (0.02f));
    knob.label.setMinimumHorizontalScale (0.7f);

    addAndMakeVisible (knob.slider);
    addAndMakeVisible (knob.label);
}

void PlatesAudioProcessorEditor::setupFader (juce::Slider& slider, juce::Label& label, const juce::String& labelText)
{
    slider.setSliderStyle (juce::Slider::LinearVertical);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, this);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, PlatesColours::muted);
    label.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::plain)));

    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

void PlatesAudioProcessorEditor::setupSwitch (juce::ToggleButton& button, juce::Label& label, const juce::String& labelText)
{
    addAndMakeVisible (button);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, PlatesColours::muted);
    label.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)).withExtraKerningFactor (0.04f));
    addAndMakeVisible (label);
}

void PlatesAudioProcessorEditor::setupZoneTitle (juce::Label& label, const juce::String& text)
{
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredLeft);
    label.setColour (juce::Label::textColourId, PlatesColours::muted);
    label.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)).withExtraKerningFactor (0.07f));
    addAndMakeVisible (label);
}

void PlatesAudioProcessorEditor::paintWordmark (juce::Graphics& g, juce::Rectangle<int> bounds, float fontSize)
{
    // "PLATES" drawn in the light-orange accent colour -- unlike
    // CloudShade's two-tone "Cloud"/"Shade" split, a single six-letter
    // word doesn't have a natural syllable break to colour separately,
    // so this is one solid colour rather than forcing an awkward split.
    auto font = juce::Font (juce::FontOptions (fontSize, juce::Font::bold)).withExtraKerningFactor (0.08f);

    juce::GlyphArrangement measuring;
    measuring.addLineOfText (font, "PLATES", 0.0f, 0.0f);
    const float totalWidth = measuring.getBoundingBox (0, -1, true).getWidth();

    const float startX = (float) bounds.getCentreX() - totalWidth * 0.5f;
    const float baselineY = (float) bounds.getCentreY() + font.getHeight() * 0.32f;

    juce::GlyphArrangement wordmarkGlyphs;
    wordmarkGlyphs.addLineOfText (font, "PLATES", startX, baselineY);
    g.setColour (PlatesColours::lightOrange);
    wordmarkGlyphs.draw (g);
}

void PlatesAudioProcessorEditor::refreshPresetDisplay()
{
    presetLcdLabel.setText (processorRef.getPresetDisplayText(), juce::dontSendNotification);
}

void PlatesAudioProcessorEditor::mouseUp (const juce::MouseEvent& event)
{
    if (event.eventComponent == &presetLcdLabel)
        showLoadPresetMenu();
}

//==============================================================================
void PlatesAudioProcessorEditor::showSavePresetDialog()
{
    // Prefills with whatever's currently active -- the loaded user
    // preset's own name if there is one, else the active factory
    // preset's name, else blank -- so re-saving over the same name (or
    // just tweaking it slightly) is a single click away, the same
    // convenience CloudShade's own save dialog gives.
    juce::String prefillName = processorRef.getCurrentUserPresetName();
    if (prefillName.isEmpty())
    {
        const auto& factoryPresets = getFactoryPresets();
        const int index = processorRef.getCurrentPresetIndex();
        if (juce::isPositiveAndBelow (index, factoryPresets.size()))
            prefillName = factoryPresets[(size_t) index].name;
    }

    savePresetDialog = std::make_unique<juce::AlertWindow> ("Save Preset",
                                                              "Name this preset:",
                                                              juce::MessageBoxIconType::NoIcon,
                                                              this);
    savePresetDialog->addTextEditor ("presetName", prefillName);
    savePresetDialog->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    savePresetDialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    // enterModalState() returns immediately rather than blocking (see
    // savePresetDialog's own comment in the header for why it's kept as a
    // member) -- the callback below is what actually runs once the user
    // picks Save or Cancel, however much later that is, which could be
    // after this editor itself has been closed/destroyed (e.g. the host
    // closes the plugin window while the dialog is still open) -- so this
    // guards with a SafePointer rather than capturing a raw `this`.
    juce::Component::SafePointer<PlatesAudioProcessorEditor> safeThis (this);
    savePresetDialog->enterModalState (true, juce::ModalCallbackFunction::create ([safeThis] (int result)
    {
        if (safeThis == nullptr)
            return; // editor is gone -- savePresetDialog (and everything else) went with it

        if (result == 1) // Save
        {
            // Read the typed name out BEFORE resetting the dialog below --
            // deleteWhenDismissed is false precisely so savePresetDialog
            // is still a live object right here.
            const auto name = safeThis->savePresetDialog->getTextEditorContents ("presetName");
            if (safeThis->processorRef.saveCurrentStateAsUserPreset (name))
                safeThis->refreshPresetDisplay();
        }

        safeThis->savePresetDialog.reset();
    }), false);
}

void PlatesAudioProcessorEditor::showLoadPresetMenu()
{
    const auto names = processorRef.getUserPresetNames();
    const auto& factoryPresets = getFactoryPresets();

    // Fixed, well-separated ID ranges for the three kinds of menu item, so
    // none of them can ever collide no matter how many factory or saved
    // presets exist. 0 is reserved by JUCE itself (showMenuAsync's
    // callback passes 0 when the menu is dismissed without picking
    // anything), so these all start above that.
    constexpr int importItemId    = 1;
    constexpr int factoryItemBase = 10;
    constexpr int userItemBase    = 100;

    juce::PopupMenu menu;
    // Otherwise this (being a real top-level popup window, not a child
    // component of the editor) would draw with the OS/JUCE default look
    // rather than Plates' own -- see getPopupMenuFont()'s comment in
    // CustomLookAndFeel.h. Submenus (the Factory Presets one below)
    // inherit this automatically from their parent menu's window, so
    // this one call covers the whole menu tree.
    menu.setLookAndFeel (&lookAndFeel);
    menu.addItem (importItemId, "Import from file...");

    juce::PopupMenu factoryMenu;
    for (int i = 0; i < (int) factoryPresets.size(); ++i)
        factoryMenu.addItem (factoryItemBase + i, factoryPresets[(size_t) i].name);
    menu.addSubMenu ("Factory Presets", factoryMenu);

    menu.addSeparator();
    if (names.isEmpty())
    {
        menu.addItem (99, "No saved presets yet", false); // disabled -- nothing to pick
    }
    else
    {
        for (int i = 0; i < names.size(); ++i)
            menu.addItem (userItemBase + i, names[i]);
    }

    // showMenuAsync's callback can likewise fire after this editor is
    // closed/destroyed (the menu can stay open after the window that
    // spawned it is gone) -- same SafePointer guard as
    // showSavePresetDialog() above, rather than capturing a raw `this`.
    juce::Component::SafePointer<PlatesAudioProcessorEditor> safeThis (this);
    const int factoryCount = (int) factoryPresets.size();
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (loadPresetButton),
                         [safeThis, names, factoryCount, importItemId, factoryItemBase, userItemBase] (int result)
                         {
                             if (safeThis == nullptr)
                                 return;

                             if (result == importItemId)
                             {
                                 safeThis->importPresetFromFile();
                                 return;
                             }

                             const int factoryIndex = result - factoryItemBase;
                             if (juce::isPositiveAndBelow (factoryIndex, factoryCount))
                             {
                                 safeThis->processorRef.loadFactoryPreset (factoryIndex);
                                 safeThis->refreshPresetDisplay();
                                 return;
                             }

                             const int userIndex = result - userItemBase;
                             if (! juce::isPositiveAndBelow (userIndex, names.size()))
                                 return; // dismissed, or the disabled placeholder item

                             if (safeThis->processorRef.loadUserPreset (names[userIndex]))
                                 safeThis->refreshPresetDisplay();
                         });
}

void PlatesAudioProcessorEditor::importPresetFromFile()
{
    // Defaults to opening right in the presets folder -- still handy for
    // re-importing/duplicating an existing one -- but, being a real OS
    // file browser, the user can navigate anywhere from there: Downloads,
    // Desktop, wherever a .platespreset file someone sent them actually
    // landed.
    presetImportChooser = std::make_unique<juce::FileChooser> (
        "Import a Plates preset...",
        PlatesAudioProcessor::getUserPresetsFolder(),
        "*.platespreset");

    constexpr auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    // Same SafePointer guard as every other async callback in this file --
    // the editor can close while this dialog is still open.
    juce::Component::SafePointer<PlatesAudioProcessorEditor> safeThis (this);
    presetImportChooser->launchAsync (flags, [safeThis] (const juce::FileChooser& chooser)
    {
        if (safeThis == nullptr)
            return;

        const auto file = chooser.getResult();
        if (file != juce::File() && safeThis->processorRef.importUserPreset (file))
            safeThis->refreshPresetDisplay();

        // Reset AFTER using the chooser above -- launchAsync's own docs
        // warn that deleting the FileChooser is how you'd cancel it, so
        // this waits until the result has actually been read out.
        safeThis->presetImportChooser.reset();
    });
}

//==============================================================================
void PlatesAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (PlatesColours::background);

    paintWordmark (g, wordmarkBounds, 22.0f);

    // ---- Main panel chassis -- a rounded box with a soft outer glow and
    // a 2px light-orange border, filled a shade lighter than the chassis
    // background -- same construction as the rest of the plugin family,
    // recoloured for Plates' own palette. ----
    auto panelF = mainPanelBounds.toFloat();
    g.setColour (PlatesColours::lightOrange.withAlpha (0.08f));
    g.fillRoundedRectangle (panelF.expanded (6.0f), 14.0f);

    g.setColour (PlatesColours::panelAlt);
    g.fillRoundedRectangle (panelF, 10.0f);
    g.setColour (PlatesColours::lightOrange);
    g.drawRoundedRectangle (panelF.reduced (1.0f), 10.0f, 2.0f);

    // ---- Zone outlines -- a plain thin border per zone. ----
    auto drawZone = [&] (juce::Rectangle<int> zone)
    {
        g.setColour (PlatesColours::borderFaint2);
        g.drawRoundedRectangle (zone.toFloat().reduced (0.5f), 6.0f, 1.0f);
    };
    drawZone (inputZone);
    drawZone (plateZone);
    drawZone (outputZone);
    drawZone (modulationZone);
    drawZone (toneZone);

    // ---- Divider between row 1 and row 2 ----
    const int dividerY = (inputZone.getBottom() + modulationZone.getY()) / 2;
    g.setColour (PlatesColours::borderFaint);
    g.drawHorizontalLine (dividerY, (float) mainPanelBounds.getX() + 16.0f, (float) mainPanelBounds.getRight() - 16.0f);

    // ---- Header / preset-bar / footer separators ----
    g.setColour (PlatesColours::borderFaint);
    g.drawHorizontalLine (presetBarBounds.getBottom() + 3, (float) mainPanelBounds.getX(), (float) mainPanelBounds.getRight());
    g.drawHorizontalLine (footerBounds.getY() - 6, (float) mainPanelBounds.getX(), (float) mainPanelBounds.getRight());
}

void PlatesAudioProcessorEditor::resized()
{
    aboutView.setBounds (getLocalBounds());

    auto area = getLocalBounds().reduced (16, 12);

    headerBounds = area.removeFromTop (56);
    area.removeFromTop (6);
    presetBarBounds = area.removeFromTop (34);
    area.removeFromTop (10);
    footerBounds = area.removeFromBottom (84);
    area.removeFromBottom (10);
    mainPanelBounds = area;

    // ---- Header ----
    {
        auto headerWorking = headerBounds;
        auto aboutSlot = headerWorking.removeFromRight (34);
        aboutButton.setBounds (aboutSlot.withSizeKeepingCentre (26, 26));

        // Brand block centred across the FULL header row (not the
        // button-trimmed copy above), with the about button absolutely
        // overlaid in the corner rather than participating in that
        // centring.
        auto brand = headerBounds;
        bylineLabel.setBounds (brand.removeFromTop (18));
        wordmarkBounds = brand.removeFromTop (30);
    }

    // ---- Preset display -- [LOAD] gap [<] [LCD] [>] gap [SAVE], all
    // centred as one group in the preset bar. ----
    {
        constexpr int prevNextWidth = 28;
        constexpr int saveLoadWidth = 56;
        constexpr int gap = 8;
        constexpr int displayWidth = 192;
        constexpr int barWidth = saveLoadWidth * 2 + prevNextWidth * 2 + displayWidth + gap * 2;

        auto bar = juce::Rectangle<int> (barWidth, presetBarBounds.getHeight())
                       .withCentre (presetBarBounds.getCentre());
        loadPresetButton.setBounds (bar.removeFromLeft (saveLoadWidth));
        bar.removeFromLeft (gap);
        savePresetButton.setBounds (bar.removeFromRight (saveLoadWidth));
        bar.removeFromRight (gap);
        prevPresetButton.setBounds (bar.removeFromLeft (prevNextWidth));
        nextPresetButton.setBounds (bar.removeFromRight (prevNextWidth));
        presetLcdLabel.setBounds (bar);
    }

    // ---- Main panel zones ----
    auto panelInner = mainPanelBounds.reduced (16, 14);
    auto row1 = panelInner.removeFromTop ((panelInner.getHeight() - 14) / 2);
    panelInner.removeFromTop (14);
    auto row2 = panelInner;

    inputZone = row1.removeFromLeft (190);
    row1.removeFromLeft (10);
    outputZone = row1.removeFromRight (220);
    row1.removeFromRight (10);
    plateZone = row1; // takes whatever's left

    modulationZone = row2.removeFromLeft (300);
    row2.removeFromLeft (10);
    toneZone = row2;

    // ---- Shared zone-content helpers ----
    auto zoneContent = [] (juce::Rectangle<int> zone, juce::Label& title) -> juce::Rectangle<int>
    {
        auto inner = zone.reduced (10, 8);
        title.setBounds (inner.removeFromTop (18));
        inner.removeFromTop (4);
        return inner;
    };

    auto layoutKnob = [] (KnobWithLabel& knob, juce::Rectangle<int> slot)
    {
        auto labelSlot = slot.removeFromBottom (28);
        knob.slider.setBounds (slot.reduced (4));
        knob.label.setBounds (labelSlot);
    };

    auto layoutFader = [] (juce::Slider& slider, juce::Label& label, juce::Rectangle<int> slot,
                           juce::Label* valueLabel = nullptr)
    {
        if (valueLabel != nullptr)
            valueLabel->setBounds (slot.removeFromTop (18));
        auto labelSlot = slot.removeFromBottom (16);
        slider.setBounds (slot.reduced (16, 4));
        label.setBounds (labelSlot);
    };

    // ---- Input ----
    {
        auto content = zoneContent (inputZone, inputTitle);
        const int w = content.getWidth() / 3;
        layoutKnob (inputMixKnob, content.removeFromLeft (w));
        layoutKnob (lowCutKnob,   content.removeFromLeft (w));
        layoutKnob (highCutKnob,  content);
    }

    // ---- Plate ----
    {
        auto content = zoneContent (plateZone, plateTitle);
        const int w = content.getWidth() / 4;
        layoutKnob (predelayKnob,  content.removeFromLeft (w));
        layoutKnob (sizeKnob,      content.removeFromLeft (w));
        layoutKnob (decayKnob,     content.removeFromLeft (w));
        layoutKnob (diffusionKnob, content);
    }

    // ---- Output ----
    {
        auto content = zoneContent (outputZone, outputTitle);
        const int w = content.getWidth() / 4;
        layoutFader (mixSlider, mixLabel, content.removeFromLeft (w), &mixValueLabel);
        layoutFader (widthSlider,    widthLabel,    content.removeFromLeft (w));
        layoutFader (earlyOutSlider, earlyOutLabel, content.removeFromLeft (w));
        layoutFader (lateOutSlider,  lateOutLabel,  content);
    }

    // ---- Modulation ----
    {
        auto content = zoneContent (modulationZone, modulationTitle);
        const int w = content.getWidth() / 2;
        layoutKnob (modAmountKnob, content.removeFromLeft (w));
        layoutKnob (modRateKnob,   content);
    }

    // ---- Tone ----
    {
        auto content = zoneContent (toneZone, toneTitle);
        const int w = content.getWidth() / 3;
        layoutKnob (lowShelfKnob,  content.removeFromLeft (w));
        layoutKnob (highShelfKnob, content.removeFromLeft (w));
        layoutKnob (dampingKnob,   content);
    }

    // ---- Performance (always visible, below both rows) ----
    {
        auto footer = footerBounds;
        performanceCaption.setBounds (footer.removeFromTop (19));
        footer.removeFromTop (6);

        auto switchesRow = footer;
        const int w = switchesRow.getWidth() / 3;

        auto layoutFooterSwitch = [] (juce::ToggleButton& button, juce::Label& label, juce::Rectangle<int> slot)
        {
            auto labelSlot = slot.removeFromBottom (17);
            button.setBounds (slot.withSizeKeepingCentre (64, 24));
            label.setBounds (labelSlot);
        };

        layoutFooterSwitch (freezeSwitch, freezeLabel, switchesRow.removeFromLeft (w));
        layoutFooterSwitch (bypassSwitch, bypassLabel, switchesRow.removeFromLeft (w));

        auto reseedSlot = switchesRow;
        reseedSlot.removeFromBottom (14); // matches the switches' label-row height, so Reseed lines up with them even though it has no separate label
        reseedButton.setBounds (reseedSlot.withSizeKeepingCentre (72, 24));
    }
}

//==============================================================================
void PlatesAudioProcessorEditor::setNormalControlsVisible (bool visible)
{
    // A generic sweep over every direct child rather than an explicit
    // named list -- same pattern the rest of the plugin family uses.
    // aboutView and aboutButton are the only two children never swept
    // here: aboutButton must stay clickable in both states (it's what
    // flips back), and aboutView manages its own visibility via
    // aboutButtonClicked() below.
    for (int i = 0; i < getNumChildComponents(); ++i)
    {
        auto* child = getChildComponent (i);
        if (child == &aboutView || child == &aboutButton)
            continue;
        child->setVisible (visible);
    }
}

void PlatesAudioProcessorEditor::aboutButtonClicked()
{
    showingAbout = ! showingAbout;
    aboutButton.setButtonText (showingAbout ? juce::CharPointer_UTF8 ("\xc3\x97") // "x"
                                             : "i");
    setNormalControlsVisible (! showingAbout);
    aboutView.setVisible (showingAbout);
    aboutButton.toFront (false);
}
