#!/usr/bin/env python3
from pathlib import Path
root = Path(__file__).resolve().parents[1]
s = (root / 'Source/PluginEditor.cpp').read_text(encoding='utf-8')
h = (root / 'Source/PluginEditor.h').read_text(encoding='utf-8')
key = s.split('bool LJuno116AudioProcessorEditor::keyPressed', 1)[1]
toggle = key.split('// Ctrl+Alt+K changes only', 1)[1].split('// Alt+Up/Down in the Keyboard grid', 1)[0]
assert 'themeModifiers.isCtrlDown() && themeModifiers.isAltDown()' in toggle
assert 'saveKeyboardThemePreference (page, keyboard)' in toggle
assert 'setSelectedItemIndex' not in toggle and 'changeSelectedValue' not in toggle
assert 'announceMessage (keyboard ? "Keyboard" : "Standard")' in toggle
assert 'parameterSelector.setKeyboardTheme (loadKeyboardThemePreference (pageIndex));' in s
assert 'keyboardThemeAttribute (pageIndex)' in s
assert 'setAttribute (keyboardThemeAttribute (pageIndex), keyboard)' in s
assert 'keyboardTheme ? "Keyboard" : "Grid"' in h
assert key.index('// Alt+Up/Down in the Keyboard grid') < key.index('if (character == \'n\')')
assert key.index('// Ctrl+Alt+K changes only') > key.index('if (sequencerEditorOpen)\n    {')
assert key.index('// Reuse the existing value and Step engine.') < key.index('return selectNextParameterStartingWith (character,')
assert 'target >= 0' in key and 'parameterKeyboard::keyTarget' in key and 'parameterKeyboard::blockTarget' in key
assert 'void LJuno116AudioProcessorEditor::releaseKeyboardThemeKeys()' in s
assert 'test137_keyboard_theme.py' in (root / '.github/workflows/build-windows.yml').read_text()
print('OK TEST137: shortcut priority, local per-section preference, shared value engine and modal isolation')
