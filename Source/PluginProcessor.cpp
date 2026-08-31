/*
    PluginProcessor.cpp
    --------------------
    See the big comment at the top of PluginProcessor.h for what changed
    when Plates moved from the CloudSeedCore-engine-retuned-for-plate-
    character approach to a real, from-scratch Dattorro topology (see
    Source/PlateEngine/DattorroPlate.h for the engine itself, and that
    file's own header comment for exactly which numbers are Dattorro's
    own verified design constants vs. this plugin's own additions).
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include <cmath>

//==============================================================================
namespace
{
    // Standard one-pole lowpass coefficient for a given cutoff frequency,
    // used to tune the post-tank Low Cut / High Cut trim filters (see
    // PluginProcessor.h -- these are this plugin's own addition, not part
    // of Dattorro's design). c close to 1.0 lets almost everything through
    // (cutoff near Nyquist); c close to 0.0 heavily smooths (cutoff near
    // DC). Same formula PlateDSPPrimitives.h's own header comment
    // describes for OnePoleFilter, just solved for a target -3dB point
    // instead of used as a free knob.
    float onePoleCoefficientForHz (float cutoffHz, float sampleRate)
    {
        const float clampedHz = juce::jlimit (1.0f, sampleRate * 0.49f, cutoffHz);
        return 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * clampedHz / sampleRate);
    }
}

//==============================================================================
PlatesAudioProcessor::PlatesAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    plate = std::make_unique<DattorroPlate>();

    params.inputLevel = apvts.getRawParameterValue (ParamIDs::inputLevel);
    params.predelay   = apvts.getRawParameterValue (ParamIDs::predelay);
    params.bandwidth  = apvts.getRawParameterValue (ParamIDs::bandwidth);
    params.diffusion  = apvts.getRawParameterValue (ParamIDs::diffusion);

    params.size           = apvts.getRawParameterValue (ParamIDs::size);
    params.decay          = apvts.getRawParameterValue (ParamIDs::decay);
    params.decayDiffusion = apvts.getRawParameterValue (ParamIDs::decayDiffusion);
    params.damping        = apvts.getRawParameterValue (ParamIDs::damping);

    params.modDepth = apvts.getRawParameterValue (ParamIDs::modDepth);
    params.modRate  = apvts.getRawParameterValue (ParamIDs::modRate);

    params.lowCut  = apvts.getRawParameterValue (ParamIDs::lowCut);
    params.highCut = apvts.getRawParameterValue (ParamIDs::highCut);

    params.mix   = apvts.getRawParameterValue (ParamIDs::mix);
    params.width = apvts.getRawParameterValue (ParamIDs::width);

    params.freeze = apvts.getRawParameterValue (ParamIDs::freeze);
    params.bypass = apvts.getRawParameterValue (ParamIDs::bypass);
}

PlatesAudioProcessor::~PlatesAudioProcessor() = default;

//==============================================================================
void PlatesAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // Silent stand-in input fed to the engine while Freeze is on -- see
    // pushParametersToEngine() and processBlock() below. Cheap either
    // way (setSize() is already a no-op if the size hasn't changed), so
    // this always runs, even on the early-out below.
    silenceBuffer.setSize (1, samplesPerBlock);
    silenceBuffer.clear();

    // Sized (and, like silenceBuffer above, resized) unconditionally on
    // every prepareToPlay() call, even the redundant-same-config ones the
    // early-out below skips past -- cheap either way, and keeps it
    // correctly sized for whatever samplesPerBlock the host is using
    // right now. See processBlock() for how it's actually used.
    dryScratchBuffer.setSize (2, samplesPerBlock);

    // Some hosts call prepareToPlay() again with the EXACT same sample
    // rate and block size it already had -- Cubase does this as a side
    // effect of some of its own internal track reconfiguration (e.g.
    // moving a track in or out of ASIO-Guard when it's armed/disarmed),
    // completely unrelated to the audio format actually changing. When
    // that happens, skip re-priming the engine from scratch: plate->reset()
    // would cut off whatever reverb tail is currently ringing out for no
    // reason. A genuine sample-rate or block-size change still always
    // goes through the full re-prime below. Same fix CloudShade needed
    // after a real user-reported Cubase bug.
    if (sampleRate == lastPreparedSampleRate && samplesPerBlock == lastPreparedSamplesPerBlock)
        return;

    lastPreparedSampleRate = sampleRate;
    lastPreparedSamplesPerBlock = samplesPerBlock;

    // Allocates every delay buffer DattorroPlate will ever need at this
    // sample rate -- see DattorroPlate::prepare()'s own comment. Nothing
    // in pushParametersToEngine() or processBlock() allocates after this.
    plate->prepare (sampleRate, samplesPerBlock);
    plate->reset();

    for (int ch = 0; ch < 2; ++ch)
    {
        lowCutLowpassState[ch].reset();
        highCutFilter[ch].reset();
    }
}

void PlatesAudioProcessor::releaseResources()
{
    // Deliberately does NOT call plate->reset() here. releaseResources()
    // is "the host is pausing/stopping playback", not "the audio format
    // is changing" -- some hosts (Cubase, as a side effect of moving a
    // track in or out of ASIO-Guard on arm/disarm) call this and then
    // resume moments later with the exact same sample rate and block
    // size. Hard-zeroing every delay line's circulating state right then
    // would be an abrupt cut of whatever reverb tail is currently ringing
    // out. A genuine sample-rate or block-size change still clears
    // everything correctly -- that path is prepareToPlay()'s plate->reset()
    // call above, which still always runs when the format actually
    // changes. Same rationale as CloudShade's own releaseResources().
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool PlatesAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo out required; mono or stereo in allowed (mono gets
    // duplicated into both sides going into the engine -- see
    // processBlock()).
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() != juce::AudioChannelSet::mono())
        return false;

    return true;
}
#endif

//==============================================================================
void PlatesAudioProcessor::pushParametersToEngine (bool frozen)
{
    // ---- Real Dattorro parameters ----
    plate->setPredelayMs (params.predelay->load() * 250.0f);        // 0..1 -> 0-250ms
    plate->setBandwidth (params.bandwidth->load());
    plate->setInputDiffusion (params.diffusion->load());
    plate->setSize (params.size->load());
    plate->setDamping (params.damping->load());

    // Freeze pushes Decay and Decay Diffusion to their maximum, same
    // technique as CloudShade's Freeze pushing the CloudSeedCore tank's
    // decay/diffuser feedback to 1.0 -- whatever's already circulating in
    // the tank keeps circulating instead of decaying.
    plate->setDecay (frozen ? 1.0f : params.decay->load());
    plate->setDecayDiffusion (frozen ? 1.0f : params.decayDiffusion->load());

    // ---- This plugin's own additions ----
    plate->setModDepth (params.modDepth->load());

    const float modRateHz = 0.02f + params.modRate->load() * (4.0f - 0.02f); // 0..1 -> 0.02-4Hz
    plate->setModRateHz (modRateHz);

    // Post-tank Low Cut / High Cut trim -- applied in processBlock(),
    // just tuned here. Low Cut is built as a highpass from "signal minus
    // its own lowpass" (see lowCutLowpassState's declaration in the
    // header), so it's the LOWPASS coefficient at the Low Cut frequency
    // that's set here, same as High Cut's own filter.
    const float lowCutHz  = 20.0f   + params.lowCut->load()  * (500.0f   - 20.0f);   // 0..1 -> 20-500Hz
    const float highCutHz = 2000.0f + params.highCut->load() * (18000.0f - 2000.0f); // 0..1 -> 2000-18000Hz

    const float lowCutCoefficient  = onePoleCoefficientForHz (lowCutHz,  (float) currentSampleRate);
    const float highCutCoefficient = onePoleCoefficientForHz (highCutHz, (float) currentSampleRate);

    for (int ch = 0; ch < 2; ++ch)
    {
        lowCutLowpassState[ch].setCoefficient (lowCutCoefficient);
        highCutFilter[ch].setCoefficient (highCutCoefficient);
    }
}

//==============================================================================
void PlatesAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    // Clear any output channels beyond what we actually feed -- standard
    // JUCE housekeeping for hosts that hand over more channels than the
    // bus layout asked for.
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const bool bypassed = params.bypass->load() > 0.5f;
    if (bypassed)
        return; // buffer already holds the untouched input -- true passthrough

    const bool frozen = params.freeze->load() > 0.5f;
    pushParametersToEngine (frozen);

    const int numInputChannels = getTotalNumInputChannels();

    // Mono-in hosts get their one channel duplicated into both sides
    // going into the engine, same as feeding a mono source into any
    // stereo effect.
    float* inL = numInputChannels >= 1 ? buffer.getWritePointer (0) : silenceBuffer.getWritePointer (0);
    float* inR = numInputChannels >= 2 ? buffer.getWritePointer (1) : inL;

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

    if (frozen)
    {
        // Feed silence instead of the real input -- Decay/Decay Diffusion
        // are already maxed out above, so whatever's already circulating
        // in the tank keeps going without new material mixing in on top
        // of it.
        inL = silenceBuffer.getWritePointer (0);
        inR = silenceBuffer.getWritePointer (0);
    }

    // ---- Mix (dry/wet) ----
    // Capture whatever's actually about to go INTO the engine (the real
    // input, or silence during Freeze -- inL/inR already reflect that)
    // before the per-sample loop below overwrites outL/outR in place.
    // Capturing from inL/inR rather than the raw input also means Freeze
    // silences the dry side of the Mix blend too, consistently with the
    // wet side. Same technique as CloudShade.
    dryScratchBuffer.copyFrom (0, 0, inL, numSamples);
    dryScratchBuffer.copyFrom (1, 0, inR, numSamples);

    // 0..1 -> 0-200%, so the default (raw 0.5) is unity gain -- see
    // createParameterLayout().
    const float inputLevelGain = params.inputLevel->load() * 2.0f;
    // 0..1 -> 0-200% stereo-width multiplier on the wet signal's side
    // component -- default (raw 0.5) is unity, i.e. the plate's own
    // natural stereo image, untouched.
    const float widthMultiplier = params.width->load() * 2.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float wetL = inL[i] * inputLevelGain;
        float wetR = inR[i] * inputLevelGain;

        // Runs the sample through the full Dattorro topology in place --
        // completely replaces wetL/wetR with the 100% wet output (see
        // DattorroPlate::processStereo()'s own comment).
        plate->processStereo (wetL, wetR);

        // ---- Post-tank Low Cut / High Cut trim (this plugin's own
        // addition, not part of Dattorro's design -- see
        // PluginProcessor.h) ----
        wetL = highCutFilter[0].process (wetL);
        wetR = highCutFilter[1].process (wetR);

        const float lowpassedL = lowCutLowpassState[0].process (wetL);
        const float lowpassedR = lowCutLowpassState[1].process (wetR);
        wetL -= lowpassedL; // highpass = signal minus its own lowpass
        wetR -= lowpassedR;

        // ---- Width -- mid-side, wet signal only ----
        const float mid  = (wetL + wetR) * 0.5f;
        const float side = (wetL - wetR) * 0.5f * widthMultiplier;
        wetL = mid + side;
        wetR = mid - side;

        outL[i] = wetL;
        outR[i] = wetR;
    }

    // Equal-power crossfade: dryGain and wetGain trace a quarter-circle
    // against each other rather than a straight line, so the blend's
    // perceived loudness stays roughly constant across the whole sweep
    // instead of dipping in the middle the way dryGain = 1 - mix would.
    // mix = 0 is fully dry, mix = 1 is fully wet -- 100% wet is Plates'
    // default (see createParameterLayout()). Exactly CloudShade's own
    // Mix technique.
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
    // Dattorro's Decay parameter is a feedback coefficient, not a direct
    // seconds value -- there's no single exact number to report the way
    // CloudSeedCore's 60-second cap gave CloudShade. 10 seconds is a
    // generous, conservative estimate covering the tank's practical
    // range at high Decay settings, so hosts don't cut the tail off
    // early.
    return 10.0;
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

    // Belt-and-suspenders: explicitly re-push every parameter's value from
    // the restored tree via setValueNotifyingHost(). apvts.replaceState()
    // is supposed to sync every parameter on its own via its internal
    // ValueTree listener, and it does for the ordinary float parameters --
    // but pluginval's "Plugin state restoration" test caught Freeze and
    // Bypass specifically NOT sticking after a restore (each stayed at
    // whatever it had just been fuzzed to instead of returning to what the
    // restored state actually says). Walking the tree directly and forcing
    // each parameter's value through the public API sidesteps whatever
    // listener/timing quirk was dropping those two, regardless of the
    // exact cause.
    for (int i = 0; i < newState.getNumChildren(); ++i)
    {
        auto child = newState.getChild (i);
        if (! child.hasType ("PARAM"))
            continue;

        auto paramId = child.getProperty ("id").toString();
        if (auto* param = apvts.getParameter (paramId))
            param->setValueNotifyingHost ((float) (double) child.getProperty ("value", param->getValue()));
    }
}

//==============================================================================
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
// ---- User presets -- see the declarations in PluginProcessor.h for what
// each of these does and why. Ported unchanged from CloudShade's own
// proven pattern, just retargeted to Plates' own file extension/folder
// name. ----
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

    // Swapped out for underscores rather than rejected outright, so
    // whatever the user typed still becomes SOME preset -- this also
    // means the file on disk, this name property, and what
    // getUserPresetNames() later lists back are always exactly the same
    // string, with nothing to fall out of sync.
    static const juce::String illegalFilenameChars = "\\/:*?\"<>|";
    juce::String sanitisedName;
    for (auto character : name)
        sanitisedName << (illegalFilenameChars.containsChar (character) ? juce::juce_wchar ('_') : character);
    name = sanitisedName;

    auto folder = getUserPresetsFolder();
    if (! folder.isDirectory() && ! folder.createDirectory())
        return false;

    // Stamp the name onto a COPY of the state and write that to disk
    // first -- the live apvts.state (and so getCurrentUserPresetName(),
    // and whatever the DAW's own session save embeds) is only updated
    // once the file is actually confirmed written below. Otherwise a
    // failed write (disk full, permissions, the folder vanishing between
    // the check above and here) would leave the plugin claiming a name
    // that was never actually saved to anything.
    auto stateCopy = apvts.copyState();
    stateCopy.setProperty ("userPresetName", name, nullptr);

    auto xml = stateCopy.createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (name + ".platespreset")))
        return false;

    apvts.state.setProperty ("userPresetName", name, nullptr);
    currentPresetIndex = -1; // no longer showing any factory preset -- see getPresetDisplayText()
    return true;
}

bool PlatesAudioProcessor::loadUserPreset (const juce::String& name)
{
    auto file = getUserPresetsFolder().getChildFile (name + ".platespreset");
    auto xml = juce::XmlDocument::parse (file);

    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false; // missing file, or not a valid Plates preset -- ignore rather than half-apply it

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    apvts.state.setProperty ("userPresetName", name, nullptr);
    currentPresetIndex = -1;
    return true;
}

bool PlatesAudioProcessor::importUserPreset (const juce::File& sourceFile)
{
    if (! sourceFile.existsAsFile())
        return false;

    // Validated BEFORE anything is copied into the real presets folder --
    // an unrelated or corrupt file picked by mistake should just fail
    // cleanly, rather than leaving a bad file sitting alongside real
    // presets.
    auto xml = juce::XmlDocument::parse (sourceFile);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    auto name = sourceFile.getFileNameWithoutExtension().trim();
    if (name.isEmpty())
        return false;

    // Same sanitising saveCurrentStateAsUserPreset uses, so an imported
    // file's name is always just as safe on disk as a typed one.
    static const juce::String illegalFilenameChars = "\\/:*?\"<>|";
    juce::String sanitisedName;
    for (auto character : name)
        sanitisedName << (illegalFilenameChars.containsChar (character) ? juce::juce_wchar ('_') : character);
    name = sanitisedName;

    auto folder = getUserPresetsFolder();
    if (! folder.isDirectory() && ! folder.createDirectory())
        return false;

    // Never silently overwrites an existing preset that happens to share
    // the imported file's name -- appends " 2", " 3", ... until a free
    // name is found, the same instinct most apps' own file-copy dialogs
    // have.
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

    // Stamped onto the now-active state so the LCD always shows exactly
    // the name the file was actually saved under here -- not whatever
    // "userPresetName" the source file happened to carry internally
    // (which could be stale or different, e.g. if it had been renamed
    // since it was first saved elsewhere).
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

    // Displays its raw 0..1 value as a whole-number percentage of
    // displayScale (e.g. displayScale 100 shows 0%-100%, displayScale
    // 200 shows 0%-200% with raw 0.5 landing on the "no change" 100%
    // midpoint) -- storage stays raw 0..1 either way, same convention
    // every Shani Arshad plugin's percent-styled knobs use (see
    // CloudShade's own addPercentFloat). Typing a number (with or
    // without a trailing "%") back into a host's automation-lane text
    // entry works too, via the reverse function below.
    auto addPercentFloatScaled = [&] (const juce::String& id, const juce::String& name, float defaultValue, float displayScale)
    {
        auto attributes = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([displayScale] (float v, int) { return juce::String (juce::roundToInt (v * displayScale)) + "%"; })
            .withValueFromStringFunction ([displayScale] (const juce::String& text) { return text.getFloatValue() / displayScale; });
        params.push_back (std::make_unique<juce::AudioParameterFloat> (id, name, unitRange, defaultValue, attributes));
    };

    // The ordinary 0%-100% case -- everything except Input Level and
    // Width, which use the 0-200% variant above so their "no change"
    // point can sit at a true 100% midpoint rather than the top of the
    // range.
    auto addPercentFloat = [&] (const juce::String& id, const juce::String& name, float defaultValue)
    {
        addPercentFloatScaled (id, name, defaultValue, 100.0f);
    };

    // ---- Input ----
    addPercentFloatScaled (ParamIDs::inputLevel, "Input Level", 0.5f, 200.0f); // raw 0.5 = 100% = unity
    addFloat        (ParamIDs::predelay,  "Predelay",  0.06f);  // ~15ms of the 0-250ms range
    addPercentFloat (ParamIDs::bandwidth, "Bandwidth", 0.90f);
    addPercentFloat (ParamIDs::diffusion, "Diffusion", 0.90f);

    // ---- Plate ----
    addPercentFloat (ParamIDs::size,           "Size",           0.50f);
    addPercentFloat (ParamIDs::decay,          "Decay",          0.60f);
    addPercentFloat (ParamIDs::decayDiffusion, "Decay Diffusion", 0.90f);
    addPercentFloat (ParamIDs::damping,        "Damping",        0.35f);

    // ---- Modulation ----
    addPercentFloat (ParamIDs::modDepth, "Mod Depth", 0.25f);
    addFloat         (ParamIDs::modRate,  "Mod Rate",  0.0704f); // ~0.3Hz of the 0.02-4Hz range

    // ---- Tone -- post-tank trim, this plugin's own addition (see
    // PluginProcessor.h) ----
    addFloat (ParamIDs::lowCut,  "Low Cut",  0.125f); // ~80Hz of the 20-500Hz range
    addFloat (ParamIDs::highCut, "High Cut", 0.625f); // ~12000Hz of the 2000-18000Hz range

    // ---- Output ----
    // Mix defaults to 100% wet -- DattorroPlate always outputs 100% wet,
    // same as CloudSeedCore did, so a freshly loaded plugin should be
    // fully wet until the user (or a factory preset -- see Presets.h)
    // dials in some dry signal deliberately.
    addPercentFloat        (ParamIDs::mix,   "Mix",   1.0f);
    addPercentFloatScaled  (ParamIDs::width, "Width", 0.5f, 200.0f); // raw 0.5 = 100% = the plate's own natural image, untouched

    // ---- Performance ----
    addBool (ParamIDs::freeze, "Freeze", false);
    addBool (ParamIDs::bypass, "Bypass", false);

    return { params.begin(), params.end() };
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PlatesAudioProcessor();
}
