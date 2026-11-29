"""Check the complete catalog and scoped routing, independently of JUCE."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
s = (root/'Source/ShortcutPreferences.h').read_text()
p = (root/'Source/ShortcutEditorPanel.h').read_text()
c = (root/'Source/PluginEditor.cpp').read_text()
rows = []
scopes = {'general':1, 'steps':2, 'song':4, 'midiEntry':8, 'picker':16, 'sequencerScopes':30}
for line in s.splitlines():
    m = re.search(r'Definition \{"([^"]+)", "[^"]+", (.*)\},?$', line.strip())
    if not m: continue
    id, tail = m.groups()
    if tail.startswith('disabledChord'): chord = None; scope = 1
    else:
        chord, _, extra = tail.partition('}')
        chord = chord.strip('{')
        # Modifiers are normalized in the data definitions.
        scope = sum(scopes[x.strip()] for x in extra.split('nullptr,',1)[1].split('|')) if 'nullptr,' in extra else 1
    rows.append((id, chord, scope))
assert len(rows) == 175 and len({row[0] for row in rows}) == 175
assert rows[51] == ('editShortcuts', None, 1)
assert all(scope & 1 for _,_,scope in rows[:52])
assert all(not scope & 1 for _,_,scope in rows[52:])
for i,(id,a,scope) in enumerate(rows):
    for id2,b,scope2 in rows[i+1:]:
        assert not (a is not None and a==b and scope & scope2), (id,id2,a)
for i,k in enumerate('QWERTYUIASDFGHJK',1):
    assert (f'seq.step{i:02}',f"'{k}', 0",10) in rows
for i in range(1,11): assert (f'seq.page{i}',f"'{i%10}', 0",2) in rows
for id in ['seq.song','seq.copy','seq.copyPattern','seq.redo','seq.midi','midi.cancel','midi.speak','midi.pause','song.insert','song.copy','song.clear','song.selectUpAlt','picker.add','picker.toggle','picker.close']:
    assert id in {r[0] for r in rows}
assert 'sequenceList.setModel (&sequenceModel)' in p
assert 'switchList (chord.code == K::rightKey)' in p
assert 'activeList().selectRow (row - offset())' in p
assert 'selectedCommand()' in p and 'literalNext = true' in p
assert 'editShortcutsButton.setDescription (hint ("editShortcuts"))' in c
wrapper=c.split('::keyPressed (const juce::KeyPress& physicalKey',1)[1].split('::dispatchKeyPressed',1)[0]
assert wrapper.index('shortcutSettings.assigned (chord, scope)') < wrapper.index('shortcutSettings.original (chord, scope)')
assert 'dispatchKeyPressed (toKey (original), originatingComponent)' in wrapper
assert 'juce::String (definition.id) == "editShortcuts"' in wrapper
assert 'songView && songConfirmClear' in wrapper
assert 'explicitRows[i] && ! explicitRows[j]' in s and 'hasSequencerExit()' in s
print('OK TEST144: 52 General + 123 Sequencer commands, context defaults, editor navigation and remapping')
