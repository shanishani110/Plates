/*
    PluginProcessor.cpp
    --------------------
    See the big comment at the top of PluginProcessor.h for how Plates'
    small, classic-plate-reverb knob set maps onto Ghost Note Audio's
    CloudSeedCore engine, and why each fixed/default value was chosen.
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include <limits>
#include <cmath>

// Parameter is a namespace of plain int constants (Cloudseed::Parameter::
// InputMix, etc. -- see cloudseed-core/Parameters.h). A namespace alias
// makes "Parameter" mean "Cloudseed::Parameter" here, so every call site
// below can write the short form.
namespace Parameter = Cloudseed::Parameter;

//==============================================================================
PlatesAudioProcessor::PlatesAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    // CloudSeedCore's ReverbController wants a samplerate at construction
    // time; 48000 is just a safe starting guess -- prepareToPlay() below
    // calls SetSamplerate() with the host's real rate before any audio
    // actually flows.
    reverb = std::make_unique<Cloudseed::ReverbController> (48000);

    params.inputMix = apvts.getRawParameterValue (ParamIDs::inputMix);
    params.lowCut   = apvts.getRawParameterValue (ParamIDs::lowCut);
    params.highCut  = apvts.getRawParameterValue (ParamIDs::highCut);

    params.predelay  = apvts.getRawParameterValue (ParamIDs::predelay);
    params.size      = apvts.getRawParameterValue (ParamIDs::size);
    params.decay     = apvts.getRawParameterValue (ParamIDs::decay);
    params.diffusion = apvts.getRawParameterValue (ParamIDs::diffusion);

    params.modAmount = apvts.getRawParameterValue (ParamIDs::modAmount);
    params.modRate   = apvts.getRawParameterValue (ParamIDs::modRate);

    params.lowShelf  = apvts.getRawParameterValue (ParamIDs::lowShelf);
    params.highShelf = apvts.getRawParameterValue (ParamIDs::highShelf);
    params.damping   = apvts.getRawParameterValue (ParamIDs::damping);

    params.mix      = apvts.getRawParameterValue (ParamIDs::mix);
    params.width    = apvts.getRawParameterValue (ParamIDs::width);
    params.earlyOut = apvts.getRawParameterValue (ParamIDs::earlyOut);
    params.lateOut  = apvts.getRawParameterValue (ParamIDs::lateOut);

    params.freeze = apvts.getRawParameterValue (ParamIDs::freeze);
    params.bypass = apvts.getRawParameterValue (ParamIDs::bypass);

    params.seedTap           = apvts.getRawParameterValue (ParamIDs::seedTap);
    params.seedDiffusion     = apvts.getRawParameterValue (ParamIDs::seedDiffusion);
    params.seedDelay         = apvts.getRawParameterValue (ParamIDs::seedDelay);
    params.seedPostDiffusion = apvts.getRawParameterValue (ParamIDs::seedPostDiffusion);
}

PlatesAudioProcessor::~PlatesAudioProcessor() = default;

//==============================================================================
void PlatesAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    silenceBuffer.setSize (1, samplesPerBlock);
    silenceBuffer.clear();

    dryScratchBuffer.setSize (2, samplesPerBlock);

    // Some hosts call prepareToPlay() again with the EXACT same sample
    // rate and block size it already had -- Cubase does this as a side
    // effect of some of its own internal track reconfiguration (this bit
    // CloudShade for real -- see that project's own history), completely
    // unrelated to the audio format actually changing. When that
    // happens, skip re-priming the engine from scratch.
    if (sampleRate == lastPreparedSampleRate && samplesPerBlock == lastPreparedSamplesPerBlock)
        return;

    lastPreparedSampleRate = sampleRate;
    lastPreparedSamplesPerBlock = samplesPerBlock;

    reverb->SetSamplerate ((int) sampleRate);
    reverb->ClearBuffers();

    pushFixedParametersToEngine();

    // Forget whatever was previously sent for the live parameters, so the
    // very next processBlock() does one full push to bring the freshly
    // (re)configured engine fully up to date -- see setEngineParameter().
    lastSentValue.fill (std::numeric_limits<float>::quiet_NaN());
}

void PlatesAudioProcessor::releaseResources()
{
    // Deliberately does NOT call reverb->ClearBuffers() here -- see
    // CloudShade's PluginProcessor.cpp for the full story of why an
    // unconditional clear here caused an audible click under Cubase's
    // ASIO-Guard track-selection behaviour. releaseResources() means
    // "the host is pausing/stopping playback", not "the audio format is
    // changing" -- a genuine format change still clears everything
    // correctly via prepareToPlay()'s own reverb->ClearBuffers() call.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool PlatesAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo in, stereo out -- Plates doesn't support mono or surround
    // configurations.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() != juce::AudioChannelSet::mono())
        return false;

    return true;
}
#endif

//==============================================================================
void PlatesAudioProcessor::pushFixedParametersToEngine()
{
    // ---- Always-on flags -- every one of CloudSeedCore's 45 parameters
    // has to be set to something, and these are the ones with no knob of
    // their own. ----
    reverb->SetParameter (Parameter::Interpolation, 1.0);       // best-quality interpolation, always
    reverb->SetParameter (Parameter::LowCutEnabled, 1.0);
    reverb->SetParameter (Parameter::HighCutEnabled, 1.0);
    reverb->SetParameter (Parameter::TapEnabled, 1.0);
    reverb->SetParameter (Parameter::EarlyDiffuseEnabled, 1.0);
    reverb->SetParameter (Parameter::LateDiffuseEnabled, 1.0);
    reverb->SetParameter (Parameter::EqLowShelfEnabled, 1.0);
    reverb->SetParameter (Parameter::EqHighShelfEnabled, 1.0);
    reverb->SetParameter (Parameter::EqLowpassEnabled, 1.0);

    // Permanently zero the engine's OWN internal dry/wet blend -- Mix is
    // a true crossfade done at the plugin level in processBlock(), same
    // proven design as CloudShade's own Mix knob (see that project's
    // PluginProcessor.cpp for the full reasoning).
    reverb->SetParameter (Parameter::DryOut, 0.0);

    // ---- Early reflections -- fixed dense and SHORT. A plate doesn't
    // have a spacious early-reflection field the way a room or hall
    // does; the reflection off a driven metal sheet builds almost
    // instantly and densely. TapCount 0.7 -> ~179 taps (dense), TapDecay
    // 0.8 -> a fast, natural-feeling build, TapLength 0.15 -> ~160ms
    // window (short, vs. CloudShade's own ~987ms cloud-scale value). ----
    reverb->SetParameter (Parameter::TapCount, 0.7);
    reverb->SetParameter (Parameter::TapDecay, 0.8);
    reverb->SetParameter (Parameter::TapLength, 0.15);

    // ---- Diffuser stage counts -- fixed near maximum on both stages.
    // The Diffusion knob (see pushLiveParametersToEngine()) controls
    // FEEDBACK/density feel; the number of allpass stages doing the
    // actual smearing stays high and fixed, which is what gives a plate
    // its dense, smooth, almost metallic decay rather than a countable
    // series of echoes. ----
    reverb->SetParameter (Parameter::EarlyDiffuseCount, 0.85); // ~11 stages
    reverb->SetParameter (Parameter::LateDiffuseCount, 0.85);  // ~8 stages

    // ---- Diffuser per-stage delay + mod -- fast/tight (short delay
    // times build density quickly, the way a plate's own internal
    // reflections do) and close to static (real plates have at most a
    // faint warble, not a lush chorus-y movement). ----
    reverb->SetParameter (Parameter::EarlyDiffuseDelay, 0.2);     // ~28ms
    reverb->SetParameter (Parameter::EarlyDiffuseModAmount, 0.1);
    reverb->SetParameter (Parameter::EarlyDiffuseModRate, 0.2);   // ~0.08Hz, subtle
    reverb->SetParameter (Parameter::LateDiffuseDelay, 0.2);      // ~28ms
    reverb->SetParameter (Parameter::LateDiffuseModAmount, 0.1);
    reverb->SetParameter (Parameter::LateDiffuseModRate, 0.2);    // ~0.08Hz, subtle

    // ---- Tank line count -- fixed at maximum (12 parallel lines) for
    // the smoothest, densest possible late-field texture. ----
    reverb->SetParameter (Parameter::LateLineCount, 1.0);

    // Post-diffusion tank routing -- matches CloudShade's own good-
    // sounding choice; there's no Pre/Post switch in this smaller
    // control set.
    reverb->SetParameter (Parameter::LateMode, 1.0);

    // ---- Fixed EQ shelf frequencies -- the Low Shelf/High Shelf knobs
    // each control that band's gain (see pushLiveParametersToEngine());
    // the frequency each shelf sits at stays fixed here, tuned for a
    // plate's own voicing rather than reusing CloudShade's cloud-tuned
    // values. EqLowFreq 0.35 -> ~170Hz, EqHighFreq 0.5 -> ~5.1kHz. ----
    reverb->SetParameter (Parameter::EqLowFreq, 0.35);
    reverb->SetParameter (Parameter::EqHighFreq, 0.5);
}

void PlatesAudioProcessor::setEngineParameter (int paramId, double value)
{
    auto& cached = lastSentValue[(size_t) paramId];

    // NaN never compares equal to anything, including another NaN -- so
    // this is also how the very first call for a given paramId always
    // gets through, since lastSentValue starts out entirely NaN (see
    // prepareToPlay()).
    if (value != (double) cached)
    {
        reverb->SetParameter (paramId, value);
        cached = (float) value;
    }
}

void PlatesAudioProcessor::pushLiveParametersToEngine (bool frozen)
{
    // ---- Input ----
    setEngineParameter (Parameter::InputMix, params.inputMix->load());
    setEngineParameter (Parameter::LowCut,   params.lowCut->load());
    setEngineParameter (Parameter::HighCut,  params.highCut->load());

    // ---- Plate ----
    setEngineParameter (Parameter::TapPredelay, params.predelay->load());
    setEngineParameter (Parameter::LateLineSize, params.size->load());

    // Diffusion drives both diffuser stages' FEEDBACK together -- one
    // knob standing in for a pair, the same "combo knob" idea CloudShade
    // uses for its own Mod knobs (see that project's big header comment).
    // Freeze pushes both feedbacks to lossless (1.0) as well as the
    // tank's decay below, so whatever's already diffusing/circulating
    // keeps going instead of dying away.
    setEngineParameter (Parameter::EarlyDiffuseFeedback, frozen ? 1.0 : params.diffusion->load());
    setEngineParameter (Parameter::LateDiffuseFeedback,  frozen ? 1.0 : params.diffusion->load());

    setEngineParameter (Parameter::LateLineDecay, frozen ? 1.0 : params.decay->load());

    // ---- Modulation ----
    setEngineParameter (Parameter::LateLineModAmount, params.modAmount->load());
    setEngineParameter (Parameter::LateLineModRate,   params.modRate->load());

    // ---- Tone ----
    setEngineParameter (Parameter::EqLowGain,  params.lowShelf->load());
    setEngineParameter (Parameter::EqHighGain, params.highShelf->load());

    // Damping is INVERTED against the engine's own EqCutoff -- EqCutoff
    // is a lowpass cutoff frequency (higher = brighter, less damped), but
    // a real plate's damping control works the other way round: turning
    // damping UP makes it DARKER. 1 - damping keeps the on-screen knob
    // behaving the way anyone who's touched a real plate (or a plate
    // plugin modelled on one) already expects.
    setEngineParameter (Parameter::EqCutoff, 1.0 - params.damping->load());

    // ---- Output ----
    // DryOut itself is never pushed here -- it's permanently fixed at 0
    // in pushFixedParametersToEngine() now that Mix is a true dry/wet
    // crossfade done in processBlock().
    setEngineParameter (Parameter::EqCrossSeed, params.width->load());
    setEngineParameter (Parameter::EarlyOut, params.earlyOut->load());
    setEngineParameter (Parameter::LateOut,  params.lateOut->load());

    // ---- Texture seeds (rolled by the Reseed button, see reseedTexture()) ----
    setEngineParameter (Parameter::SeedTap,           params.seedTap->load());
    setEngineParameter (Parameter::SeedDiffusion,     params.seedDiffusion->load());
    setEngineParameter (Parameter::SeedDelay,         params.seedDelay->load());
    setEngineParameter (Parameter::SeedPostDiffusion, params.seedPostDiffusion->load());
}

//==============================================================================
void PlatesAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const bool bypassed = params.bypass->load() > 0.5f;
    if (bypassed)
        return; // buffer already holds the untouched input -- true passthrough

    const bool frozen = params.freeze->load() > 0.5f;
    pushLiveParametersToEngine (frozen);

    const int numInputChannels = getTotalNumInputChannels();

    float* inL = numInputChannels >= 1 ? buffer.getWritePointer (0) : silenceBuffer.getWritePointer (0);
    float* inR = numInputChannels >= 2 ? buffer.getWritePointer (1) : inL;

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

    if (frozen)
    {
        inL = silenceBuffer.getWritePointer (0);
        inR = silenceBuffer.getWritePointer (0);
    }

    // ---- Mix (dry/wet) -- same technique as CloudShade. Capture
    // whatever's actually about to go INTO the engine before Process()
    // overwrites the buffer in place (outL/outR alias inL/inR in the
    // normal, non-Freeze case). ----
    dryScratchBuffer.copyFrom (0, 0, inL, numSamples);
    dryScratchBuffer.copyFrom (1, 0, inR, numSamples);

    reverb->Process (inL, inR, outL, outR, numSamples);

    // Equal-power crossfade -- keeps perceived loudness roughly constant
    // across the whole Mix sweep instead of dipping in the middle.
    const float mix = params.mix->load();
    const float dryGain = std::cos (mix * juce::MathConstants<float>::halfPi);
    const float wetGain = std::sin (mix * juce::MathConstants<float>::halfPi);

    const float* dryL = dryScratchBuffer.getReadPointer (0);
    const float* dryR = dryScratchBuffer.getReadPointer (1);
    for (int i = 0; i < numSamples; ++i)
    {
        outL[i] = dryGain * dryL[i] + wetGain * outL[i];
        outR[i] = dryGain * dryR[i] + wetGain * outR[i];
    }
}

//==============================================================================
juce::AudioProcessorEditor* PlatesAudioProcessor::createEditor()
{
    return new PlatesAudioProcessorEditor (*this);
}

bool PlatesAudioProcessor::hasEditor() const { return true; }

//==============================================================================
const juce::String PlatesAudioProcessor::getName() const { return JucePlugin_Name; }

bool PlatesAudioProcessor::acceptsMidi() const { return false; }
bool PlatesAudioProcessor::producesMidi() const { return false; }
bool PlatesAudioProcessor::isMidiEffect() const { return false; }

double PlatesAudioProcessor::getTailLengthSeconds() const
{
    // CloudSeedCore's decay parameter tops out at 60 seconds -- report
    // that as the worst case so hosts don't cut the tail off early, even
    // though Plates' own Decay knob is tuned toward a much shorter,
    // plate-appropriate range by default.
    return 60.0;
}

//==============================================================================
int PlatesAudioProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }
int PlatesAudioProcessor::getCurrentProgram() { return currentPresetIndex; }
void PlatesAudioProcessor::setCurrentProgram (int index) { loadFactoryPreset (index); }

const juce::String PlatesAudioProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    if (juce::isPositiveAndBelow (index, presets.size()))
        return presets[(size_t) index].name;
    return {};
}

void PlatesAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void PlatesAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentPresetIndex", currentPresetIndex, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void PlatesAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    auto newState = juce::ValueTree::fromXml (*xml);
    currentPresetIndex = newState.getProperty ("currentPresetIndex", 0);
    apvts.replaceState (newState);
}

//==============================================================================
void PlatesAudioProcessor::reseedTexture()
{
    juce::Random rng (juce::Time::currentTimeMillis());

    auto roll = [&] (const juce::String& paramID)
    {
        if (auto* p = apvts.getParameter (paramID))
            p->setValueNotifyingHost (rng.nextFloat());
    };

    roll (ParamIDs::seedTap);
    roll (ParamIDs::seedDiffusion);
    roll (ParamIDs::seedDelay);
    roll (ParamIDs::seedPostDiffusion);
}

void PlatesAudioProcessor::loadFactoryPreset (int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, presets.size()))
        return;

    for (auto& kv : presets[(size_t) index].values)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (kv.second);

    currentPresetIndex = index;

    // Selecting a factory preset always exits "user preset" display mode
    // -- see getPresetDisplayText() and getCurrentUserPresetName().
    apvts.state.setProperty ("userPresetName", "", nullptr);
}

//==============================================================================
// ---- User presets -- same proven pattern as CloudShade/ANALOG SIXTY,
// just under Plates' own file extension/folder name. ----
juce::File PlatesAudioProcessor::getUserPresetsFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Shani Arshad")
               .getChildFile ("Plates")
               .getChildFile ("Presets");
}

juce::StringArray PlatesAudioProcessor::getUserPresetNames() const
{
    juce::StringArray names;
    const auto folder = getUserPresetsFolder();

    if (! folder.isDirectory())
        return names; // nothing saved yet -- not an error, just an empty list

    for (const auto& entry : juce::RangedDirectoryIterator (folder, false, "*.platespreset"))
        names.add (entry.getFile().getFileNameWithoutExtension());

    names.sort (true); // case-insensitive alphabetical
    return names;
}

bool PlatesAudioProcessor::saveCurrentStateAsUserPreset (const juce::String& rawName)
{
    auto name = rawName.trim();
    if (name.isEmpty())
        return false;

    static const juce::String illegalFilenameChars = "\\/:*?\"<>|";
    juce::String sanitisedName;
    for (auto character : name)
        sanitisedName << (illegalFilenameChars.containsChar (character) ? juce::juce_wchar ('_') : character);
    name = sanitisedName;

    auto folder = getUserPresetsFolder();
    if (! folder.isDirectory() && ! folder.createDirectory())
        return false;

    auto stateCopy = apvts.copyState();
    stateCopy.setProperty ("userPresetName", name, nullptr);

    auto xml = stateCopy.createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (name + ".platespreset")))
        return false;

    apvts.state.setProperty ("userPresetName", name, nullptr);
    currentPresetIndex = -1;
    return true;
}

bool PlatesAudioProcessor::loadUserPreset (const juce::String& name)
{
    auto file = getUserPresetsFolder().getChildFile (name + ".platespreset");
    auto xml = juce::XmlDocument::parse (file);

    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    apvts.state.setProperty ("userPresetName", name, nullptr);
    currentPresetIndex = -1;
    return true;
}

bool PlatesAudioProcessor::importUserPreset (const juce::File& sourceFile)
{
    if (! sourceFile.existsAsFile())
        return false;

    auto xml = juce::XmlDocument::parse (sourceFile);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    auto name = sourceFile.getFileNameWithoutExtension().trim();
    if (name.isEmpty())
        return false;

    static const juce::String illegalFilenameChars = "\\/:*?\"<>|";
    juce::String sanitisedName;
    for (auto character : name)
        sanitisedName << (illegalFilenameChars.containsChar (character) ? juce::juce_wchar ('_') : character);
    name = sanitisedName;

    auto folder = getUserPresetsFolder();
    if (! folder.isDirectory() && ! folder.createDirectory())
        return false;

    auto destFile = folder.getChildFile (name + ".platespreset");
    int suffix = 2;
    while (destFile.existsAsFile())
    {
        destFile = folder.getChildFile (name + " " + juce::String (suffix) + ".platespreset");
        ++suffix;
    }

    if (! sourceFile.copyFileTo (destFile))
        return false;

    if (! loadUserPreset (destFile.getFileNameWithoutExtension()))
        return false;

    apvts.state.setProperty ("userPresetName", destFile.getFileNameWithoutExtension(), nullptr);
    currentPresetIndex = -1;
    return true;
}

juce::String PlatesAudioProcessor::getPresetDisplayText() const
{
    const auto userName = getCurrentUserPresetName();
    if (userName.isNotEmpty())
        return "USER - " + userName.toUpperCase();

    const auto& presets = getFactoryPresets();
    if (juce::isPositiveAndBelow (currentPresetIndex, presets.size()))
        return "PRESET " + juce::String (currentPresetIndex + 1).paddedLeft ('0', 2) + " - "
               + presets[(size_t) currentPresetIndex].name.toUpperCase();

    return "NO PRESET";
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout PlatesAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    const juce::NormalisableRange<float> unitRange (0.0f, 1.0f);

    auto addFloat = [&] (const juce::String& id, const juce::String& name, float defaultValue)
    {
        params.push_back (std::make_unique<juce::AudioParameterFloat> (id, name, unitRange, defaultValue));
    };

    auto addBool = [&] (const juce::String& id, const juce::String& name, bool defaultValue)
    {
        params.push_back (std::make_unique<juce::AudioParameterBool> (id, name, defaultValue));
    };

    // Same percent-formatting float CloudShade's own Mix knob uses --
    // displays as "0%".."100%" wherever a host or this plugin's own UI
    // shows it, instead of a raw 0..1 knob position.
    auto addPercentFloat = [&] (const juce::String& id, const juce::String& name, float defaultValue)
    {
        auto attributes = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
            .withValueFromStringFunction ([] (const juce::String& text) { return text.getFloatValue() / 100.0f; });
        params.push_back (std::make_unique<juce::AudioParameterFloat> (id, name, unitRange, defaultValue, attributes));
    };

    // Defaults throughout aim for a bright, medium-length, classic plate
    // sound the moment the plugin loads -- see the big comment at the
    // top of PluginProcessor.h for how each of these was actually chosen
    // (verified against cloudseed-core's own scaling curves, not guessed).

    // ---- Input ----
    addFloat (ParamIDs::inputMix, "Input Mix", 0.25f);
    addFloat (ParamIDs::lowCut,   "Low Cut",   0.42f);
    addFloat (ParamIDs::highCut,  "High Cut",  0.82f);

    // ---- Plate ----
    addFloat (ParamIDs::predelay,  "Predelay",  0.02f);
    addFloat (ParamIDs::size,      "Size",      0.42f);
    addFloat (ParamIDs::decay,     "Decay",     0.5f);
    addFloat (ParamIDs::diffusion, "Diffusion", 0.78f);

    // ---- Modulation ----
    addFloat (ParamIDs::modAmount, "Mod Amount", 0.2f);
    addFloat (ParamIDs::modRate,   "Mod Rate",   0.25f);

    // ---- Tone ----
    addFloat (ParamIDs::lowShelf,  "Low Shelf",  0.75f);
    addFloat (ParamIDs::highShelf, "High Shelf", 0.85f);
    addFloat (ParamIDs::damping,   "Damping",    0.3f);

    // ---- Output ----
    // Mix defaults to 100% wet -- a freshly loaded plugin should be
    // fully wet until the user (or a factory preset) dials in some dry
    // signal deliberately. Same convention as CloudShade.
    addPercentFloat (ParamIDs::mix, "Mix", 1.0f);
    addFloat (ParamIDs::width,    "Width",      0.35f);
    addFloat (ParamIDs::earlyOut, "Early Level", 0.55f);
    addFloat (ParamIDs::lateOut,  "Late Level",  0.62f);

    // ---- Performance ----
    addBool (ParamIDs::freeze, "Freeze", false);
    addBool (ParamIDs::bypass, "Bypass", false);

    // ---- Hidden texture seeds -- not shown as knobs; see reseedTexture() ----
    addFloat (ParamIDs::seedTap,           "Seed: Tap",            0.4f);
    addFloat (ParamIDs::seedDiffusion,     "Seed: Diffusion",      0.5f);
    addFloat (ParamIDs::seedDelay,         "Seed: Delay",          0.6f);
    addFloat (ParamIDs::seedPostDiffusion, "Seed: Post-Diffusion", 0.45f);

    return { params.begin(), params.end() };
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PlatesAudioProcessor();
}
