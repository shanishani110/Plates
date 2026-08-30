/*
    PluginProcessor.h
    ------------------
    Plates' engine room. Like CloudShade, this runs on Ghost Note Audio's
    CloudSeedCore engine (MIT licensed, vendored under Source/cloudseed-core/
    -- see the LICENSE.txt in that folder) through its ReverbController
    class -- but tuned and wired up completely differently, into a much
    smaller, classic-plate-reverb control set instead of CloudShade's
    elaborate ambient/cloud one.

    WHAT MAKES THIS SOUND LIKE A PLATE, NOT A CLOUD
    -------------------------------------------------
    CloudSeedCore itself doesn't know what a "plate" is -- it's the same
    45-parameter engine CloudShade drives. The plate character comes
    entirely from how it's TUNED here, verified against the engine's own
    scaling curves in cloudseed-core/Parameters.h and Utils.h rather than
    guessed:

      - Short, near-zero predelay and a small tank "size" -- a real plate
        is a compact sheet of metal, not a room; the reflection starts
        almost immediately and stays physically tight.
      - High diffusion STAGE COUNTS held fixed near their maximum (see
        pushFixedParametersToEngine()), with fast, short per-stage delay
        times -- a plate's whole character is an extremely dense, fast-
        building smear, not distinct early reflections.
      - Bright by default, with the Damping knob doing what a real
        plate's damping paddle does: MORE damping = darker (this is an
        inverted mapping onto the engine's own EqCutoff parameter -- see
        pushLiveParametersToEngine()'s own comment).
      - Minimal, slow modulation -- real plates have at most a faint,
        slow warble from the physical transducer, not a lush chorus-y
        movement the way an ambient space might.

    Only 16 knobs/faders total (plus Freeze/Bypass/Reseed), deliberately
    much smaller than CloudShade's 25 -- a classic plate is a simpler
    instrument than a cloud/shimmer space, and the control set reflects
    that rather than exposing everything the engine happens to offer.

    FREEZE: same technique CloudShade's own Freeze uses -- while frozen,
    silence is fed into the engine and the tank's decay/diffuser feedback
    are pushed to maximum via SetParameter, so whatever's already
    circulating keeps circulating instead of decaying.

    MIX: a true equal-power dry/wet crossfade done at the plugin level in
    processBlock(), not the engine's own internal dry blend (which is
    permanently fixed at 0 -- see pushFixedParametersToEngine()). Same
    proven design as CloudShade's own Mix knob.
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

// Ghost Note Audio's CloudSeedCore reverb engine (MIT licensed, vendored
// -- see cloudseed-core/LICENSE.txt). Same engine CloudShade uses.
#include "cloudseed-core/DSP/ReverbController.h"

//==============================================================================
// Every parameter's internal ID lives here, in one place, so the processor,
// the editor, and presets all refer to the exact same spelling.
//==============================================================================
namespace ParamIDs
{
    // ---- Input ----
    static const juce::String inputMix { "inputMix" };
    static const juce::String lowCut   { "lowCut" };
    static const juce::String highCut  { "highCut" };

    // ---- Plate ----
    static const juce::String predelay  { "predelay" };
    static const juce::String size      { "size" };
    static const juce::String decay     { "decay" };
    static const juce::String diffusion { "diffusion" };

    // ---- Modulation ----
    static const juce::String modAmount { "modAmount" };
    static const juce::String modRate   { "modRate" };

    // ---- Tone ----
    static const juce::String lowShelf  { "lowShelf" };
    static const juce::String highShelf { "highShelf" };
    static const juce::String damping   { "damping" };

    // ---- Output ----
    static const juce::String mix      { "mix" };
    static const juce::String width    { "width" };
    static const juce::String earlyOut { "earlyOut" };
    static const juce::String lateOut  { "lateOut" };

    // ---- Performance ----
    static const juce::String freeze { "freeze" };
    static const juce::String bypass { "bypass" };
    // Reseed isn't a knob with a value worth automating -- it's a one-shot
    // "roll new dice" action (see PluginProcessor::reseedTexture()). The
    // four seed values it randomises ARE stored as parameters below, so
    // whatever texture you land on is saved and recalled with the session
    // -- they're just never shown as knobs in the editor. Same pattern
    // CloudShade uses.
    static const juce::String seedTap           { "seedTap" };
    static const juce::String seedDiffusion     { "seedDiffusion" };
    static const juce::String seedDelay         { "seedDelay" };
    static const juce::String seedPostDiffusion { "seedPostDiffusion" };
}

//==============================================================================
class PlatesAudioProcessor  : public juce::AudioProcessor
{
public:
    PlatesAudioProcessor();
    ~PlatesAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Rolls the four hidden seed parameters to new random values, so the
    // fine-grained texture of the plate's diffusion changes without
    // touching any of the knobs you've already dialled in. Called
    // directly from the editor's Reseed button.
    void reseedTexture();

    // Applies one of the built-in factory presets (see Presets.h) --
    // updates every parameter via setValueNotifyingHost() so the editor's
    // knobs, and any host automation lane watching them, all catch up.
    void loadFactoryPreset (int index);
    int  getCurrentPresetIndex() const noexcept { return currentPresetIndex; }

    // ---- User presets -- same proven pattern as CloudShade/ANALOG SIXTY --
    static juce::File getUserPresetsFolder();
    juce::StringArray getUserPresetNames() const;
    bool saveCurrentStateAsUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool importUserPreset (const juce::File& sourceFile);
    juce::String getCurrentUserPresetName() const { return apvts.state.getProperty ("userPresetName", "").toString(); }
    juce::String getPresetDisplayText() const;

private:
    //==============================================================================
    double currentSampleRate = 48000.0;
    int currentPresetIndex = 0;

    // What prepareToPlay() last actually configured the engine for -- so
    // a call that hands back the EXACT same sample rate and block size
    // (some hosts, including Cubase, do this as a side effect of their
    // own internal reconfiguration, unrelated to anything actually
    // changing here) can skip re-priming the engine from scratch. -1
    // guarantees the very first real prepareToPlay() call never matches.
    // Same fix CloudShade needed after a real user-reported Cubase bug.
    double lastPreparedSampleRate = -1.0;
    int lastPreparedSamplesPerBlock = -1;

    std::unique_ptr<Cloudseed::ReverbController> reverb;

    // Cached raw pointers to every parameter, fetched once in the
    // constructor -- reading these every block with apvts.getRawParameterValue()
    // each time would work too, but this keeps processBlock() free of
    // string lookups.
    struct ParamPointers
    {
        std::atomic<float>* inputMix = nullptr;
        std::atomic<float>* lowCut = nullptr;
        std::atomic<float>* highCut = nullptr;

        std::atomic<float>* predelay = nullptr;
        std::atomic<float>* size = nullptr;
        std::atomic<float>* decay = nullptr;
        std::atomic<float>* diffusion = nullptr;

        std::atomic<float>* modAmount = nullptr;
        std::atomic<float>* modRate = nullptr;

        std::atomic<float>* lowShelf = nullptr;
        std::atomic<float>* highShelf = nullptr;
        std::atomic<float>* damping = nullptr;

        std::atomic<float>* mix = nullptr;
        std::atomic<float>* width = nullptr;
        std::atomic<float>* earlyOut = nullptr;
        std::atomic<float>* lateOut = nullptr;

        std::atomic<float>* freeze = nullptr;
        std::atomic<float>* bypass = nullptr;

        std::atomic<float>* seedTap = nullptr;
        std::atomic<float>* seedDiffusion = nullptr;
        std::atomic<float>* seedDelay = nullptr;
        std::atomic<float>* seedPostDiffusion = nullptr;
    } params;

    // Sets the flags that are permanently on, and every sub-parameter
    // this smaller control set doesn't expose as its own knob (fixed at
    // plate-appropriate values instead -- see the big comment at the top
    // of this file and the .cpp for the actual numbers). None of these
    // are ever derived from a live knob, so unlike the parameters below
    // they only need to be sent once -- called from prepareToPlay().
    void pushFixedParametersToEngine();

    // Pushes the parameters that CAN change from block to block -- but
    // only the ones that actually did since the last block, via
    // setEngineParameter() below. Same diffing safeguard CloudShade uses
    // (see its own header comment for the full CPU/real-time-safety
    // rationale) -- several of CloudSeedCore's parameter IDs rebuild
    // delay lines on every call, which allocates on the heap, so an
    // unconditional resend every block would be a real-time-safety risk.
    void pushLiveParametersToEngine (bool frozen);

    // Calls reverb->SetParameter (paramId, value), but only if value is
    // different from the last value sent for that same paramId.
    void setEngineParameter (int paramId, double value);

    // Last value actually sent to reverb->SetParameter() for each
    // CloudSeedCore parameter ID (indexed by Parameter::<Name>, see
    // cloudseed-core/Parameters.h). Every entry starts as NaN, so the
    // very first block after start-up or after prepareToPlay() always
    // pushes every parameter at least once.
    std::array<float, (size_t) Cloudseed::Parameter::COUNT> lastSentValue;

    // Fed to the engine in place of real input while Freeze is on.
    juce::AudioBuffer<float> silenceBuffer;

    // Captured from whatever's actually fed into the engine each block
    // (real input, or silence during Freeze -- see processBlock()) just
    // before reverb->Process() overwrites the buffer it's stored in, so
    // the Mix knob's dry/wet crossfade has an unspoiled copy of the dry
    // side to blend back in afterwards. Same technique as CloudShade.
    juce::AudioBuffer<float> dryScratchBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlatesAudioProcessor)
};
