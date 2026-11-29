// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "ShortcutPreferences.h"
#include "ScreenReaderAnnouncer.h"
#include <functional>

namespace ljuno::shortcuts
{
// Read-only capture field. Override the native text handler as well as
// listening for keys, so a native TextEditor cannot swallow Ctrl/Alt chords.
class CaptureField final : public juce::TextEditor
{
public:
    std::function<bool (const juce::KeyPress&)> onKey;
    bool keyPressed (const juce::KeyPress& key) override
    { return onKey ? onKey (key) : true; }
};
// A hosted JUCE ListBox may receive the key in its own handler before
// component listeners. Route navigation explicitly at both entry points.
class CommandList final : public juce::ListBox
{
public:
    std::function<bool (const juce::KeyPress&)> onKey;
    bool keyPressed (const juce::KeyPress& key) override
    {
        if (onKey && onKey (key)) return true;
        return juce::ListBox::keyPressed (key);
    }
};
class EditorPanel final : public juce::Component, private juce::ListBoxModel, private juce::KeyListener
{
public:
    EditorPanel()
    {
        setTitle ("Edit Shortcuts");
        setFocusContainerType (FocusContainerType::keyboardFocusContainer);
        heading.setText ("Edit Shortcuts - General / Sequencer", juce::dontSendNotification);
        instructions.setText ("Left/Right: General / Sequencer. Enter: key or MIDI learn. Delete: key off. Shift+Delete: MIDI off. Alt+S: search.", juce::dontSendNotification);
        list.setModel (this);
        list.setWantsKeyboardFocus (true);
        list.onKey = [this] (const juce::KeyPress& key) { return keyPressed (key, &list); };
        list.setTitle ("Commands and assigned shortcuts"); // replaced by the selected row on open
        list.setMultipleSelectionEnabled (false);
        list.setRowHeight (28);
        sequenceList.setModel (&sequenceModel);
        sequenceList.setWantsKeyboardFocus (true);
        sequenceList.onKey = [this] (const juce::KeyPress& key) { return keyPressed (key, &sequenceList); };
        sequenceList.setTitle ("Sequencer commands");
        sequenceList.setMultipleSelectionEnabled (false);
        sequenceList.setRowHeight (28);
        capture.setTitle ("Press new shortcut");
        capture.onKey = [this] (const juce::KeyPress& key) { return keyPressed (key, &capture); };
        capture.setReadOnly (true);
        capture.setPopupMenuEnabled (false);
        capture.setText ("Press new shortcut. Escape cancels.", false);
        changeButton.onClick = [this] { beginCapture(); };
        midiLearnButton.onClick = [this] { beginCapture (false, true); };
        midiClearButton.onClick = [this] { changeMidiSelected ({}); };
        midiModeButton.onClick = [this] { cycleMidiMode(); };
        midiConsumeButton.onClick = [this] { toggleMidiConsume(); };
        disableButton.onClick = [this] { disableSelected(); };
        resetButton.onClick = [this] { resetSelected(); };
        resetAllButton.setDescription ("Reset every keyboard shortcut and clear all MIDI assignments");
        resetAllButton.onClick = [this] { pending.reset(); refresh(); report ("All shortcuts reset. Press OK to save or Cancel to discard."); };
        okButton.onClick = [this] { if (onSave && onSave (pending)) { if (onClose) onClose(); } else report ("Could not save shortcuts"); };
        cancelButton.onClick = [this] { if (onClose) onClose(); };
        for (auto* component : std::array<juce::Component*, 15> { &heading, &instructions, &list, &sequenceList, &capture,
                  &changeButton, &disableButton, &resetButton, &resetAllButton, &okButton, &cancelButton, &midiLearnButton, &midiClearButton, &midiModeButton, &midiConsumeButton })
        {
            addAndMakeVisible (*component);
            component->addKeyListener (this);
        }
        heading.setAccessible (false);
        instructions.setAccessible (false);
        addAndMakeVisible (status);
        status.setTitle ("Shortcut editor status");
        capture.setVisible (false);
    }
    ~EditorPanel() override { list.setModel (nullptr); sequenceList.setModel (nullptr); }
    std::function<bool (const Settings&)> onSave;
    std::function<void()> onClose;
    std::function<void()> onCaptureChanged;
    bool isMidiLearning() const { return isShowing() && capturing; }
    void acceptMidi (midiCommands::Event event)
    {
        if (!isMidiLearning()) return;
        using namespace midiCommands;
        if (lookup)
        {
            int row = -1;
            const int count = static_cast<int> (definitions.size());
            const int start = selectedCommand();
            for (int i = 1; i <= count; ++i)
            {
                const int candidate = (start + i + count) % count;
                if (same (pending.getMidi (candidate), event)) { row = candidate; break; }
            }
            if (row < 0) { report ("No matching MIDI assignment"); if (onCaptureChanged) onCaptureChanged(); return; }
            sequenceActive = row >= generalCount;
            activeList().selectRow (row - offset());
            activeList().scrollToEnsureRowIsOnscreen (row - offset());
            finishCapture(); report (commandName (row)); return;
        }
        const int row = captureRow;
        if (row < 0) { finishCapture(); return; }
        const auto old = pending.getMidi (row);
        MidiBinding b {event.kind, event.channel, event.number, continuous (event.kind) ? nextLearnMode : trigger, false};
        if (old.kind != none) { b.consume = old.consume; if (continuous (b.kind) && continuous (old.kind)) b.mode = old.mode; }
        if (b.kind == cc && b.number >= 120) b.consume = false;
        const auto error = pending.changeMidi (row, b);
        if (error.isNotEmpty()) { report (error); if (onCaptureChanged) onCaptureChanged(); return; }
        nextLearnMode = trigger;
        sequenceActive = row >= generalCount;
        activeList().selectRow (row - offset());
        refresh(); finishCapture(); report (commandName (row) + ". Press OK to save.");
    }
    void open (const Settings& settings)
    {
        pending = settings;
        sequenceActive = false;
        capturing = false;
        midiOnly = false;
        nextLearnMode = midiCommands::trigger;
        capture.setVisible (false);
        status.setText ("", juce::dontSendNotification);
        sequenceList.updateContent();
        sequenceList.selectRow (0);
        list.updateContent();
        list.selectRow (0);
        updateCurrentRowAccessibility();
        setVisible (true);
        toFront (false);
        focus (list);
        // Refresh after the overlay has become visible and the host has
        // processed the focus change, as for the main preset browser.
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<EditorPanel> (this)]
        {
            if (safe == nullptr || ! safe->isShowing() || safe->capturing) return;
            auto* current = juce::Component::getCurrentlyFocusedComponent();
            if (current == nullptr || ! safe->isParentOf (current))
                focus (safe->list);
            if (safe->activeList().hasKeyboardFocus (true))
                safe->announceSelectedRow();
        });
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour::fromRGB (0x40, 0x31, 0x8d));
        g.setColour (juce::Colour::fromRGB (0x88, 0x7e, 0xcb));
        g.drawRect (getLocalBounds(), 2);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (14);
        heading.setBounds (r.removeFromTop (32));
        instructions.setBounds (r.removeFromTop (34));
        auto bottom = r.removeFromBottom (38);
        const auto buttonWidth = bottom.getWidth() / 6;
        for (auto* button : std::array<juce::TextButton*, 6> { &changeButton, &disableButton, &resetButton, &resetAllButton, &okButton, &cancelButton })
            button->setBounds (bottom.removeFromLeft (buttonWidth).reduced (3));
        auto midiRow = r.removeFromBottom (34);
        const int midiWidth = midiRow.getWidth() / 4;
        for (auto* button : std::array<juce::TextButton*, 4> { &midiLearnButton, &midiClearButton, &midiModeButton, &midiConsumeButton })
            button->setBounds (midiRow.removeFromLeft (midiWidth).reduced (3));
        status.setBounds (r.removeFromBottom (52));
        capture.setBounds (r.removeFromBottom (36).reduced (2));
        list.setBounds (r.removeFromLeft (r.getWidth() / 2).reduced (2));
        sequenceList.setBounds (r.reduced (2));
    }
private:
    Settings pending;
    bool capturing = false, lookup = false, literalNext = false, midiOnly = false;
    unsigned nextLearnMode = midiCommands::trigger;
    int captureRow = -1;
    juce::Label heading, instructions, status;
    CommandList list, sequenceList;
    bool sequenceActive = false;
    struct SequenceModel final : juce::ListBoxModel
    {
        explicit SequenceModel (EditorPanel& p) : owner (p) {}
        EditorPanel& owner;
        int getNumRows() override { return sequencerCount; }
        juce::String getNameForRow (int row) override { return owner.commandName (generalCount + row); }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
        { owner.paintCommand (generalCount + row, g, w, h, selected); }
        void selectedRowsChanged (int row) override { owner.rowChanged (true, row); }
        void returnKeyPressed (int) override { owner.sequenceActive = true; owner.beginCapture(); }
    } sequenceModel {*this};
    CommandList& activeList() { return sequenceActive ? sequenceList : list; }
    int offset() const { return sequenceActive ? generalCount : 0; }
    int activeCount() const { return sequenceActive ? sequencerCount : generalCount; }
    int selectedCommand() { const auto row = activeList().getSelectedRow(); return row < 0 ? -1 : offset() + row; }
    void switchList (bool sequence)
    {
        if (sequence == sequenceActive) return;
        sequenceActive = sequence;
        if (activeList().getSelectedRow() < 0) activeList().selectRow (0);
        updateCurrentRowAccessibility();
        focus (activeList());
        report (juce::String (sequence ? "Sequencer, " : "General, ") + commandName (selectedCommand()));
    }
    CaptureField capture;
    juce::TextButton midiLearnButton {"MIDI Learn"}, midiClearButton {"Clear MIDI"}, midiModeButton {"MIDI Mode"}, midiConsumeButton {"Consume MIDI"};
    juce::TextButton changeButton {"Change"}, disableButton {"Disable key"}, resetButton {"Reset key"}, resetAllButton {"Reset all"}, okButton {"OK"}, cancelButton {"Cancel"};
    int getNumRows() override { return generalCount; }
    juce::String getNameForRow (int row) override { return commandName (row); }
    juce::String commandName (int row)
    {
        if (! juce::isPositiveAndBelow (row, static_cast<int> (definitions.size()))) return {};
        const auto& d = definitions[static_cast<size_t> (row)];
        const auto chord = pending.get (row);
        return juce::String (d.name) + ", Keyboard: "
            + (d.original == disabledChord && chord == disabledChord ? juce::String ("Unassigned") : name (chord))
            + ", MIDI: " + midiName (pending.getMidi (row));
    }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    { paintCommand (row, g, w, h, selected); }
    void paintCommand (int row, juce::Graphics& g, int w, int h, bool selected)
    {
        g.fillAll (selected ? juce::Colour::fromRGB (0x88, 0x7e, 0xcb) : juce::Colour::fromRGB (0x40, 0x31, 0x8d));
        g.setColour (selected ? juce::Colours::black : juce::Colours::white);
        g.setFont (15.0f);
        g.drawFittedText (commandName (row), 6, 0, w - 12, h, juce::Justification::centredLeft, 1);
    }
    // NVDA read-current-line queries the focused ListBox itself. Its accessible
    // name must reflect the selected row, even when no speech event is pending.
    void updateCurrentRowAccessibility()
    {
        const auto update = [this] (CommandList& target, int base, int count, const char* fallback)
        {
            const auto row = target.getSelectedRow();
            target.setTitle (juce::isPositiveAndBelow (row, count) ? commandName (base + row) : juce::String (fallback));
        };
        update (list, 0, generalCount, "General commands");
        update (sequenceList, generalCount, sequencerCount, "Sequencer commands");
    }
    void rowChanged (bool sequence, int row)
    {
        updateCurrentRowAccessibility();
        auto& target = sequence ? sequenceList : list;
        if (isShowing() && ! capturing && target.hasKeyboardFocus (true)
            && juce::isPositiveAndBelow (row, sequence ? sequencerCount : generalCount))
        {
            sequenceActive = sequence;
            report (commandName ((sequence ? generalCount : 0) + row));
        }
    }
    void selectedRowsChanged (int row) override { rowChanged (false, row); }
    void announceSelectedRow()
    {
        updateCurrentRowAccessibility();
        if (selectedCommand() >= 0) report (commandName (selectedCommand()));
    }
    bool navigateList (Chord chord)
    {
        if (chord.mods != 0) return false;
        auto& list = activeList();
        if (chord.code == K::leftKey || chord.code == K::rightKey) { switchList (chord.code == K::rightKey); return true; }
        const auto count = activeCount();
        if (count <= 0) return false;
        const auto row = list.getSelectedRow();
        int target = row;
        if (chord.code == K::upKey) target = row - 1;
        else if (chord.code == K::downKey) target = row + 1;
        else if (chord.code == K::homeKey) target = 0;
        else if (chord.code == K::endKey) target = count - 1;
        else if (chord.code == K::pageUpKey) target = row - juce::jmax (1, list.getHeight() / list.getRowHeight());
        else if (chord.code == K::pageDownKey) target = row + juce::jmax (1, list.getHeight() / list.getRowHeight());
        else return false;
        target = juce::jlimit (0, count - 1, target);
        if (target != row)
        {
            list.selectRow (target);
            list.scrollToEnsureRowIsOnscreen (target);
        }
        return true; // Consume the navigation key even at silent boundaries.
    }
    void returnKeyPressed (int) override { sequenceActive = false; beginCapture(); }
    void refresh() { list.updateContent(); sequenceList.updateContent(); updateCurrentRowAccessibility(); list.repaint(); sequenceList.repaint(); }
    static void focus (juce::Component& target)
    {
        juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
        target.grabKeyboardFocus();
        if (auto* handler = target.getAccessibilityHandler()) handler->grabFocus();
    }
    void report (const juce::String& text)
    {
        status.setText (text, juce::dontSendNotification);
        ljuno::announceToActiveScreenReader (status, text);
    }
    void beginCapture (bool search = false, bool onlyMidi = false)
    {
        if (! search && selectedCommand() < 0) return;
        capturing = true;
        captureRow = selectedCommand();
        literalNext = false;
        lookup = search;
        midiOnly = onlyMidi;
        capture.setVisible (true);
        capture.setTitle (search ? "Search by keyboard or MIDI" : onlyMidi ? "MIDI Learn" : "Press new shortcut or send MIDI");
        capture.setDescription ("Ctrl+Shift+F12 then Escape or Tab captures that key. Escape cancels otherwise.");
        capture.setText (search ? "Press shortcut or send MIDI to find. Escape cancels." : onlyMidi ? "Send MIDI. Escape cancels." : "Press new shortcut or send MIDI. Escape cancels. Ctrl+Shift+F12 captures next key literally.", false);
        focus (capture);
        if (onCaptureChanged) onCaptureChanged();
    }
    void finishCapture()
    {
        capturing = false;
        capture.setVisible (false);
        if (onCaptureChanged) onCaptureChanged();
        updateCurrentRowAccessibility();
        focus (activeList());
    }
    void changeMidiSelected (MidiBinding b)
    {
        const int row = selectedCommand();
        if (row < 0) return;
        const auto error = pending.changeMidi (row, b);
        refresh(); report (error.isEmpty() ? commandName (row) + ". Press OK to save." : error);
    }
    void cycleMidiMode()
    {
        const int row = selectedCommand(); if (row < 0) return;
        auto b = pending.getMidi (row);
        if (b.kind == midiCommands::none)
        {
            nextLearnMode = (nextLearnMode + 1) % 4;
            constexpr const char* modes[] = {"Trigger", "Increment", "Decrement", "Release"};
            report ("Next MIDI Learn mode: " + juce::String (modes[nextLearnMode]));
            return;
        }
        if (!midiCommands::continuous (b.kind)) { report ("MIDI mode is for continuous controllers"); return; }
        // Skip unavailable modes instead of leaving the user stuck on a conflict.
        for (unsigned i = 1; i < 4; ++i)
        {
            auto proposed = b;
            proposed.mode = (b.mode + i) % 4;
            if (pending.changeMidi (row, proposed).isEmpty())
            { refresh(); report (commandName (row) + ". Press OK to save."); return; }
        }
        report ("No other MIDI mode is available");
    }
    void toggleMidiConsume()
    {
        const int row = selectedCommand(); if (row < 0) return;
        auto b = pending.getMidi (row);
        if (b.kind == midiCommands::none) { report ("Learn a MIDI assignment first"); return; }
        b.consume = !b.consume;
        changeMidiSelected (b);
    }
    void disableSelected()
    {
        const auto row = selectedCommand();
        if (row < 0) return;
        const auto error = pending.change (row, disabledChord);
        refresh();
        report (error.isEmpty() ? commandName (row) + ". Press OK to save." : error);
    }
    void resetSelected()
    {
        const auto row = selectedCommand();
        if (row < 0) return;
        const auto error = pending.change (row, definitions[static_cast<size_t> (row)].original);
        refresh();
        report (error.isEmpty() ? "Default restored. Press OK to save." : error);
    }
    bool keyPressed (const juce::KeyPress& key, juce::Component* source) override
    {
        const auto chord = fromKey (key);
        if (capturing && (source == &capture || capture.isParentOf (source)))
        {
            const bool literal = literalNext;
            literalNext = false;
            if (! literal && chord == Chord {K::F12Key, ctrl | shift})
            { literalNext = true; report ("Press the key to capture literally"); return true; }
            if (! literal && chord.code == K::escapeKey && chord.mods == 0) { finishCapture(); announceSelectedRow(); return true; }
            if (! literal && chord.code == K::tabKey && (chord.mods == 0 || chord.mods == shift)) { finishCapture(); announceSelectedRow(); return true; }
            if (midiOnly) return true;
            if (lookup)
            {
                // Prefer the current list, then the other; multiple contexts may share a key.
                int row = -1;
                const int start = offset(), count = activeCount();
                for (int i = 0; i < count; ++i)
                {
                    const int candidate = start + (activeList().getSelectedRow() + 1 + i) % count;
                    if (chord != disabledChord && pending.get (candidate) == chord) { row = candidate; break; }
                }
                if (row < 0)
                {
                    const int otherStart = sequenceActive ? 0 : generalCount;
                    const int otherEnd = sequenceActive ? generalCount : static_cast<int> (definitions.size());
                    for (int candidate = otherStart; candidate < otherEnd; ++candidate)
                        if (chord != disabledChord && pending.get (candidate) == chord) { row = candidate; break; }
                }
                if (row < 0) { report ("No command assigned to " + name (chord)); return true; }
                sequenceActive = row >= generalCount;
                activeList().selectRow (row - offset());
                activeList().scrollToEnsureRowIsOnscreen (row - offset());
                finishCapture();
                report (commandName (row));
                return true;
            }
            const int row = captureRow;
            const auto error = pending.change (row, chord);
            if (error.isNotEmpty()) { report (error); return true; }
            refresh();
            finishCapture();
            report ("Assigned " + name (chord) + ". Press OK to save.");
            return true;
        }
        const bool fromGeneral = source == &list || list.isParentOf (source);
        const bool fromSequence = source == &sequenceList || sequenceList.isParentOf (source);
        if (fromGeneral || fromSequence) sequenceActive = fromSequence;
        if (chord == Chord {'S', alt}) { beginCapture (true); return true; }
        if (chord.code == K::escapeKey && chord.mods == 0) { if (onClose) onClose(); return true; }
        if (chord.code == K::tabKey && (chord.mods == 0 || chord.mods == shift))
        {
            std::array<juce::Component*, 12> stops { &list, &sequenceList, &changeButton, &disableButton, &resetButton, &resetAllButton, &midiLearnButton, &midiClearButton, &midiModeButton, &midiConsumeButton, &okButton, &cancelButton };
            int current = 0;
            for (int i = 0; i < static_cast<int> (stops.size()); ++i)
                if (stops[static_cast<size_t> (i)] == source || stops[static_cast<size_t> (i)]->isParentOf (source)) current = i;
            const auto next = (current + (chord.mods == shift ? 11 : 1)) % 12;
            focus (*stops[static_cast<size_t> (next)]);
            if (next <= 1) { sequenceActive = next == 1; announceSelectedRow(); }
            return true;
        }
        if ((fromGeneral || fromSequence) && navigateList (chord)) return true;
        if ((fromGeneral || fromSequence) && chord.code == K::deleteKey && chord.mods == shift) { changeMidiSelected ({}); return true; }
        if ((fromGeneral || fromSequence) && chord.code == K::returnKey && chord.mods == shift) { beginCapture (false, true); return true; }
        if ((fromGeneral || fromSequence) && chord.code == K::deleteKey && chord.mods == 0) { disableSelected(); return true; }
        if ((fromGeneral || fromSequence) && chord.code == K::returnKey && chord.mods == 0) { beginCapture(); return true; }
        if (auto* button = dynamic_cast<juce::Button*> (source))
            if (chord.code == K::returnKey && chord.mods == 0) { button->triggerClick(); return true; }
        if ((fromGeneral || fromSequence) && chord.code == K::spaceKey) return true;
        return chord.mods != 0; // Do not leak shortcut gestures to the host while editing.
    }
};
}
