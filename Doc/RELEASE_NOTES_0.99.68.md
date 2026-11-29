# LJuno-116 0.99.68 — Keyboard Theme and Customizable Shortcuts

**Release date:** 29 November 2026  
**Based on:** TEST141 (TEST137–141)  
**Previous release:** 0.99.67

## Keyboard theme

From the main Grid, Ctrl+Alt+K toggles Standard and Keyboard without changing the selected parameter. Each section remembers its own theme locally, independently of presets and projects; Standard is the default. Entering a Keyboard section adds only “Keyboard” to the section announcement. In Standard, incremental search remains available. In Keyboard, 1234567890, QWERTYUIOP, ASDFGHJKL and ZXCVBNM select the 36 visible parameters in each block. Alt+Up/Down moves between blocks; Up/Down changes value, Left/Right changes Step, Page Up/Down makes a larger adjustment, Home/End sets maximum/minimum, and Backspace resets. Missing slots and boundaries are silent.

## Edit Shortcuts

The main Tab cycle is Grid, Value, numeric Edit, Edit Shortcuts; Shift+Tab reverses. Open Edit Shortcuts with Enter or Space on its button (no dedicated shortcut). Up/Down selects and announces a command and its binding; Home/End and Page Up/Down navigate the list. Enter captures a new chord; Escape cancels capture; Delete or Disable selected disables the command. Alt+S searches by chord without executing it. Conflicts are reported; Reset selected and Reset all restore defaults. OK saves and applies, Cancel discards. There are 35 configurable main-window commands; displayed and spoken shortcut hints follow the active assignments and disappear when disabled. Direct Keyboard keys, native navigation and internal sequencer, Song Editor and browser commands remain fixed. Shortcuts are saved locally, separately from presets. Some shortcut-only buttons may become unreachable directly from the keyboard when disabled; Edit Shortcuts remains reachable by Tab. All combinations shown in this guide are defaults.

Theme preferences are in `%APPDATA%/Lo-lo78/LJuno-116/settings.xml`; shortcut assignments in `shortcuts.xml` in the same directory. The editor opens from the main Tab cycle, not Alt+K. DSP, presets and parameter IDs are unchanged. About, Help (eight languages), six HTML manuals, README and build metadata are updated.
