#!/usr/bin/env python3
"""TEST141: explicit ListBox keyboard routing and section theme announcements."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
p = (root/'Source/ShortcutEditorPanel.h').read_text('utf-8')
c = (root/'Source/PluginEditor.cpp').read_text('utf-8')
assert 'class CommandList final : public juce::ListBox' in p
assert 'if (onKey && onKey (key)) return true;' in p
assert 'list.setWantsKeyboardFocus (true);' in p
assert 'list.onKey = [this]' in p
assert 'juce::MessageManager::callAsync' in p
assert 'safe->announceSelectedRow();' in p
nav = p.split('bool navigateList (Chord chord)', 1)[1].split('void returnKeyPressed', 1)[0]
for key in ('upKey', 'downKey', 'homeKey', 'endKey', 'pageUpKey', 'pageDownKey'):
    assert f'K::{key}' in nav
assert 'if (chord.mods != 0) return false;' in nav
assert 'target = juce::jlimit (0, count - 1, target);' in nav
assert 'if (target != row)' in nav
assert 'list.selectRow (target);' in nav and 'list.scrollToEnsureRowIsOnscreen (target);' in nav
assert 'if ((fromGeneral || fromSequence) && navigateList (chord)) return true;' in p
changed = p.split('void rowChanged (bool sequence, int row)', 1)[1].split('void announceSelectedRow()', 1)[0]
assert 'report (commandName ((sequence ? generalCount : 0) + row));' in changed
assert '! capturing && target.hasKeyboardFocus (true)' in changed
assert 'if (next <= 1) { sequenceActive = next == 1; announceSelectedRow(); }' in p
assert 'finishCapture(); announceSelectedRow(); return true;' in p
page = c.split('void LJuno116AudioProcessorEditor::announcePage()', 1)[1].split('void LJuno116AudioProcessorEditor::updateParameterList()', 1)[0]
assert 'if (parameterSelector.isKeyboardTheme())\n        message += ", Keyboard";' in page
assert 'Standard"' not in page
native = c.split('pageSelector.onChange = [this]', 1)[1].split('pageSelector.setExplicitFocusOrder', 1)[0]
assert 'displayedPageIndex != previousPage && parameterSelector.isKeyboardTheme()' in native
assert 'announceMessage ("Keyboard");' in native
assert native.index('updateParameterList();') < native.index('parameterSelector.isKeyboardTheme()')
assert 'test141_shortcut_list_accessibility.py' in (root/'.github/workflows/build-windows.yml').read_text('utf-8')
print('OK TEST141: explicit list navigation, focus and row announcements, Keyboard-only section suffix')
