from pathlib import Path
root = Path(__file__).resolve().parents[1]
c = (root/'Source/PluginEditor.cpp').read_text('utf-8')
s = (root/'Source/ShortcutPreferences.h').read_text('utf-8')
t = (root/'Tests/SynthSmokeTest.cpp').read_text('utf-8')
assert 'editorChord' not in s and 'editorChord' not in c
assert 'editShortcutsButton.setWantsKeyboardFocus (true)' in c
assert 'editShortcutsButton.setExplicitFocusOrder (4)' in c
assert 'editShortcutsButton.setDescription ("Edit main-window keyboard shortcuts")' in c
assert 'settings.change (theme, {\'K\', alt}).isEmpty()' in t
focus = c.split('::normaliseFocusTarget (',1)[1].split('::rememberOverlayReturnFocus()',1)[0]
assert '&editShortcutsButton' in focus
wrapper = c.split('::keyPressed (const juce::KeyPress& physicalKey',1)[1].split('::dispatchKeyPressed',1)[0]
assert 'originatingComponent == &editShortcutsButton && chord.mods == 0' in wrapper
assert 'juce::KeyPress::returnKey || chord.code == juce::KeyPress::spaceKey' in wrapper
assert 'editShortcutsButton.triggerClick()' in wrapper
block = c.split('// Exactly four stops in the MAIN Tab cycle',1)[1].split('// Also return',1)[0]
assert 'static_cast<juce::Component&> (parameterValue)\n                                            : static_cast<juce::Component&> (editShortcutsButton)' in block
assert 'if (backwards)\n                requestShortcutFocus (editShortcutsButton)' in block
assert 'else if (originatingComponent == &editShortcutsButton)\n        {\n            if (backwards)\n                parameterValue.showTextBox();' in block
hints = c.split('::updateShortcutHints()',1)[1].split('::openShortcutEditor()',1)[0]
assert 'shortcutSettings.hint (id)' in hints
assert 'disabledChord ? juce::String {} : name (chord)' in s
for control, key in [('pageSelector','section'), ('parameterSelector','grid'), ('parameterValue','value')]:
    assert f'{control}.shortcutHint = hint ("{key}")' in hints
    assert f'{control}.setLineReadingMode()' in hints
assert 'editShortcutsButton.setBounds (valueRow.removeFromRight' in c
assert 'juce::String shortcutHint {' not in (root/'Source/PluginEditor.h').read_text('utf-8')
assert 'settings.hint ("grid")' in t
assert 'disabledRestored.hint ("grid").isEmpty()' in t
for button, key in [('sequencerButton','sequencer'), ('resetParameter','reset'), ('initializeSynth','initialize'), ('loadPreset','browser'), ('savePreset','save'), ('help','help'), ('aboutButton','about')]:
    assert f'{button}.setDescription (hint ("{key}"))' in hints
print('OK TEST140: four-stop Tab cycle, native button activation, focus restoration, unreserved Alt+K, current hints')
