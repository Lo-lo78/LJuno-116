# TEST143 — Keyboard and shortcut refinement

Based on the published 0.99.68 sources. No release version change.

- Edit Shortcuts lists 51 commands, including all 16 individual section targets. The latter default to Unassigned. Existing Alt+Shift+letter cyclic section shortcuts remain fallback gestures; an explicit assignment wins, and deleting it restores the fallback. Actual assigned commands still conflict with one another. Existing settings load by stable IDs.
- Direct Keyboard letter/digit gestures re-read the current parameter with its freshly updated value when already selected; invalid positions stay silent. Holding a key can now repeat the announcement according to OS key repeat. Standard navigation is unchanged.
- The focused shortcut list exposes the current command and binding as its accessible title, updated on selection, opening, capture, reset, and disable. Explicit row announcements and navigation remain in place.

Windows/NVDA acceptance tests:
1. Assign Alt+Shift+E to EQ. Press it repeatedly: only EQ should be opened. Delete that binding and save; Alt+Shift+E cycles Env/EQ again. Reopen plugin and verify persistence, conflict handling and reset.
2. In Keyboard, press a valid direct key, change its value, press the same key again twice. Each separate press must read the name and current value; unused positions stay silent.
3. In Edit Shortcuts, move with Up/Down and use NVDA+Up after every selection, after assigning/disabling a shortcut and after returning from capture. The current row and binding should be read, rather than the generic list name.
4. Check existing section shortcuts and modal editing remain unchanged.

42 workflow Python checks and standalone C++ Keyboard mapping test passed in the preparation environment. JUCE/Windows build, settings runtime test and NVDA behavior require validation on Windows.
