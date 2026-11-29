// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <atomic>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterCatalog.h"
#include "PresetManager.h"
#include "SequencerState.h"
#include "SongArrangement.h"
#include "SynthEngine.h"
#include "HostPlayLfoReset.h"
#include "MidiStepEntryQueue.h"
#include "ShortcutPreferences.h"

class LJuno116ReaperHostExtension;

class LJuno116AudioProcessor final : public juce::AudioProcessor,
                                     private juce::AudioProcessorValueTreeState::Listener
{
private:
    ljuno::SequencerState sequencerState;
    std::atomic_bool synchronisingSequencerBank { false };
    int currentSequenceBankIndex = 0;

public:
    explicit LJuno116AudioProcessor (juce::File presetLibraryRoot = {});
    ~LJuno116AudioProcessor() override;

    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 32.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Init"; }
    void changeProgramName (int, const juce::String&) override {}

    // REAPER VST3 automation parity: ACTIVE envelope state, not lane visibility.
    juce::VST3ClientExtensions* getVST3ClientExtensions() override;
    bool hasReaperEnvelopeApi() const noexcept;
    int getReaperEnvelopeActive (juce::AudioProcessorParameter*) const;
    bool toggleReaperEnvelopeActive (juce::AudioProcessorParameter*);

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    bool isEngineDeepIdle() const noexcept { return synthEngine.isDeepIdle(); }

    int getAvailableSequencerCount() const noexcept;
    int getSelectedSequencerIndex() const noexcept;
    int getSequencerPattern (int track) const noexcept;
    void selectSequencerPatternFromEditor (int track, int pattern);
    int getActiveSequenceSlot (int track) const noexcept;
    ljuno::SequencerConfig getSequencerConfig (int sequence) const noexcept;
    float getSequencerStepValue (int sequence, int step, ljuno::SequencerLayer layer) const noexcept;
    void setSequencerStepValue (int sequence, int step, ljuno::SequencerLayer layer, float value) noexcept;
    void addSequencerStepDelta (int sequence, int step, ljuno::SequencerLayer layer, float delta) noexcept;
    int getSequencerStepParameterCount (int sequence, int step) const noexcept;
    ljuno::SequencerParameterLock getSequencerStepParameterLock (int sequence, int step, int lockIndex) const noexcept;
    int findSequencerStepParameterLock (int sequence, int step, int sliderNumber) const noexcept;
    int addSequencerStepParameterLock (int sequence, int step, int sliderNumber, float value) noexcept;
    bool setSequencerStepParameterLockValue (int sequence, int step, int lockIndex, float value) noexcept;
    bool removeSequencerStepParameterLock (int sequence, int step, int lockIndex) noexcept;
    float getPlainParameterValue (const char* parameterId) const noexcept;
    void selectSequencerFromEditor (int sequence);
    bool nudgeSequencerPageParameter (const juce::String& parameterId, float delta);
    void resetSequencerState();
    void resetSequencerSequence (int sequence);
    void resetSequencerStep (int sequence, int step);
    ljuno::SequencerStep getSequencerStep (int sequence, int step) const noexcept;
    void replaceSequencerStep (int sequence, int step, const ljuno::SequencerStep&) noexcept;
    void requestSequencerPreview (int sequence, bool start) noexcept;
    void requestSequencerStepAudition (int lane, ljuno::StepAuditionRange range) noexcept;
    std::uint64_t getSequencerRevision() const noexcept { return sequencerState.getRevision(); }
    bool isHostTransportPlaying() const noexcept { return hostTransportPlaying.load (std::memory_order_relaxed); }

    struct SequencerEditSnapshot
    {
        juce::String data;
        std::array<float, 3> noteSources { 0.0f, 0.0f, 0.0f };
    };

    SequencerEditSnapshot captureSequencerEditSnapshot() const;
    void commitSequencerEditSnapshot (SequencerEditSnapshot before);
    bool undoSequencerEdit();
    bool redoSequencerEdit();
    bool copyCurrentSequencer();
    bool cutCurrentSequencer();
    bool pasteCurrentSequencer();
    bool hasSequencerClipboard() const;

    ljuno::shortcuts::MidiRouter midiCommandRouter;
    MidiStepEntryQueue midiStepEntry; // transient editor mode, never serialised
    juce::AudioProcessorValueTreeState parameters;
    ljuno::PresetManager presetManager;
    ljuno::SongArrangement songs;
    juce::String combinedSequencerData() const;

private:
    juce::MidiBuffer midiCommandScratch;
    void filterMidiCommands (juce::MidiBuffer&);
    std::unique_ptr<LJuno116ReaperHostExtension> reaperHostExtension;
    void parameterChanged (const juce::String&, float) override;
    void handleSequencerParameterChanged (const juce::String&, float);
    void syncLinkedFilterCutoff (bool move, float target = 0.0f);
    std::atomic_bool synchronisingLinkedFilter { false };
    float linkedFilterAnchorLp = 1.0f, linkedFilterAnchorHp = 0.0f;
    void syncSequencerBankToParameters();
    void restoreSequencerData (const juce::String&);
    void setPlainParameterValue (const char* parameterId, float value);
    bool restoreSequencerEditSnapshot (const SequencerEditSnapshot&);
    static bool sequencerSnapshotsEqual (const SequencerEditSnapshot&, const SequencerEditSnapshot&) noexcept;
    void trimSequencerHistory (std::vector<SequencerEditSnapshot>&);

    ljuno::SynthEngine synthEngine;
    ljuno::HostPlayLfoReset hostPlayLfoReset;
    std::atomic<bool> hostTransportPlaying { false };
    std::vector<SequencerEditSnapshot> sequencerUndoHistory;
    std::vector<SequencerEditSnapshot> sequencerRedoHistory;
    static constexpr std::size_t maximumSequencerUndoStates = 100;
    std::atomic_bool synchronisingMorph { false };
    std::atomic<std::uint64_t> parameterRevision { 0 };
    std::uint64_t lastProcessedParameterRevision = 0;
    juce::AudioBuffer<float> sidechainScratch;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LJuno116AudioProcessor)
};
