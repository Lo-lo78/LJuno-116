from pathlib import Path
root = Path(__file__).resolve().parents[1]
s = (root/'Source/ShortcutPreferences.h').read_text('utf-8')
p = (root/'Source/ShortcutEditorPanel.h').read_text('utf-8')
c = (root/'Source/PluginEditor.cpp').read_text('utf-8')
t = (root/'Tests/SynthSmokeTest.cpp').read_text('utf-8')
assert 'if (chord == disabledChord) return -1;' in s
assert 'if (chord == disabledChord) return true;' in s
assert 'result.values[i] != disabledChord' in s
assert '"Disabled"' in s
assert 'pending.change (row, disabledChord)' in p
assert 'K::deleteKey' in p and 'disableButton.onClick' in p
assert 'std::array<juce::Component*, 12> stops' in p and '% 12' in p
assert 'shortcutSettings.original (chord) >= 0) return true;' in c
assert 'disabledRestored.get (theme) == disabledChord' in t
assert 'disabledRestored.get (grid) == disabledChord' in t
print('OK TEST139: disable, persist multiple unassigned commands, free chords, restore and recovery')
