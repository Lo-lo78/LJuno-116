// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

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
struct Definition { const char* id; const char* name; Chord original; const char* section = nullptr; };
inline const std::array definitions {
    Definition {"theme", "Toggle Standard / Keyboard theme", {'K', ctrl | alt}},
    Definition {"automation", "Toggle parameter automation", {'A', ctrl | shift}},
    Definition {"section", "Focus section selector", {'D', alt}},
    Definition {"grid", "Focus parameter grid", {'L', alt}},
    Definition {"value", "Focus parameter value", {'V', alt}},
    Definition {"numeric", "Edit numeric value", {'E', alt}},
    Definition {"reset", "Reset parameter", {'R', alt}},
    Definition {"initialize", "Initialize synth", {'I', alt}},
    Definition {"sequencer", "Open sequencer", {'Q', alt}},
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
    Definition {"transport", "Toggle Space transport mode", {'P', alt}},
    Definition {"preview", "Change preview mode", {'M', alt}},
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
    Definition {"rowsUp", "Increase grid rows", {'.', alt}},
    Definition {"rowsDown", "Decrease grid rows", {',', alt}},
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
    Definition {"section.sequencer", "Go to section: Sequencer", disabledChord, "Sequencer"}
};
inline Chord fromKey (const K& key)
{
    int code = key.getKeyCode();
    int mods = key.getModifiers().getRawFlags() & modifierMask;
    if (!(code >= K::F1Key && code <= K::F12Key) && code >= 'a' && code <= 'z') code -= 'a' - 'A';
    // Existing preset aliases (main page only).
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
inline bool assignable (Chord chord)
{
    if (chord == disabledChord) return true;
    if ((chord.mods & ~modifierMask) != 0) return false;
    // The existing command defaults are valid, including the few reserved navigation chords.
    for (const auto& entry : definitions) if (chord == entry.original) return true;
    if (chord.code == K::F4Key && (chord.mods & alt)) return false;
    if (isFunctionKey (chord.code)) return true;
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
class Settings
{
public:
    Settings() { reset(); }
    void reset() { for (size_t i = 0; i < values.size(); ++i) values[i] = definitions[i].original; }
    Chord get (int row) const { return values[static_cast<size_t> (row)]; }
    Chord get (const char* id) const { const auto row = indexOf (id); return row >= 0 ? get (row) : Chord {}; }
    juce::String hint (const char* id) const
    {
        const auto chord = get (id);
        return chord == disabledChord ? juce::String {} : name (chord);
    }
    int assigned (Chord chord) const
    {
        if (chord == disabledChord) return -1;
        for (size_t i = 0; i < values.size(); ++i) if (values[i] == chord) return static_cast<int> (i);
        return -1;
    }
    int original (Chord chord) const
    {
        if (chord == disabledChord) return -1;
        for (size_t i = 0; i < definitions.size(); ++i)
            if (definitions[i].original == chord) return static_cast<int> (i);
        return -1;
    }
    juce::String change (int row, Chord chord)
    {
        if (! juce::isPositiveAndBelow (row, static_cast<int> (values.size()))) return "Select a command first";
        if (! assignable (chord)) return "Reserved or unsupported shortcut";
        const int conflict = assigned (chord);
        if (conflict >= 0 && conflict != row)
            return "Shortcut already used by " + juce::String (definitions[static_cast<size_t> (conflict)].name);
        values[static_cast<size_t> (row)] = chord;
        return {};
    }
    static juce::File file()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Lo-lo78").getChildFile ("LJuno-116").getChildFile ("shortcuts.xml");
    }
    static Settings load (const juce::File& location = file())
    {
        Settings result;
        auto xml = juce::XmlDocument::parse (location);
        if (xml == nullptr || ! xml->hasTagName ("SHORTCUTS")) return result;
        for (auto* child = xml->getFirstChildElement(); child != nullptr; child = child->getNextElement())
        {
            if (! child->hasTagName ("KEY")) continue;
            const int row = indexOf (child->getStringAttribute ("id").toRawUTF8());
            if (row < 0) continue;
            if (! child->hasAttribute ("code") || ! child->hasAttribute ("mods")) return Settings {};
            const Chord chord {child->getIntAttribute ("code"), child->getIntAttribute ("mods")};
            if (! assignable (chord)) return Settings {};
            result.values[static_cast<size_t> (row)] = chord;
        }
        // Validate the completed snapshot, so swapped keys load correctly.
        for (size_t i = 0; i < result.values.size(); ++i)
            for (size_t j = i + 1; j < result.values.size(); ++j)
                if (result.values[i] == result.values[j] && result.values[i] != disabledChord) return Settings {};
        return result;
    }
    bool save (const juce::File& destination = file()) const
    {
        juce::XmlElement xml ("SHORTCUTS");
        for (size_t i = 0; i < values.size(); ++i)
        {
            auto* child = xml.createNewChildElement ("KEY");
            child->setAttribute ("id", definitions[i].id);
            child->setAttribute ("code", values[i].code);
            child->setAttribute ("mods", values[i].mods);
        }
        if (destination.getParentDirectory().createDirectory().failed()) return false;
        return destination.replaceWithText (xml.toString());
    }
private:
    std::array<Chord, definitions.size()> values {};
};
}
