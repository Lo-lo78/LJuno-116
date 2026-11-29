// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "MidiCommandRouter.h"

namespace ljuno::shortcuts
{
// Stable command IDs, not display names or row numbers, are persisted.
struct Chord
{
    int code = 0, mods = 0;
    bool operator== (const Chord&) const = default;
};
inline constexpr Chord disabledChord {};
constexpr int alt = juce::ModifierKeys::altModifier;
constexpr int ctrl = juce::ModifierKeys::ctrlModifier;
constexpr int shift = juce::ModifierKeys::shiftModifier;
constexpr int command = juce::ModifierKeys::commandModifier;
constexpr int modifierMask = alt | ctrl | shift | command;
using K = juce::KeyPress;
enum Scope : unsigned { general = 1, steps = 2, song = 4, midiEntry = 8, picker = 16 };
constexpr unsigned sequencerScopes = steps | song | midiEntry | picker;
struct Definition { const char* id; const char* name; Chord original; const char* section = nullptr; unsigned scopes = general; };
inline const std::array definitions {
    Definition {"theme", "Toggle Standard / Keyboard theme", {'K', ctrl | alt}},
    Definition {"automation", "Toggle parameter automation", {'A', ctrl | shift}},
    Definition {"section", "Focus section selector", {'D', alt}},
    Definition {"grid", "Focus parameter grid", {'L', alt}},
    Definition {"value", "Focus parameter value", {'V', alt}},
    Definition {"numeric", "Edit numeric value", {'E', alt}},
    Definition {"reset", "Reset parameter", {'R', alt}},
    Definition {"initialize", "Initialize synth", {'I', alt}},
    Definition {"sequencer", "Open / close sequencer", {'Q', alt}, nullptr, general | sequencerScopes},
    Definition {"browser", "Open preset browser", {'B', alt}},
    Definition {"save", "Save preset", {'S', alt}},
    Definition {"help", "Help", {'H', alt}},
    Definition {"about", "About", {'A', alt}},
    Definition {"nextPage", "Next section", {'N', alt}},
    Definition {"previousPage", "Previous section", {'P', alt | shift}},
    Definition {"nextSectionTab", "Next section (alternate)", {K::tabKey, ctrl}},
    Definition {"previousSectionTab", "Previous section (alternate)", {K::tabKey, ctrl | shift}},
    Definition {"nextPreset", "Next preset", {'=', alt | shift}},
    Definition {"previousPreset", "Previous preset", {'-', alt}},
    Definition {"transport", "Toggle Space transport mode", {'P', alt}, nullptr, general | steps | song | picker},
    Definition {"preview", "Change preview mode", {'M', alt}, nullptr, general | steps | song | picker},
    Definition {"patternUp", "Next pattern", {K::upKey, ctrl}},
    Definition {"patternDown", "Previous pattern", {K::downKey, ctrl}},
    Definition {"up", "Increase value / previous Keyboard block", {K::upKey, alt}},
    Definition {"down", "Decrease value / next Keyboard block", {K::downKey, alt}},
    Definition {"stepDown", "Decrease Step", {K::leftKey, alt}},
    Definition {"stepUp", "Increase Step", {K::rightKey, alt}},
    Definition {"maximum", "Maximum value", {K::homeKey, alt}},
    Definition {"minimum", "Minimum value", {K::endKey, alt}},
    Definition {"largeUp", "Increase value (large)", {K::pageUpKey, alt}},
    Definition {"largeDown", "Decrease value (large)", {K::pageDownKey, alt}},
    Definition {"first", "First parameter", {K::homeKey, ctrl}},
    Definition {"last", "Last parameter", {K::endKey, ctrl}},
    Definition {"rowsUp", "Increase grid rows", {'.', alt}, nullptr, general | sequencerScopes},
    Definition {"rowsDown", "Decrease grid rows", {',', alt}, nullptr, general | sequencerScopes},
    Definition {"section.osc", "Go to section: Osc", disabledChord, "Osc"},
    Definition {"section.filter", "Go to section: Filter", disabledChord, "Filter"},
    Definition {"section.filterRouting", "Go to section: Filter Routing", disabledChord, "Filter Routing"},
    Definition {"section.env", "Go to section: Env", disabledChord, "Env"},
    Definition {"section.microMotion", "Go to section: Micro Motion", disabledChord, "Micro Motion"},
    Definition {"section.lfo1", "Go to section: LFO 1", disabledChord, "LFO 1"},
    Definition {"section.lfo2", "Go to section: LFO 2", disabledChord, "LFO 2"},
    Definition {"section.eq", "Go to section: EQ", disabledChord, "EQ"},
    Definition {"section.fx", "Go to section: FX", disabledChord, "FX"},
    Definition {"section.superWave1", "Go to section: SuperWave L1", disabledChord, "SuperWave L1"},
    Definition {"section.superWave2", "Go to section: SuperWave L2", disabledChord, "SuperWave L2"},
    Definition {"section.global", "Go to section: Global", disabledChord, "Global"},
    Definition {"section.arp", "Go to section: Arp", disabledChord, "Arp"},
    Definition {"section.arpModulation", "Go to section: Arp Modulation", disabledChord, "Arp Modulation"},
    Definition {"section.arp2", "Go to section: Arp 2", disabledChord, "Arp 2"},
    Definition {"section.sequencer", "Go to section: Sequencer", disabledChord, "Sequencer"},
    Definition {"editShortcuts", "Edit Shortcuts", disabledChord},
    Definition {"seq.close", "Sequencer: close", {K::escapeKey, 0}, nullptr, steps | song},
    Definition {"seq.space", "Sequencer: Space transport / preview", {K::spaceKey, 0}, nullptr, steps | song | picker},
    Definition {"seq.song", "Sequencer: switch Steps / Song", {'S', alt}, nullptr, steps | song | picker},
    Definition {"seq.auditionMode", "Steps: cycle audition duration", {'P', ctrl}, nullptr, steps | midiEntry | picker},
    Definition {"seq.audition", "Steps: audition current step", {K::spaceKey, ctrl}, nullptr, steps | midiEntry | picker},
    Definition {"seq.bpmUp", "Steps: increase BPM Division", {K::pageUpKey, ctrl}, nullptr, steps | midiEntry},
    Definition {"seq.bpmDown", "Steps: decrease BPM Division", {K::pageDownKey, ctrl}, nullptr, steps | midiEntry},
    Definition {"seq.midi", "Steps: toggle MIDI Step Entry", {'K', ctrl}, nullptr, steps | midiEntry},
    Definition {"midi.cancel", "MIDI Entry: cancel session", {K::escapeKey, 0}, nullptr, midiEntry},
    Definition {"midi.speak", "MIDI Entry: toggle step announcements", {'M', ctrl}, nullptr, midiEntry},
    Definition {"midi.pause", "MIDI Entry: write pause", {K::spaceKey, 0}, nullptr, midiEntry},
    Definition {"seq.status", "Steps / MIDI Entry: read lane, pattern and step", {K::tabKey, 0}, nullptr, steps | midiEntry},
    Definition {"seq.blockPrev", "Steps / MIDI Entry: previous block", {K::tabKey, ctrl | shift}, nullptr, steps | midiEntry},
    Definition {"seq.blockNext", "Steps / MIDI Entry: next block", {K::tabKey, ctrl}, nullptr, steps | midiEntry},
    Definition {"seq.blockPrevAlt", "Steps / MIDI Entry: previous block (alternate)", {K::tabKey, shift}, nullptr, steps | midiEntry},
    Definition {"seq.step01", "Steps / MIDI Entry: select step 1 in block", {'Q', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step02", "Steps / MIDI Entry: select step 2 in block", {'W', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step03", "Steps / MIDI Entry: select step 3 in block", {'E', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step04", "Steps / MIDI Entry: select step 4 in block", {'R', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step05", "Steps / MIDI Entry: select step 5 in block", {'T', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step06", "Steps / MIDI Entry: select step 6 in block", {'Y', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step07", "Steps / MIDI Entry: select step 7 in block", {'U', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step08", "Steps / MIDI Entry: select step 8 in block", {'I', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step09", "Steps / MIDI Entry: select step 9 in block", {'A', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step10", "Steps / MIDI Entry: select step 10 in block", {'S', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step11", "Steps / MIDI Entry: select step 11 in block", {'D', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step12", "Steps / MIDI Entry: select step 12 in block", {'F', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step13", "Steps / MIDI Entry: select step 13 in block", {'G', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step14", "Steps / MIDI Entry: select step 14 in block", {'H', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step15", "Steps / MIDI Entry: select step 15 in block", {'J', 0}, nullptr, steps | midiEntry},
    Definition {"seq.step16", "Steps / MIDI Entry: select step 16 in block", {'K', 0}, nullptr, steps | midiEntry},
    Definition {"seq.page1", "Steps: Note page", {'1', 0}, nullptr, steps},
    Definition {"seq.page2", "Steps: Length page", {'2', 0}, nullptr, steps},
    Definition {"seq.page3", "Steps: Velocity page", {'3', 0}, nullptr, steps},
    Definition {"seq.page4", "Steps: Repeat page", {'4', 0}, nullptr, steps},
    Definition {"seq.page5", "Steps: Shift page", {'5', 0}, nullptr, steps},
    Definition {"seq.page6", "Steps: Parameters page", {'6', 0}, nullptr, steps},
    Definition {"seq.page7", "Steps: Launch Step page", {'7', 0}, nullptr, steps},
    Definition {"seq.page8", "Steps: Layer 1 Note Source page", {'8', 0}, nullptr, steps},
    Definition {"seq.page9", "Steps: Layer 2 Note Source page", {'9', 0}, nullptr, steps},
    Definition {"seq.page10", "Steps: Noise Note Source page", {'0', 0}, nullptr, steps},
    Definition {"seq.valueUp", "Steps: increase value / source mode", {K::upKey, 0}, nullptr, steps},
    Definition {"seq.valueDown", "Steps: decrease value / source mode", {K::downKey, 0}, nullptr, steps},
    Definition {"seq.stepDown", "Steps: decrease Value Step / source mode", {K::leftKey, 0}, nullptr, steps},
    Definition {"seq.stepUp", "Steps: increase Value Step / source mode", {K::rightKey, 0}, nullptr, steps},
    Definition {"seq.largeUp", "Steps: increase value (coarse)", {K::pageUpKey, 0}, nullptr, steps},
    Definition {"seq.largeDown", "Steps: decrease value (coarse)", {K::pageDownKey, 0}, nullptr, steps},
    Definition {"seq.lanePrev", "Steps: previous lane", {K::homeKey, 0}, nullptr, steps},
    Definition {"seq.laneNext", "Steps: next lane", {K::endKey, 0}, nullptr, steps},
    Definition {"seq.enter", "Steps: toggle Note / Length or open Parameter Lock picker", {K::returnKey, 0}, nullptr, steps},
    Definition {"seq.delete", "Steps: deselect steps / remove Parameter Lock", {K::deleteKey, 0}, nullptr, steps},
    Definition {"seq.reset", "Steps: reset value / Parameter Lock", {K::backspaceKey, 0}, nullptr, steps},
    Definition {"seq.lockPrev", "Steps: previous Parameter Lock", {K::homeKey, alt}, nullptr, steps},
    Definition {"seq.lockNext", "Steps: next Parameter Lock", {K::endKey, alt}, nullptr, steps},
    Definition {"seq.lockClear", "Steps: remove all Parameter Locks on step", {K::deleteKey, alt}, nullptr, steps},
    Definition {"seq.patternUp", "Steps: next pattern", {K::upKey, ctrl}, nullptr, steps},
    Definition {"seq.patternDown", "Steps: previous pattern", {K::downKey, ctrl}, nullptr, steps},
    Definition {"seq.resetLane", "Steps: reset current sequence", {'R', alt}, nullptr, steps},
    Definition {"seq.resetAll", "Steps: reset all sequences", {'R', alt | shift}, nullptr, steps},
    Definition {"seq.info", "Steps: read sequence info", {'I', alt}, nullptr, steps},
    Definition {"seq.bpmUpAlt", "Steps: increase BPM Division (alternate)", {'=', alt | shift}, nullptr, steps},
    Definition {"seq.bpmDownAlt", "Steps: decrease BPM Division (alternate)", {'-', alt}, nullptr, steps},
    Definition {"seq.legato", "Steps: toggle Legato", {'M', 0}, nullptr, steps},
    Definition {"seq.playMode", "Steps: change playback mode", {'P', 0}, nullptr, steps},
    Definition {"seq.startDown", "Steps: decrease Start Step", {'Z', 0}, nullptr, steps},
    Definition {"seq.startUp", "Steps: increase Start Step", {'X', 0}, nullptr, steps},
    Definition {"seq.endDown", "Steps: decrease End Step", {'C', 0}, nullptr, steps},
    Definition {"seq.endUp", "Steps: increase End Step", {'V', 0}, nullptr, steps},
    Definition {"seq.selectAll", "Steps: select visible steps", {'A', ctrl}, nullptr, steps},
    Definition {"seq.copy", "Steps: copy steps", {'C', ctrl}, nullptr, steps},
    Definition {"seq.cut", "Steps: cut steps", {'X', ctrl}, nullptr, steps},
    Definition {"seq.paste", "Steps: paste steps", {'V', ctrl}, nullptr, steps},
    Definition {"seq.copyPattern", "Steps: copy entire pattern", {'C', ctrl | shift}, nullptr, steps},
    Definition {"seq.cutPattern", "Steps: cut entire pattern", {'X', ctrl | shift}, nullptr, steps},
    Definition {"seq.pastePattern", "Steps: paste entire pattern", {'V', ctrl | shift}, nullptr, steps},
    Definition {"seq.undo", "Steps: undo", {'Z', ctrl}, nullptr, steps},
    Definition {"seq.redo", "Steps: redo", {'Z', ctrl | shift}, nullptr, steps},
    Definition {"song.status", "Song: read current row", {K::tabKey, 0}, nullptr, song},
    Definition {"song.select", "Song: toggle row selection", {K::spaceKey, shift}, nullptr, song},
    Definition {"song.preview", "Song: change preview mode (alternate)", {'R', alt}, nullptr, song},
    Definition {"song.loop", "Song: toggle lane loop", {'L', alt}, nullptr, song},
    Definition {"song.insert", "Song: insert pattern after cursor", {'I', alt}, nullptr, song},
    Definition {"song.patternUp", "Song: increase pattern number", {K::upKey, ctrl}, nullptr, song},
    Definition {"song.patternDown", "Song: decrease pattern number", {K::downKey, ctrl}, nullptr, song},
    Definition {"song.clear", "Song: clear entire lane (confirmation)", {K::deleteKey, ctrl}, nullptr, song},
    Definition {"song.undo", "Song: undo", {'Z', ctrl}, nullptr, song},
    Definition {"song.redo", "Song: redo", {'Y', ctrl}, nullptr, song},
    Definition {"song.redoAlt", "Song: redo (alternate)", {'Z', ctrl | shift}, nullptr, song},
    Definition {"song.selectAll", "Song: select all rows", {'A', ctrl}, nullptr, song},
    Definition {"song.copy", "Song: copy rows", {'C', ctrl}, nullptr, song},
    Definition {"song.cut", "Song: cut rows", {'X', ctrl}, nullptr, song},
    Definition {"song.paste", "Song: paste rows", {'V', ctrl}, nullptr, song},
    Definition {"song.lanePrev", "Song: previous lane", {K::leftKey, 0}, nullptr, song},
    Definition {"song.laneNext", "Song: next lane", {K::rightKey, 0}, nullptr, song},
    Definition {"song.up", "Song: previous row", {K::upKey, 0}, nullptr, song},
    Definition {"song.down", "Song: next row", {K::downKey, 0}, nullptr, song},
    Definition {"song.pageUp", "Song: previous five rows", {K::pageUpKey, 0}, nullptr, song},
    Definition {"song.pageDown", "Song: next five rows", {K::pageDownKey, 0}, nullptr, song},
    Definition {"song.first", "Song: first row", {K::homeKey, 0}, nullptr, song},
    Definition {"song.last", "Song: last row", {K::endKey, 0}, nullptr, song},
    Definition {"song.enter", "Song: announce current row", {K::returnKey, 0}, nullptr, song},
    Definition {"song.delete", "Song: delete selected rows", {K::deleteKey, 0}, nullptr, song},
    Definition {"song.selectup", "Song: extend selection up", {K::upKey, shift}, nullptr, song},
    Definition {"song.selectdown", "Song: extend selection down", {K::downKey, shift}, nullptr, song},
    Definition {"song.selectpageUp", "Song: extend selection five rows up", {K::pageUpKey, shift}, nullptr, song},
    Definition {"song.selectpageDown", "Song: extend selection five rows down", {K::pageDownKey, shift}, nullptr, song},
    Definition {"song.selectfirst", "Song: extend selection to first row", {K::homeKey, shift}, nullptr, song},
    Definition {"song.selectlast", "Song: extend selection to last row", {K::endKey, shift}, nullptr, song},
    Definition {"song.selectUpAlt", "Song: extend selection up (alternate)", {K::upKey, ctrl | shift}, nullptr, song},
    Definition {"song.selectDownAlt", "Song: extend selection down (alternate)", {K::downKey, ctrl | shift}, nullptr, song},
    Definition {"picker.close", "Parameter Lock picker: close picker", {K::escapeKey, 0}, nullptr, picker},
    Definition {"picker.add", "Parameter Lock picker: add selected parameter", {K::returnKey, 0}, nullptr, picker},
    Definition {"picker.toggle", "Parameter Lock picker: toggle selected parameter", {K::returnKey, alt}, nullptr, picker},
    Definition {"picker.first", "Parameter Lock picker: first parameter", {K::homeKey, ctrl}, nullptr, picker},
    Definition {"picker.last", "Parameter Lock picker: last parameter", {K::endKey, ctrl}, nullptr, picker},
    Definition {"picker.home", "Parameter Lock picker: first parameter in column", {K::homeKey, 0}, nullptr, picker},
    Definition {"picker.end", "Parameter Lock picker: last parameter in column", {K::endKey, 0}, nullptr, picker},
    Definition {"picker.pageUp", "Parameter Lock picker: previous page in column", {K::pageUpKey, 0}, nullptr, picker},
    Definition {"picker.pageDown", "Parameter Lock picker: next page in column", {K::pageDownKey, 0}, nullptr, picker},
    Definition {"picker.up", "Parameter Lock picker: previous row", {K::upKey, 0}, nullptr, picker},
    Definition {"picker.down", "Parameter Lock picker: next row", {K::downKey, 0}, nullptr, picker},
    Definition {"picker.left", "Parameter Lock picker: previous column", {K::leftKey, 0}, nullptr, picker},
    Definition {"picker.right", "Parameter Lock picker: next column", {K::rightKey, 0}, nullptr, picker}
};
inline constexpr int generalCount = 52;
inline constexpr int sequencerCount = static_cast<int> (definitions.size()) - generalCount;
inline Chord fromKey (const K& key)
{
    int code = key.getKeyCode();
    int mods = key.getModifiers().getRawFlags() & modifierMask;
    if (!(code >= K::F1Key && code <= K::F12Key) && code >= 'a' && code <= 'z') code -= 'a' - 'A';
    // Preset and sequencer BPM aliases use the same canonical chord.
    if (mods == alt && (code == K::numberPadAdd || code == '+')) return {'=', alt | shift};
    if (mods == alt && code == K::numberPadSubtract) return {'-', alt};
    if (mods == (alt | shift) && code == '+') return {'=', alt | shift};
    return {code, mods};
}
inline K toKey (Chord chord)
{
    auto character = chord.code >= K::F1Key && chord.code <= K::F12Key ? 0
                   : chord.code >= 'A' && chord.code <= 'Z' ? chord.code + 'a' - 'A'
                   : chord.code >= 32 && chord.code <= 126 ? chord.code : 0;
    if (chord == Chord {'=', alt | shift}) character = '+';
    return K (chord.code, juce::ModifierKeys (chord.mods), static_cast<juce::juce_wchar> (character));
}
inline juce::String name (Chord chord) { return chord == disabledChord ? juce::String ("Disabled") : toKey (chord).getTextDescription(); }
inline int indexOf (const char* id)
{
    for (size_t i = 0; i < definitions.size(); ++i)
        if (juce::String (definitions[i].id) == id) return static_cast<int> (i);
    return -1;
}
inline bool isFunctionKey (int code) { return code >= K::F1Key && code <= K::F12Key; }
inline bool assignable (Chord chord, unsigned scopes = general)
{
    if (chord == disabledChord) return true;
    if ((chord.mods & ~modifierMask) != 0) return false;
    // The existing command defaults are valid, including the few reserved navigation chords.
    for (const auto& entry : definitions) if ((entry.scopes & scopes) != 0 && chord == entry.original && ((scopes & general) == 0 || (entry.scopes & general) != 0)) return true;
    if (chord.code == K::F4Key && (chord.mods & alt)) return false;
    if (isFunctionKey (chord.code)) return true;
    if ((scopes & general) == 0)
    {
        // All sequencer panels are modal. Allow ordinary keys there, but not
        // system shortcuts or the picker's incremental search letters.
        if ((scopes & picker) != 0 && (chord.mods == 0 || chord.mods == shift)
            && ((chord.code >= 'A' && chord.code <= 'Z') || (chord.code >= '0' && chord.code <= '9'))) return false;
        if (chord.code >= 32 && chord.code <= 126) return true;
        for (const int code : {K::escapeKey, K::returnKey, K::tabKey, K::backspaceKey, K::deleteKey,
                               K::upKey, K::downKey, K::leftKey, K::rightKey, K::homeKey, K::endKey,
                               K::pageUpKey, K::pageDownKey})
            if (chord.code == code) return true;
        return false;
    }
    const bool letter = chord.code >= 'A' && chord.code <= 'Z';
    const bool digit = chord.code >= '0' && chord.code <= '9';
    if (!(letter || digit) || !(chord.mods & (alt | ctrl | command))) return false;
    // Alt+Shift+letter cyclic fallbacks are not assignments; user bindings take priority.
    // Protect ordinary native text editing.
    if ((chord.mods == ctrl || chord.mods == command) && letter
        && juce::String ("ACVXYZ").containsChar (static_cast<juce::juce_wchar> (chord.code))) return false;
    if (chord.mods == alt && chord.code == 'C') return false;
    return true;
}
using MidiBinding = midiCommands::Binding;
inline juce::String midiName (MidiBinding b)
{
    using namespace midiCommands;
    if (b.kind == none) return "Unassigned";
    juce::String result = "Ch " + juce::String (static_cast<int> (b.channel + 1)) + ", ";
    switch (b.kind) {
        case noteOn: result += "Note On "; break;
        case noteOff: result += "Note Off "; break;
        case cc: result += "CC "; break;
        case program: result += "Program "; break;
        case bend: result += "Pitch Bend"; break;
        case pressure: result += "Channel Aftertouch"; break;
        case polyPressure: result += "Poly Aftertouch "; break;
        default: return "Unassigned";
    }
    if (b.kind != bend && b.kind != pressure) result += juce::String (static_cast<int> (b.number));
    if (continuous (b.kind)) {
        constexpr const char* modes[] = {"Trigger", "Increment", "Decrement", "Release"};
        result += ", " + juce::String (modes[b.mode]);
    }
    result += b.consume ? ", Consume" : ", Pass through";
    return result;
}
using MidiRouter = midiCommands::Router<definitions.size()>;
class Settings
{
public:
    Settings() { reset(); }
    void reset() { for (size_t i = 0; i < values.size(); ++i) values[i] = definitions[i].original; midiValues.fill (MidiBinding{}); }
    MidiBinding getMidi (int row) const { return midiValues[static_cast<size_t> (row)]; }
    bool hasMidiBindings() const { for (const auto& b : midiValues) if (b.kind != midiCommands::none) return true; return false; }
    juce::String changeMidi (int row, MidiBinding binding)
    {
        if (! juce::isPositiveAndBelow (row, static_cast<int> (values.size())) || !midiCommands::valid (binding)) return "Invalid MIDI assignment";
        const auto scopes = definitions[static_cast<size_t> (row)].scopes;
        for (size_t i = 0; i < midiValues.size(); ++i)
            if (static_cast<int> (i) != row && (definitions[i].scopes & scopes) != 0 && midiCommands::conflicts (midiValues[i], binding))
                return "MIDI already used by " + juce::String (definitions[i].name);
        midiValues[static_cast<size_t> (row)] = binding;
        return {};
    }
    void publishMidi (MidiRouter& router) const
    {
        std::array<unsigned, definitions.size()> scopes {};
        for (size_t i = 0; i < scopes.size(); ++i) scopes[i] = definitions[i].scopes;
        router.configure (midiValues, scopes);
    }
    Chord get (int row) const { return values[static_cast<size_t> (row)]; }
    Chord get (const char* id) const { const auto row = indexOf (id); return row >= 0 ? get (row) : Chord {}; }
    juce::String hint (const char* id) const
    {
        const auto chord = get (id);
        return chord == disabledChord ? juce::String {} : name (chord);
    }
    int assigned (Chord chord, unsigned scopes = general) const
    {
        if (chord == disabledChord) return -1;
        for (size_t i = 0; i < values.size(); ++i) if ((definitions[i].scopes & scopes) != 0 && values[i] == chord) return static_cast<int> (i);
        return -1;
    }
    int original (Chord chord, unsigned scopes = general) const
    {
        if (chord == disabledChord) return -1;
        for (size_t i = 0; i < definitions.size(); ++i)
            if ((definitions[i].scopes & scopes) != 0 && definitions[i].original == chord) return static_cast<int> (i);
        return -1;
    }
    juce::String change (int row, Chord chord)
    {
        if (! juce::isPositiveAndBelow (row, static_cast<int> (values.size()))) return "Select a command first";
        const auto scopes = definitions[static_cast<size_t> (row)].scopes;
        if (! assignable (chord, scopes)) return "Reserved or unsupported shortcut";
        const int conflict = assigned (chord, scopes);
        if (conflict >= 0 && conflict != row)
            return "Shortcut already used by " + juce::String (definitions[static_cast<size_t> (conflict)].name);
        auto proposed = *this;
        proposed.values[static_cast<size_t> (row)] = chord;
        if (! proposed.hasSequencerExit()) return "Keep at least one exit shortcut in every sequencer context";
        *this = proposed;
        return {};
    }
    bool hasSequencerExit() const
    {
        return get ("sequencer") != disabledChord
            || (get ("seq.close") != disabledChord && get ("midi.cancel") != disabledChord && get ("picker.close") != disabledChord);
    }
    static juce::File file()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Lo-lo78").getChildFile ("LJuno-116").getChildFile ("shortcuts.xml");
    }
    static Settings load (const juce::File& location = file())
    {
        Settings result;
        std::array<bool, definitions.size()> explicitRows {};
        auto xml = juce::XmlDocument::parse (location);
        if (xml == nullptr || ! xml->hasTagName ("SHORTCUTS")) return result;
        for (auto* child = xml->getFirstChildElement(); child != nullptr; child = child->getNextElement())
        {
            if (child->hasTagName ("MIDI"))
            {
                const auto row = indexOf (child->getStringAttribute ("id").toRawUTF8());
                if (row >= 0)
                {
                    const MidiBinding b {static_cast<unsigned> (child->getIntAttribute ("kind")),
                        static_cast<unsigned> (child->getIntAttribute ("channel")), static_cast<unsigned> (child->getIntAttribute ("number")),
                        static_cast<unsigned> (child->getIntAttribute ("mode")), child->getBoolAttribute ("consume")};
                    if (midiCommands::valid (b)) (void) result.changeMidi (row, b);
                }
                continue;
            }
            if (! child->hasTagName ("KEY")) continue;
            const int row = indexOf (child->getStringAttribute ("id").toRawUTF8());
            if (row < 0) continue;
            if (! child->hasAttribute ("code") || ! child->hasAttribute ("mods")) return Settings {};
            const Chord chord {child->getIntAttribute ("code"), child->getIntAttribute ("mods")};
            if (! assignable (chord, definitions[static_cast<size_t> (row)].scopes)) return Settings {};
            result.values[static_cast<size_t> (row)] = chord;
            explicitRows[static_cast<size_t> (row)] = true;
        }
        // Validate the completed snapshot, so swapped keys load correctly.
        for (size_t i = 0; i < result.values.size(); ++i)
            for (size_t j = i + 1; j < result.values.size(); ++j)
                if ((definitions[i].scopes & definitions[j].scopes) != 0
                    && result.values[i] == result.values[j] && result.values[i] != disabledChord)
                {
                    // An older preferences file did not contain sequencer rows.
                    // Preserve explicit user assignments over newly introduced defaults.
                    if (explicitRows[i] && ! explicitRows[j]) result.values[j] = disabledChord;
                    else if (! explicitRows[i] && explicitRows[j]) result.values[i] = disabledChord;
                    else return Settings {};
                }
        return result.hasSequencerExit() ? result : Settings {};
    }
    bool save (const juce::File& destination = file()) const
    {
        if (! hasSequencerExit()) return false;
        juce::XmlElement xml ("SHORTCUTS");
        for (size_t i = 0; i < values.size(); ++i)
        {
            auto* child = xml.createNewChildElement ("KEY");
            child->setAttribute ("id", definitions[i].id);
            child->setAttribute ("code", values[i].code);
            child->setAttribute ("mods", values[i].mods);
            const auto b = midiValues[i];
            if (b.kind != midiCommands::none)
            {
                auto* m = xml.createNewChildElement ("MIDI");
                m->setAttribute ("id", definitions[i].id);
                m->setAttribute ("kind", static_cast<int> (b.kind));
                m->setAttribute ("channel", static_cast<int> (b.channel));
                m->setAttribute ("number", static_cast<int> (b.number));
                m->setAttribute ("mode", static_cast<int> (b.mode));
                m->setAttribute ("consume", b.consume ? 1 : 0);
            }
        }
        if (destination.getParentDirectory().createDirectory().failed()) return false;
        return destination.replaceWithText (xml.toString());
    }
private:
    std::array<Chord, definitions.size()> values {};
    std::array<MidiBinding, definitions.size()> midiValues {};
};
}
