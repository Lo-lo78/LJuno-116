#!/usr/bin/env python3
"""TEST138 structural integration checks; real JUCE settings test runs in the Windows build."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
cpp = (root/'Source/PluginEditor.cpp').read_text('utf-8')
h = (root/'Source/PluginEditor.h').read_text('utf-8')
settings = (root/'Source/ShortcutPreferences.h').read_text('utf-8')
panel = (root/'Source/ShortcutEditorPanel.h').read_text('utf-8')
workflow = (root/'.github/workflows/build-windows.yml').read_text('utf-8')
ids = re.findall(r'Definition \{"([^"]+)"', settings)
assert len(ids) == len(set(ids)) == 175
assert 'editShortcutsButton { "Edit Shortcuts" }' in h
assert 'editShortcutsButton.onClick = [this] { openShortcutEditor(); }' in cpp
assert 'editShortcutsButton.setBounds' in cpp
assert 'editorChord' not in settings and 'editorChord' not in cpp
assert 'shortcutSettings = ljuno::shortcuts::Settings::load();' in cpp
assert 'if (! proposed.save()) return false;' in cpp
assert cpp.index('if (! proposed.save()) return false;') < cpp.index('shortcutSettings = proposed;')
assert 'shortcuts.xml' in settings and 'setAttribute ("id", definitions[i].id)' in settings
assert 'if (conflict >= 0 && conflict != row)' in settings
assert 'result.values[i] == result.values[j]' in settings
wrapper = cpp.split('bool LJuno116AudioProcessorEditor::keyPressed (',1)[1].split('bool LJuno116AudioProcessorEditor::dispatchKeyPressed',1)[0]
assert wrapper.index('shortcutSettings.assigned (chord)') < wrapper.index('shortcutSettings.original (chord)')
assert 'return handled || chord != original;' in wrapper
assert 'dispatchKeyPressed (physicalKey, originatingComponent)' in wrapper
assert 'mainShortcutContext()' in wrapper
assert 'shortcutSettings.get ("theme").code' in cpp
assert 'parameterValue.hideTextBox (false)' in cpp and 'shortcutReturnToNumeric' in cpp
assert 'restoreOverlayReturnFocus (parameterSelector)' in cpp
assert 'capture.onKey' in panel and 'pending.change (row, chord)' in panel
assert 'if (lookup)' in panel and 'pending.get (candidate) == chord' in panel
assert 'pending.reset();' in panel and 'onSave (pending)' in panel
assert 'if (onClose) onClose();' in panel
assert 'test138_edit_shortcuts.py' in workflow
assert '--shortcut-settings-test' in (root/'Tests/SynthSmokeTest.cpp').read_text('utf-8')
assert 'LJunoShortcutSettings' in (root/'Tools/build-windows.ps1').read_text('utf-8')
print('OK TEST138: 175 stable commands, modal capture, persistence, remap precedence, lookup, reset and recovery')
