/*
    PluginProcessor.h
    ------------------
    Plates' engine room -- now running a real, from-scratch Dattorro
    plate topology (see Source/PlateEngine/DattorroPlate.h) instead of
    the CloudSeedCore-engine-retuned-for-plate-character approach this
    plugin originally shipped with. See DattorroPlate.h's own header
    comment for the full story: which numbers are Dattorro's own
    verified design constants, and which are this plugin's own
    additions layered on top (Size, the modulation LFO, the post-tank
    Low Cut/High Cut trim, Mix, Width).

    WHAT CHANGED FROM THE CLOUDSEEDCORE VERSION
    -----------------------------------------------
    The old 21-parameter set (inputMix/lowCut/highCut, predelay/size/
    decay/diffusion, modAmount/modRate, lowShelf/highShelf/damping,
    mix/width/earlyOut/lateOut, freeze/bypass, four hidden seed values)
    is gone. Dattorro's topology is a fixed structure, not a general-
    purpose engine you feed 45 arbitrary parameters into -- so this is a
    smaller, more direct set that maps onto what the algorithm actually
    exposes: Input Level, Predelay, Bandwidth, Diffusion; Size, Decay,
    Decay Diffusion, Damping; Mod Depth, Mod Rate; Low Cut, High Cut;
    Mix, Width; Freeze, Bypass. Reseed and the four seed parameters are
    gone entirely -- CloudSeedCore's per-instance randomised texture
    seeding has no equivalent in Dattorro's fixed topology, so there is
    nothing left for a "Reseed" button to reroll.

    FREEZE: same technique as before, engine-agnostic -- while frozen,
    silence is fed into DattorroPlate and Decay/Decay Diffusion are
    pushed to their maximum via the engine's own setters, so whatever's
    already circulating in the tank keeps circulating instead of
    decaying.

    MIX: still a true equal-power dry/wet crossfade done at the plugin
    level in processBlock(), completely unchanged from CloudShade's and
    this plugin's own original Mix knob -- DattorroPlate always outputs
    100% wet, same as CloudSeedCore did.
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>

#include "PlateEngine/DattorroPlate.h"
#include "PlateEngine/PlateDSPPrimitives.h"

//==============================================================================
// Every parameter's internal ID lives here, in one place, so the processor,
// the editor, and presets all refer to the exact same spelling.
//==============================================================================
namespace ParamIDs
{
    // ---- Input ----
    static const juce::String inputLevel { "inputLevel" };
    static const juce::String predelay  { "predelay" };
    static const juce::String bandwidth { "bandwidth" };
    static const juce::String diffusion { "diffusion" };

    // ---- Plate ----
    static const juce::String size           { "size" };
    static const juce::String decay          { "decay" };
    static const juce::String decayDiffusion { "decayDiffusion" };
    static const juce::String damping        { "damping" };

    // ---- Modulation ----
    static const juce::String modDepth { "modDepth" };
    static const juce::String modRate  { "modRate" };

    // ---- Tone -- post-tank trim filters, this plugin's own addition
    // (not part of Dattorro's design -- see DattorroPlate.h) ----
    static const juce::String lowCut  { "lowCut" };
    static const juce::String highCut { "highCut" };

    // ---- Output ----
    static const juce::String mix   { "mix" };
    static const juce::String width { "width" };

    // ---- Performance ----
    static const juce::String freeze { "freeze" };
    static const juce::String bypass { "bypass" };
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

    std::unique_ptr<DattorroPlate> plate;

    // Post-tank Low Cut / High Cut trim -- this plugin's own addition,
    // applied to the wet signal after DattorroPlate and before the Mix
    // crossfade (see processBlock()). One pair of one-pole filters per
    // stereo channel; the highpass is built from the standard "input
    // minus its own lowpass" trick rather than a dedicated class.
    OnePoleFilter lowCutLowpassState[2];  // backs the lowCut highpass (see processBlock())
    OnePoleFilter highCutFilter[2];

    // Cached raw pointers to every parameter, fetched once in the
    // constructor -- reading these every block with apvts.getRawParameterValue()
    // each time would work too, but this keeps processBlock() free of
    // string lookups.
    struct ParamPointers
    {
        std::atomic<float>* inputLevel = nullptr;
        std::atomic<float>* predelay = nullptr;
        std::atomic<float>* bandwidth = nullptr;
        std::atomic<float>* diffusion = nullptr;

        std::atomic<float>* size = nullptr;
        std::atomic<float>* decay = nullptr;
        std::atomic<float>* decayDiffusion = nullptr;
        std::atomic<float>* damping = nullptr;

        std::atomic<float>* modDepth = nullptr;
        std::atomic<float>* modRate = nullptr;

        std::atomic<float>* lowCut = nullptr;
        std::atomic<float>* highCut = nullptr;

        std::atomic<float>* mix = nullptr;
        std::atomic<float>* width = nullptr;

        std::atomic<float>* freeze = nullptr;
        std::atomic<float>* bypass = nullptr;
    } params;

    // Pushes every parameter's current value into the engine -- unlike
    // CloudSeedCore, DattorroPlate's setters never allocate or rebuild
    // delay lines (everything's preallocated at its maximum size in
    // prepare(), see DattorroPlate.cpp), so there's no need for the
    // diffed only-send-if-changed guard the old CloudSeedCore-based
    // version needed. Called once per block. `frozen` overrides Decay
    // and Decay Diffusion to their maximum, same technique as before.
    void pushParametersToEngine (bool frozen);

    // Fed to the engine in place of real input while Freeze is on.
    juce::AudioBuffer<float> silenceBuffer;

    // Captured from whatever's actually fed into the engine each block
    // (real input, or silence during Freeze -- see processBlock()) just
    // before the engine overwrites the buffer it's stored in, so the Mix
    // knob's dry/wet crossfade has an unspoiled copy of the dry side to
    // blend back in afterwards. Same technique as CloudShade.
    juce::AudioBuffer<float> dryScratchBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlatesAudioProcessor)
};
