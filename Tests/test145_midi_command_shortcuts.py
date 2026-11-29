"""TEST145 integration checks; independent router executable checks behavior."""
from pathlib import Path
r = Path(__file__).resolve().parents[1]
s = (r/'Source/ShortcutPreferences.h').read_text()
p = (r/'Source/ShortcutEditorPanel.h').read_text()
e = (r/'Source/PluginEditor.cpp').read_text()
c = (r/'Source/PluginProcessor.cpp').read_text()
assert 'std::array<MidiBinding, definitions.size()> midiValues' in s
assert 'createNewChildElement ("MIDI")' in s and 'hasTagName ("MIDI")' in s
assert 'midiCommands::conflicts' in s and 'definitions[i].scopes & scopes' in s
assert 'Keyboard: ' in p and 'MIDI: ' in p and 'pending.getMidi (row)' in p
assert 'beginCapture (false, true)' in p and 'K::deleteKey && chord.mods == shift' in p
assert 'void acceptMidi (midiCommands::Event event)' in p and 'pending.changeMidi (row, b)' in p
assert 'onCaptureChanged' in p and 'midiLearnButton' in p and 'midiConsumeButton' in p
assert 'action.token != router.token()' in e and 'shortcutEditor.acceptMidi (action.event)' in e
assert 'dispatchKeyPressed (toKey (definition.original), focused)' in e
assert 'if (!isShowing()) return 0;' in e
assert 'shortcutSettings.hasMidiBindings() || scope == ljuno::midiCommands::learn' in e
assert 'midiCommandRouter.setMode (0, true)' in e
assert c.index('filterMidiCommands (midi);') < c.index('if (midiStepEntry.needsFiltering()')
assert 'midiCommandScratch.ensureSize (65536)' in c
assert 'LJunoMidiCommandRouterTest' in (r/'Tools/build-windows.ps1').read_text()
print('OK TEST145: independent keyboard/MIDI preferences, learning, scoped dispatch and MIDI input filtering')
