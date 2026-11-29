// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <vector>
#include <optional>
#include <set>
#include <functional>
#include <utility>
#include "PluginProcessor.h"
#include "IncrementalParameterSearch.h"
#include "ShortcutEditorPanel.h"

class LJunoAboutTextEditor final : public juce::TextEditor
{
public:
    using KeyHandler = std::function<bool (const juce::KeyPress&)>;

    explicit LJunoAboutTextEditor (const juce::String& name)
        : juce::TextEditor (name) {}

    void setKeyHandler (KeyHandler handlerToUse)
    {
        keyHandler = std::move (handlerToUse);
    }

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (keyHandler && keyHandler (key))
            return true;
        return juce::TextEditor::keyPressed (key);
    }

private:
    KeyHandler keyHandler;
};

class LJunoPageComboBox final : public juce::ComboBox
{
public:
    juce::String shortcutHint;
    void setLineReadingMode()
    {
        // Keep the persistent accessibility metadata minimal so a screen-reader
        // "read current line" command reports only the selected page name.
        setTitle (juce::String());
        setDescription (juce::String());
    }

    void focusGained (FocusChangeType cause) override
    {
        // Expose the full entry context before the native focus event. Then
        // explicitly refresh accessibility focus on the next message-loop turn.
        // This makes Tab/Shift+Tab and Alt+D equally reliable in hosted plug-ins,
        // where keyboard focus alone is not always forwarded to UIA by the host.
        setTitle ("Page");
        setDescription (shortcutHint);
        juce::ComboBox::focusGained (cause);

        juce::Timer::callAfterDelay (1,
            [safeThis = juce::Component::SafePointer<LJunoPageComboBox> (this)]
            {
                if (safeThis != nullptr && safeThis->hasKeyboardFocus (true))
                    if (auto* handler = safeThis->getAccessibilityHandler())
                        handler->grabFocus();
            });

        juce::Timer::callAfterDelay (220,
            [safeThis = juce::Component::SafePointer<LJunoPageComboBox> (this)]
            {
                if (safeThis != nullptr)
                    safeThis->setLineReadingMode();
            });
    }
};

class LJunoParameterComboBox final : public juce::ComboBox
{
public:
    juce::String shortcutHint;
    using KeyHandler = std::function<bool (const juce::KeyPress&)>;
    void setAutomationKeyHandler (KeyHandler handler) { automationKeyHandler = std::move (handler); }
    bool keyPressed (const juce::KeyPress& key) override
    {
        if (automationKeyHandler && automationKeyHandler (key)) return true;
        return juce::ComboBox::keyPressed (key);
    }
    void setLineReadingMode()
    {
        // The selected item already contains "parameter, value". Keep the
        // persistent accessibility metadata empty so a screen-reader command
        // that rereads the current line reports only that useful text.
        setTitle (juce::String());
        setDescription (juce::String());
    }

    void setKeyboardTheme (bool enabled) noexcept { keyboardTheme = enabled; }
    bool isKeyboardTheme() const noexcept { return keyboardTheme; }

    void setEntryAccessibility()
    {
        setTitle (keyboardTheme ? "Keyboard" : "Grid");
        setDescription (shortcutHint);
    }

    void focusGained (FocusChangeType cause) override
    {
        // Keep Grid as entry-only context, but explicitly refresh accessibility
        // focus after keyboard focus arrives. This avoids the intermittent case
        // where REAPER moves focus correctly but UIA/NVDA receives no new focus
        // event when entering with Tab, Shift+Tab or Alt+L.
        setEntryAccessibility();
        juce::ComboBox::focusGained (cause);

        juce::Timer::callAfterDelay (1,
            [safeThis = juce::Component::SafePointer<LJunoParameterComboBox> (this)]
            {
                if (safeThis != nullptr && safeThis->hasKeyboardFocus (true))
                    if (auto* handler = safeThis->getAccessibilityHandler())
                        handler->grabFocus();
            });

        juce::Timer::callAfterDelay (220,
            [safeThis = juce::Component::SafePointer<LJunoParameterComboBox> (this)]
            {
                if (safeThis != nullptr)
                    safeThis->setLineReadingMode();
            });
    }
private:
    KeyHandler automationKeyHandler;
    bool keyboardTheme = false;
};

class LJunoValueSlider final : public juce::Slider
{
public:
    juce::String shortcutHint;
    using KeyHandler = std::function<bool (const juce::KeyPress&)>;
    void setAutomationKeyHandler (KeyHandler handler) { automationKeyHandler = std::move (handler); }
    bool keyPressed (const juce::KeyPress& key) override
    {
        if (automationKeyHandler && automationKeyHandler (key)) return true;
        return juce::Slider::keyPressed (key);
    }
    void setParameterAccessibilityName (const juce::String& newName)
    {
        parameterName = newName;
        setLineReadingMode();
    }

    void setLineReadingMode()
    {
        const auto compactName = parameterName.isNotEmpty() ? parameterName
                                                             : juce::String ("Parameter value");
        setTitle (compactName);
        setName (compactName);
        setDescription (juce::String());
    }

    void setEntryAccessibility()
    {
        const auto compactName = parameterName.isNotEmpty() ? parameterName
                                                             : juce::String ("Parameter value");
        const auto entryName = "Value. " + compactName;
        setTitle (entryName);
        setName (entryName);
        setDescription (shortcutHint);
    }

    void focusGained (FocusChangeType cause) override
    {
        setEntryAccessibility();
        juce::Slider::focusGained (cause);

        juce::Timer::callAfterDelay (150,
            [safeThis = juce::Component::SafePointer<LJunoValueSlider> (this)]
            {
                if (safeThis != nullptr)
                    safeThis->setLineReadingMode();
            });
    }

private:
    juce::String parameterName;
    KeyHandler automationKeyHandler;
};

class LJuno116AudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::KeyListener,
                                           private juce::ListBoxModel,
                                           private juce::AsyncUpdater,
                                           private juce::Timer
{
public:
    explicit LJuno116AudioProcessorEditor (LJuno116AudioProcessor&);
    ~LJuno116AudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void focusGained (FocusChangeType) override;
    void visibilityChanged() override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    LJuno116AudioProcessor& processor;
    std::unique_ptr<juce::LookAndFeel_V4> c64LookAndFeel;
    std::unique_ptr<juce::LookAndFeel_V4> helpMenuLookAndFeel;
    std::unique_ptr<juce::LookAndFeel_V4> presetMenuLookAndFeel;
    juce::Label title;
    juce::Label status;
    LJunoPageComboBox pageSelector;
    LJunoParameterComboBox parameterSelector;
    LJunoValueSlider parameterValue;
    juce::TextButton sequencerButton { "Sequencer step editor" };
    juce::TextButton resetParameter { "Reset parameter" };
    juce::TextButton initializeSynth { "Initialize synth" };
    juce::TextButton previousPreset { "Previous preset" };
    juce::TextButton nextPreset { "Next preset" };
    juce::TextButton loadPreset { "Browser" };
    juce::TextButton savePreset { "Save preset" };
    juce::TextButton help { "Help" };
    juce::TextButton aboutButton { "About" };
    juce::TextButton editShortcutsButton { "Edit Shortcuts" };
    ljuno::shortcuts::Settings shortcutSettings;
    ljuno::shortcuts::EditorPanel shortcutEditor;
    bool shortcutReturnToNumeric = false;
    unsigned midiShortcutScope() const;
    void syncMidiShortcutMode (bool force = false);
    void drainMidiShortcuts();
    void dispatchMidiShortcut (int row);
    class MidiShortcutTimer final : public juce::Timer
    {
    public:
        explicit MidiShortcutTimer (LJuno116AudioProcessorEditor& e) : editor (e) {}
        void timerCallback() override { editor.drainMidiShortcuts(); }
    private:
        LJuno116AudioProcessorEditor& editor;
    } midiShortcutTimer {*this};
    void openShortcutEditor();
    void closeShortcutEditor();
    void updateShortcutHints();
    bool mainShortcutContext() const;
    bool handleMappedControlShortcut (const juce::KeyPress&, juce::Component&);
    bool dispatchKeyPressed (const juce::KeyPress&, juce::Component*);
    LJunoAboutTextEditor aboutInfo { "About LJuno-116" };
    juce::TextButton aboutProject { "Project" };
    juce::TextButton aboutContact { "Contact" };
    juce::TextButton aboutClose { "Close" };
    juce::Label sequencerEditorPanel;
    juce::Label sequencerParameterPickerPanel;
    juce::ComboBox sequencerParameterPicker;

    juce::Label presetBrowserPath;
    juce::ListBox presetBrowser { "Preset browser", this };
    juce::TextButton presetBrowserBack { "Back" };
    juce::TextButton presetBrowserClose { "Close" };
    juce::Label presetSaveLabel;
    juce::TextEditor presetSaveName;
    juce::TextButton presetSaveConfirm { "Save" };
    juce::TextButton presetSaveCancel { "Close" };
    juce::Label presetOverwriteLabel;
    juce::TextButton presetOverwriteYes { "Yes" };
    juce::TextButton presetOverwriteNo { "No" };
    juce::TextButton presetOverwriteClose { "Close" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> valueAttachment;
    std::vector<int> visibleParameterIndices;
    std::vector<juce::String> visibleParameterNames;
    juce::AudioProcessorParameter* observedAutomationParameter = nullptr;
    int observedAutomationState = -1;
    juce::AudioProcessorParameter* selectedAutomationParameter() const;
    int getHostAutomationEnvelopeState (juce::AudioProcessorParameter*) const;
    bool syncAutomationIndicator (bool forceQuery = false);
    bool toggleHostAutomationEnvelope (juce::AudioProcessorParameter*, juce::Component&);
    bool handleAutomationShortcut (const juce::KeyPress&, juce::Component&);
    void pollAutomationIndicator();
    class AutomationStatusTimer final : public juce::Timer
    {
    public:
        explicit AutomationStatusTimer (LJuno116AudioProcessorEditor& owner) : editor (owner) {}
        void timerCallback() override { editor.pollAutomationIndicator(); }
    private:
        LJuno116AudioProcessorEditor& editor;
    } automationStatusTimer { *this };
    ljuno::IncrementalParameterSearch mainParameterSearch;
    std::vector<ljuno::PresetManager::BrowserEntry> presetBrowserEntries;
    juce::File presetBrowserDirectory;
    juce::File presetBrowserPreviewFile;
    ljuno::PresetManager::PatchSnapshot presetBrowserOriginalPatch;
    bool presetBrowserOpen = false;
    bool presetBrowserHasPreview = false;
    bool suppressPresetBrowserAnnouncement = false;
    bool presetSaveOpen = false;
    enum class PresetBrowserNameEditMode { none, rename, newFolder };
    PresetBrowserNameEditMode presetBrowserNameEditMode = PresetBrowserNameEditMode::none;
    juce::File presetBrowserNameEditTarget;
    bool presetOverwriteConfirmationOpen = false;
    juce::File presetOverwriteFile;
    juce::File presetSaveDirectory;
    bool presetDeleteConfirmationOpen = false;
    juce::File presetDeleteFile;
    int presetDeleteRow = -1;
    bool initialFocusTransferPending = false;
    int initialFocusTransferAttempts = 0;
    int stepWidthIndex = 0;
    int gridRowsPerColumn = 8;
    bool keyboardThemeShortcutDown = false;
    bool valueTextEditorShortcutActive = false;
    juce::Component* valueTextEditorAnnouncementSource = nullptr;
    juce::Component* pendingShortcutFocusTarget = nullptr;
    juce::Component* overlayReturnFocusTarget = nullptr;
    std::vector<int> lastParameterIndexByPage;
    int displayedPageIndex = -1;
    int displayedDelayMode = -1;
    int displayedReverbMode = -1;
    bool effectParameterRefreshPending = false;
    bool aboutOpen = false;
    // Song view shares the accessible Alt+Q panel, not a new window.
    bool songView = false;
    std::array<int, 3> songCursor {{ 0, 0, 0 }};
    int songTrack = 0;
    std::array<std::set<int>, 3> songSelected;
    std::array<std::set<int>, 3> songShiftBaseline;
    std::array<int, 3> songShiftAnchor {{ -1, -1, -1 }};
    bool songConfirmClear = false;
    std::uint64_t songLoadEpoch = 0;
    std::vector<int> songClipboard;
    struct SongHistory
    {
        int track;
        ljuno::SongArrangement::Snapshot before, after;
        bool loopBefore = false, loopAfter = false;
    };
    std::vector<SongHistory> songUndo, songRedo;
    void refreshSongEditor();
    void announceSongRow (bool details = false);
    void moveSongCursor (int delta, bool extend);
    void writeSongColumn (ljuno::SongArrangement::Column);
    void songHistoryStep (bool redo);
    bool handleSongEditorKey (const juce::KeyPress&);
    void changePreviewMode (juce::Component& announcer);
    void changeFocusedPattern (int direction, juce::Component& announcer);

    bool midiEntryActive = false;
    bool midiEntrySpeak = false;
    unsigned int midiEntryGeneration = 0; // Invalidate pending speech on exit/restart.
    void timerCallback() override;
    void stopMidiEntry() noexcept;
    void finishMidiEntry (bool cancel);
    struct MidiEntryOriginalStep { int index = 0; ljuno::SequencerStep step; };
    std::vector<MidiEntryOriginalStep> midiEntryOriginals;
    std::optional<LJuno116AudioProcessor::SequencerEditSnapshot> midiEntryUndoBefore;
    int midiEntryLane = 0;
    void drainMidiEntry();
    void writeMidiStep (int pitch, int velocity, bool pause);
    bool sequencerEditorOpen = false;
    int sequencerEditorBlock = 0;
    int sequencerEditorCurrentStep = 0;
    ljuno::SequencerLayer sequencerEditorLayer = ljuno::SequencerLayer::note;
    bool sequencerEditorLaunchPage = false; // focused Launch Step parameter, does not change the step page
    int sequencerEditorSourcePage = -1; // -1 = step focus; 0=L1, 1=L2, 2=Noise Note Source parameter focus
    int sequencerEditorValueStepIndex = 0;
    int sequencerEditorParameterIndex = 0;
    bool sequencerParameterPickerOpen = false;
    bool sequencerPreviewActive = false;
    int sequencerStepAuditionMode = 0; // 0 Start to current; 1 Current to end (Current is direct step key)
    void auditionSequencerStep (bool followPreviewMode);
    void cycleSequencerStepAuditionMode();
    // Editor-instance shortcut routing; never stored in presets or REAPER projects.
    bool spaceControlsSequencerPreview = false; // Default: DAW transport
    std::vector<int> sequencerParameterCatalogIndices;
    std::vector<juce::String> sequencerParameterNames;
    ljuno::IncrementalParameterSearch sequencerParameterSearch;
    std::array<bool, ljuno::SequencerState::stepsPerSequence> sequencerEditorSelectedSteps {};
    std::vector<ljuno::SequencerStep> sequencerStepClipboard;
    int sequencerEditorLastStepKey = -1;
    double sequencerEditorLastStepTimeMs = 0.0;
    int sequencerEditorLastBackspaceSequence = -1;
    int sequencerEditorLastBackspaceStep = -1;
    double sequencerEditorLastBackspaceTimeMs = 0.0;

    void selectRelativePage (int delta);
    void selectPageByInitial (juce::juce_wchar, bool focusParameterGrid = true);
    void announcePage();
    void updateParameterList();
    void selectParameter();
    void resetSelectedParameter();
    void initializeAllParameters();
    void updateCurrentParameterLabel();
    void notifySelectedValueChanged();
    void setParameterListIndex (int);
    void changeStepWidth (int);
    void changeSelectedValue (int direction, bool pageStep);
    void setSelectedValueToBoundary (bool maximum);
    void announceMessage (const juce::String&);
    void adjustGridRows (int delta);
    void announceMessageFrom (juce::Component&, const juce::String&, bool preserveOrder = false);
    void scheduleInitialFocusTransfer();
    void performInitialFocusTransfer();
    void handleAsyncUpdate() override;
    void requestShortcutFocus (juce::Component&);
    juce::Component* normaliseFocusTarget (juce::Component*) noexcept;
    void rememberOverlayReturnFocus();
    void restoreOverlayReturnFocus (juce::Component& fallback);
    void rememberCurrentPageAndParameter();
    juce::Rectangle<int> getC64ScreenBounds() const;
    void moveParameterInGrid (int rowDelta, int columnDelta);
    bool selectNextParameterStartingWith (juce::juce_wchar, bool backwards = false);
    void buildSequencerParameterPickerList();
    void openSequencerParameterPicker();
    void closeSequencerParameterPicker (bool returnToEditor = true);
    bool handleSequencerParameterPickerKey (const juce::KeyPress&);
    void moveSequencerParameterPicker (int rowDelta, int columnDelta);
    void setSequencerParameterPickerIndex (int);
    bool selectSequencerParameterStartingWith (juce::juce_wchar, bool backwards);
    void addSelectedSequencerParameter (bool keepPickerOpen);
    void toggleSelectedSequencerParameter();
    void refreshSequencerParameterPickerLabels();
    void toggleSequencerPreview (juce::Component& announcer);
    void switchSpaceTransport (juce::Component& announcer);
    void selectSequencerSourcePage (int source);
    void changeSequencerSourceMode (int direction);
    juce::String sequencerSourcePageName (int source) const;
    juce::String sequencerSourceModeName (int source) const;
    void changeSequencerEditorParameterSelection (int direction);
    void removeSequencerEditorParameter();
    juce::String currentSequencerParameterText() const;
    void openSequencerEditor();
    void closeSequencerEditor();
    bool handleSequencerEditorKey (const juce::KeyPress&);
    void refreshSequencerEditorPanel (bool announce = false);
    void announceSequencerStep();
    void selectSequencerEditorStep (int localStep);
    void selectVisibleSequencerSteps();
    std::vector<int> selectedSequencerStepIndices() const;
    void copySequencerSteps (bool cut);
    void pasteSequencerSteps();
    void changeSequencerEditorStepValue (int direction, int amount);
    void changeSequencerEditorLayer (int direction);
    void clampSequencerEditorToActiveRange();
    void changeSequencerEditorBlock (int direction);
    void changeSequencerEditorSequence (int direction);
    juce::String sequencerLayerName() const;
    juce::String sequencerStepValueText (int sequence, int step) const;
    void changePreset (int direction);
    void togglePresetBrowser();
    void openPresetBrowser();
    void closePresetBrowser (bool restoreOriginalPatch = true,
                             bool restoreFocus = true);
    void refreshPresetBrowser (int selectedRow = 0);
    void focusPresetBrowserAndAnnounce();
    void selectPresetBrowserRow (int row);
    bool selectNextPresetStartingWith (juce::juce_wchar, bool backwards = false);
    void announcePresetBrowserRow (int row, bool includeFolder);
    bool previewPresetBrowserRow (int row);
    void activatePresetBrowserRow (int row);
    void goToParentPresetFolder();
    void showPresetBrowserContextMenu();
    void showPresetBrowserRename();
    void showPresetBrowserNewFolder();
    void closePresetBrowserNameEdit (bool announceCurrentRow = true);
    void commitPresetBrowserNameEdit();
    void rememberWritablePresetDirectory (const juce::File&);
    juce::File getRememberedWritablePresetDirectory() const;
    void focusPresetNameEditor (bool selectAllText);
    void showPresetSave();
    void closePresetSave (bool restoreFocus = true);
    void commitPresetSave();
    void showPresetOverwriteConfirmation (const juce::File&);
    void dismissPresetOverwriteConfirmation();
    void confirmPresetOverwrite();
    void showPresetDeleteConfirmation();
    void dismissPresetDeleteConfirmation();
    void confirmPresetDelete();
    void showHelpLanguageMenu();
    void openHelp (const juce::String& languageCode);
    void openAbout();
    void closeAbout();
    void openContactEmail();
    bool navigateAboutText (const juce::KeyPress&);
    void openProjectPage();
    void refreshAfterPresetChange();
    void setMainControlsEnabled (bool);

    int getNumRows() override;
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    juce::String getNameForRow (int) override;
    void selectedRowsChanged (int) override;
    void returnKeyPressed (int) override;
    bool keyPressed (const juce::KeyPress&, juce::Component*) override;
    bool keyStateChanged (bool, juce::Component*) override;
    void releaseKeyboardThemeKeys();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LJuno116AudioProcessorEditor)
};
