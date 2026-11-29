# TEST137 — Keyboard theme

Based on release 0.99.67. DSP and VST3 parameter IDs unchanged.

From the main parameter grid (Alt+L), press Ctrl+Alt+K to toggle Standard / Keyboard. The selected parameter and its value are preserved. Each section remembers its own theme in the existing local settings.xml, separate from presets and project state. The default is Standard.

Keyboard: 1234567890, QWERTYUIOP, ASDFGHJKL, ZXCVBNM select the 36 visible parameters of the current block. Alt+Up/Down selects the first parameter of the previous/next block. Missing slots and block boundaries are silent. Up/Down change the value, Left/Right change Step, Page Up/Down use the existing large adjustment, Home/End set maximum/minimum. Backspace resets the parameter. All existing LJuno page navigation, automation, numeric editor, preset browser and sequencer shortcuts remain unchanged; Keyboard navigation applies only to the main parameter grid. Dynamic FX sections use the currently visible parameter order.

Manual test in REAPER/NVDA: toggle in Osc; select 1, Q, A, Z; change values; go to second block and test an empty slot; return to Standard without moving selection; toggle only Filter; switch sections, close/reopen the editor, restart REAPER and open another instance; verify both preferences survive and preset loads do not change them. Verify Alt+E, Ctrl+Shift+A and Alt+Q as before.
