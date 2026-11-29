from pathlib import Path
import re
r = Path(__file__).resolve().parents[1]
s = (r/'Source/ShortcutPreferences.h').read_text()
c = (r/'Source/PluginEditor.cpp').read_text()
p = (r/'Source/ShortcutEditorPanel.h').read_text()
g = (r/'Source/GeneratedPages.h').read_text()
sections = re.findall(r'Definition \{"section\.[^"]+", "Go to section: [^"]+", disabledChord, "([^"]+)"\}', s)
pages = re.findall(r'\{ "([^"]+)", page\d+ParameterIds', g)
assert len(sections) == 16 and sections == pages
assert 'if (letter && chord.mods == (alt | shift)) return false;' not in s
assert 'if (chord == disabledChord) return -1;' in s.split('int original (Chord chord,',1)[1]
wrapper = c.split('::keyPressed (const juce::KeyPress& physicalKey',1)[1].split('::dispatchKeyPressed',1)[0]
assert wrapper.index('shortcutSettings.assigned (chord)') < wrapper.index('definition.section != nullptr') < wrapper.rindex('dispatchKeyPressed (physicalKey')
assert 'requestShortcutFocus (parameterSelector);' in wrapper
assert 'selectPageByInitial (initial);' in c
assert 'keyboardDirectKeyDown' not in c
assert 'if (target == current)\n                    {\n                        updateCurrentParameterLabel();\n                        announceMessage (parameterSelector.getText());' in c
assert 'directKeyboardKey || cyclicSectionKey' in c
assert 'target.setTitle (' in p
assert 'updateCurrentRowAccessibility();' in p.split('void rowChanged (bool sequence, int row)',1)[1].split('void announceSelectedRow()',1)[0]
assert 'void refresh() { list.updateContent(); sequenceList.updateContent(); updateCurrentRowAccessibility();' in p
assert 'list.selectRow (0);\n        updateCurrentRowAccessibility();' in p
print('OK TEST143: 16 optional section bindings, fallback precedence, repeat query, current row accessibility')
