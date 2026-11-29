# TEST145 — Keyboard and MIDI command assignments

Based on LJuno-116 0.99.68 TEST144. Public version and sound engine are unchanged.

## Quick start (English)

Edit Shortcuts still has General (52 commands) and Sequencer (123 commands). Every row now reports its Keyboard and MIDI assignments independently. Left/Right selects the list, Up/Down selects a command; the accessible row includes both assignments.

- Enter: learn the next keyboard chord OR incoming MIDI channel event. Only the matching assignment is changed. Shift+Enter or MIDI Learn: MIDI only. Escape cancels. To learn Note Off, hold the note before entering capture and release it afterwards. MIDI passes through during learning.
- Delete: clear the keyboard assignment. Shift+Delete or Clear MIDI: clear MIDI only. Reset key restores the original key without clearing MIDI. Reset all restores keyboard defaults and clears all MIDI assignments. OK commits both; Cancel discards both.
- Alt+S: search by pressing a key or sending MIDI. The existing Ctrl+Shift+F12 literal keyboard capture is preserved. Tab reaches MIDI Learn, Clear MIDI, MIDI Mode, Consume MIDI, OK and Cancel.
- Supported MIDI 1.0 channel messages: Note On, Note Off (including Note On velocity zero), CC, Program Change, Pitch Bend, Channel and Polyphonic Aftertouch. Channel and note/controller/program number identify an assignment. The host must actually deliver the event to the plug-in. System realtime messages, SysEx and MIDI 2.0 UMP are not command triggers.
- MIDI Mode for CC, pitch bend and aftertouch: Trigger (cross 64 upwards, or pitch bend centre 8192), Increment (any increase), Decrement (any decrease), Release (cross downwards). Increment/Decrement are for absolute-value controls, not relative encoder protocols. The first absolute value establishes direction history. MIDI Mode on an unassigned row selects the mode for the next learn, allowing opposite-direction assignments on the same controller. Overlapping modes in the same context conflict.
- Consume MIDI is off by default. Toggle it to intercept the mapped input instead of allowing normal musical processing. If the same controller is mapped to opposite directions and either assignment consumes, its messages are intercepted in that context. Note Off assignments with Consume also intercept their matching Note On, except a note already passed to the instrument. Outstanding intercepted note releases are filtered even when the editor closes. Channel Mode CC 120–127 cannot be consumed.
- MIDI commands execute only while the editor is showing and in the matching context. They are disabled while editing shortcut preferences (except learn/search) and during destructive song confirmation. The plugin cannot distinguish track playback from live MIDI input: for controller-only commands, use a dedicated MIDI channel/track. Host transport is not synthesized; Space remains a host gesture in DAW transport mode.
- MIDI assignments are saved as separate MIDI XML elements in the existing shortcuts.xml, alongside the stable keyboard IDs. Older files remain valid. No preset or host-state changes. The fixed 36 parameter selector keys and the native browser/confirmation controls are not new catalog entries.

## Guida rapida (italiano)

In Edit Shortcuts ogni riga annuncia nome del comando, assegnazione Keyboard e assegnazione MIDI. Freccia Destra/Sinistra cambia lista General/Sequencer. Invio acquisisce una combinazione della tastiera oppure un messaggio MIDI. Shift+Invio acquisisce soltanto MIDI. Esc annulla. Per acquisire Note Off tieni premuta la nota prima di entrare in acquisizione e rilasciala dopo. Canc disabilita soltanto la tastiera; Shift+Canc soltanto MIDI. Alt+S cerca anche via MIDI. Reset key ripristina il tasto; Reset all ripristina i tasti e cancella le assegnazioni MIDI. OK salva, Cancel annulla.

MIDI Mode sceglie Trigger, Increment, Decrement o Release per i controlli continui. Trigger scatta attraversando verso l'alto il valore 64 (centro 8192 per Pitch Bend); Release attraversandolo verso il basso. Increment/Decrement seguono i valori assoluti. Se una riga non ha ancora MIDI, MIDI Mode prepara la modalità per il prossimo Learn. Consume MIDI, inizialmente disattivato, intercetta l'evento musicale: le note consumate non devono lasciare Note Off spurii. Durante Learn il MIDI continua a suonare. Il canale 16 è un possibile canale di controllo, non un vincolo. I comandi sono attivi solo quando la finestra è aperta e nel contesto corretto. Anche il MIDI riprodotto da REAPER può eseguire un comando: separare il canale di controllo da quello musicale.

Sono supportati Note On/Off, CC, Program Change, Pitch Bend e aftertouch di canale/polifonico. L'assegnazione dipende dagli eventi realmente consegnati dal VST3 all'interno di REAPER. SysEx, messaggi di sistema e UMP MIDI 2.0 non sono assegnabili. L'invio di un comando al trasporto di REAPER non è simulato.

## Implementation and test notes

A bounded SPSC queue passes command IDs or learned messages from audio to UI. Atomic routing configuration and generation tags prevent stale actions from being dispatched after context changes. With no MIDI mappings and no learning, the new UI timer stops. With mappings, the timer polls at 20 ms and processes at most 32 events per tick. The router itself has no allocations/locks; the MIDI filter reserves a 64 KiB scratch buffer in prepareToPlay, but exceptionally large MIDI bursts may grow the JUCE buffer. The original synth receives unconsumed events with original sample timestamps. The command queue drops excess actions instead of blocking the audio thread. No special CPU ISA is required. UI shortcuts are not sample-accurate sound automation.

Standalone C++ tests cover decoding, scoped actions, note pairing, learn latching, threshold modes, conflicts and overflow. Windows JUCE smoke checks cover persistence and separate assignments; actual VST3 MIDI delivery, screen reader and UI focus require REAPER testing.
