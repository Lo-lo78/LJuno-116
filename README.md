# LJuno-116 0.99.70 — 22 December 2026

In Filter Routing each source (L1, L2, Noise) has Warm LP, Warm BP, Warm HP (Off/On), Warm Cutoff (0–2047, step 1, default 1200) and Warm Resonance (0–15, step 0.1, default 0). All switches default to Off; earlier presets retain the original sound.

LP, BP and HP are combinable outputs of the original Biscot 8580 Warm filter, not cascaded filters. Enabling any tap replaces the local and main LP/HP filters only for its source; disabling all three restores the original filters. Formant, saturation, routing and effects remain available. Cutoff and resonance are shared by the enabled taps of each source; the old cutoff, resonance and slope do not affect that Warm source.

Envelope and velocity modulation continue to work. LP or LP+BP uses LP cutoff modulation; HP or HP+BP uses HP modulation. BP alone or LP+HP (including all three) uses the average of LP and HP movement in octaves, including key follow, LFO, Arp and Micro Motion. The existing BP LFO depth is not doubled. Switching filter engines resets only the affected source and may cause a transient in a held note; switching active taps retains the filter state.

Try Warm LP L1 On with a low Warm Cutoff L1, all three L2 switches Off, and Warm BP Noise On. The 15 new controls support host automation and sequencer Parameter Locks. Find Filter Routing via the section list (Alt+D by default).

In Filter Routing, per ogni sorgente (L1, L2, Noise) trovi Warm LP, Warm BP, Warm HP (Off/On), Warm Cutoff (0–2047, passo 1, default 1200) e Warm Resonance (0–15, passo 0,1, default 0). Tutti gli interruttori partono da Off e i preset precedenti mantengono il percorso originale.

LP, BP e HP sono tre uscite combinabili del filtro originale Biscot 8580 Warm, non tre filtri in cascata. Attivandone almeno una si sostituiscono i filtri locali e LP/HP principali della sola sorgente interessata; disattivandole tutte si ritorna al filtro tradizionale. Formante, saturazione, routing ed effetti restano disponibili. Le bande attive di ogni sorgente condividono cutoff e risonanza; cutoff, risonanza e pendenza tradizionali non agiscono sulla sorgente Warm.

Inviluppo e velocity continuano a modulare il cutoff. LP o LP+BP usa le modulazioni LP; HP o HP+BP usa le modulazioni HP. Solo BP oppure LP+HP (anche con tutte e tre le bande) usa la media in ottave delle modulazioni LP e HP, inclusi Key Follow, LFO, Arp e Micro Motion. Il depth BP degli LFO non viene raddoppiato. Cambiare motore del filtro reinizializza solo la sorgente interessata e può causare un transitorio durante una nota; cambiare le bande attive conserva lo stato.

Prova Warm LP L1 On con Warm Cutoff L1 basso, tutti gli interruttori L2 Off e Warm BP Noise On. I 15 nuovi parametri supportano automazione e Parameter Locks del sequencer. Apri Filter Routing dall’elenco delle sezioni (Alt+D di default).

About, Help in eight languages and six HTML manuals updated. Details: `Doc/RELEASE_NOTES_0.99.70.md`.

---

## LJuno-116 0.99.69 — 30 November 2026

Edit Shortcuts now includes General (52 commands) and Sequencer (123 commands). Open it from the main Tab cycle. Left/Right switches lists; Up/Down selects a row. NVDA current-line reading reports the selected command and its keyboard and MIDI assignments. Direct Keyboard parameter keys announce the current value again on repeated presses. Individual section shortcuts are initially unassigned. Alt+Q opens/closes the sequencer by default. Enter learns keyboard or MIDI; Shift+Enter learns MIDI only. Delete clears keyboard; Shift+Delete clears MIDI. Alt+S searches by keyboard or MIDI without executing the command. Press Ctrl+Shift+F12 before capturing a literal Escape or Tab. Reset key restores the keyboard default; Reset all restores defaults and clears MIDI. OK saves; Cancel discards. Conflicts are context-aware. MIDI Learn supports Note On/Off, CC, Program Change, Pitch Bend and channel/polyphonic aftertouch. MIDI Mode offers Trigger, Increment, Decrement and Release for continuous controls. Trigger/Release cross 64 (8192 for pitch bend); direction modes use absolute values, not relative encoders. Consume MIDI is off by default. Commands operate only while the editor is open in the matching context; playback MIDI can also trigger them, so use a dedicated control channel/track. MIDI does not simulate host transport. Preferences remain local and separate from presets; direct Keyboard keys, native text editing, browser navigation and protected confirmations remain fixed. Explicit section assignments override cyclic section shortcuts; removing the assignment restores the fallback.

Edit Shortcuts comprende General (52 comandi) e Sequencer (123 comandi). Si apre dal ciclo Tab principale. Freccia destra/sinistra cambia lista, su/giù cambia riga. NVDA legge la riga corrente con comando e assegnazioni tastiera e MIDI. Premere nuovamente un tasto diretto Keyboard annuncia il valore corrente. Le scorciatoie dirette delle sezioni sono inizialmente non assegnate. Alt+Q apre/chiude il sequencer per default. Invio acquisisce tastiera o MIDI; Shift+Invio solo MIDI. Canc elimina la tastiera; Shift+Canc elimina MIDI. Alt+S cerca senza eseguire. Ctrl+Shift+F12 prima di Esc o Tab permette di acquisire letteralmente il tasto. Reset key ripristina la tastiera; Reset all ripristina i default e cancella MIDI. OK salva, Cancel annulla. I conflitti dipendono dal contesto. MIDI Learn supporta Note On/Off, CC, Program Change, Pitch Bend e aftertouch di canale/polifonico. MIDI Mode offre Trigger, Increment, Decrement e Release per controlli continui. Trigger/Release attraversano 64 (8192 per Pitch Bend); Increment/Decrement seguono valori assoluti, non encoder relativi. Consume MIDI è inizialmente disattivato. I comandi funzionano solo con interfaccia aperta e contesto corretto; anche il MIDI riprodotto dalla traccia può attivarli, quindi usare un canale/traccia dedicato. Il MIDI non simula il trasporto del DAW. Preferenze locali separate dai preset; tasti diretti Keyboard, editazione nativa, browser e conferme protette restano fissi. Le assegnazioni dirette prevalgono sulle scorciatoie cicliche delle sezioni; cancellandole si ripristina il comportamento ciclico.

See `Doc/RELEASE_NOTES_0.99.69.md`. Historical releases follow.

---

## LJuno-116 0.99.68 — Public release (29 novembre 2026)

Nella Grid principale, Ctrl+Alt+K alterna Standard e Keyboard senza cambiare il parametro selezionato. Ogni sezione ricorda il proprio tema nelle preferenze locali, indipendentemente da preset e progetti; Standard è il default. Entrando in una sezione Keyboard viene aggiunta soltanto la parola “Keyboard” all’annuncio della sezione. In Standard rimane la ricerca incrementale. In Keyboard, 1234567890, QWERTYUIOP, ASDFGHJKL e ZXCVBNM selezionano i 36 parametri visibili di ciascun blocco. Alt+Su/Giù cambia blocco; Su/Giù modifica il valore, Sinistra/Destra lo Step, Pagina Su/Giù esegue una regolazione ampia, Home/End imposta massimo/minimo e Backspace ripristina. Posizioni mancanti e bordi sono silenziosi.

Il ciclo Tab principale è Grid, Value, Edit numerico, Edit Shortcuts; Shift+Tab percorre il ciclo inverso. Apri Edit Shortcuts con Invio o Spazio sul pulsante, senza scorciatoia dedicata. Su/Giù seleziona e annuncia comando e combinazione; Home/End e Pagina Su/Giù navigano nell’elenco. Invio acquisisce una combinazione, Escape annulla l’acquisizione; Delete o Disable selected disabilita il comando. Alt+S ricerca per combinazione senza eseguirla. I conflitti vengono segnalati; Reset selected e Reset all ripristinano i default. OK salva e applica, Cancel annulla. Sono configurabili 35 comandi principali; le indicazioni delle scorciatoie seguono le assegnazioni attive e scompaiono se disabilitate. I tasti diretti Keyboard, la navigazione nativa e i comandi interni di sequencer, Song Editor e browser restano fissi. Le scorciatoie vengono salvate localmente, separate dai preset. Disabilitare un comando può rendere il relativo pulsante non raggiungibile direttamente da tastiera; Edit Shortcuts resta accessibile via Tab. Le combinazioni indicate nella guida sono quelle predefinite.

About, Help in otto lingue e sei manuali HTML aggiornati. DSP, preset e ID VST3 invariati rispetto alla 0.99.67. Dettagli: `Doc/RELEASE_NOTES_0.99.68.md`.

---

## LJuno-116 0.99.67 — Public release (25 novembre 2026)

Release basata su TEST135, con otto nuovi parametri automatizzabili e ID precedenti invariati.

Nella pagina Filter, BP Cutoff (0–1, passo 0.01), subito dopo HP Cutoff, modifica fisicamente LP Cutoff e HP Cutoff insieme in scala logaritmica di frequenza. Imposta prima i due cutoff individuali per definire una finestra spettrale stretta o larga; entrambi si fermano quando uno raggiunge il limite. Modificare un cutoff individualmente ricalibra la macro. Non è un terzo filtro; le due risonanze restano indipendenti.

HP Key Follow è disponibile in Filter ed Env, dopo Key Follow Filter Mode: da −4.20 a +4.20 ottave per ottava, passo 0.01; il default +0.08 conserva il tracking HP precedente. Zero disattiva il tracking, +1 segue l’intonazione di un’ottava per ottava. Il tracking LP rimane indipendente.

Nelle pagine LFO 1 e LFO 2, LFO1 BP L1, LFO1 BP L2, LFO1 BP Noise e LFO2 BP L1, LFO2 BP L2, LFO2 BP Noise seguono le destinazioni HP esistenti. Range da −8 a +8 ottave, passo 0.01, default 0. Il depth comune si somma ai depth LP e HP individuali di ogni sorgente, entro i limiti di modulazione esistenti; non modifica i cutoff memorizzati. Esempio: LP Cutoff 0.50, HP Cutoff 0.25; alza BP Cutoff da circa 0.59 a 0.69 e i due cutoff arrivano a circa 0.65 e 0.41. Automatizza BP Cutoff senza automatizzare contemporaneamente i cutoff dipendenti. I filtri locali in Filter Routing restano invariati.

Il valore predefinito HP Key Follow +0.08 conserva il comportamento precedente; i nuovi depth BP partono da zero. About (Alt+A), guida incorporata in otto lingue e manuali HTML aggiornati. Dettagli: `Doc/RELEASE_NOTES_0.99.67.md` e `Doc/TEST135_LINKED_FILTERS.md`.

---

## LJuno-116 0.99.66 — Public release (21 novembre 2026)

Questa release pubblica la correzione **TEST133 — SID/AY Noise Continuity**,
partendo dalla 0.99.65 (che già include AHDSR Hold e Ctrl+Shift+A).

I tipi di rumore **Biscot SID 6581** (registro LFSR a 23 bit) e
**Amstrad CPC AY** (registro LFSR a 17 bit) conservano ora lo stato del
rispettivo generatore digitale tra una nota e la successiva. Non ripartono
artificialmente dalla stessa sequenza a ogni Note On, Note Off, riutilizzo
voce o retrigger mono/polifonico. Anche la fase frazionaria del clock e
l'ultimo campione sono mantenuti; SID e AY hanno stati indipendenti.
Questo rende più naturali gli attacchi di rumori ad alta frequenza nelle
sequenze rapide, senza cambiare l'algoritmo hardware dei due chip.

**Come provarlo in REAPER:** in **Noise Type**, seleziona prima **Biscot SID
6581**, poi **Amstrad CPC AY**. Aumenta **Noise Pitch** e **Noise Level**,
ripeti brevi note MIDI identiche separate da pause, anche con il sequencer
Noise in Alt+Q. Gli attacchi successivi non devono ricominciare tutti dalla
medesima sequenza digitale. Il carattere periodico naturale dell'AY e gli
eventuali aliasing del clock ad alta frequenza non sono eliminati.

**Compatibilità:** nessun nuovo parametro, nessuna modifica agli ID VST3,
nessun nuovo campo preset. Un'inizializzazione audio completa (`prepare()`)
riporta invece i registri al loro stato iniziale. Radio, Metallic, Digital
Dust e i rumori White/Pink/Brown mantengono il precedente comportamento.
Le modifiche della precedente 0.99.65 (AHDSR Hold e automazione REAPER)
rimangono incluse e invariate.

Aggiornati About (Alt+A), numero di versione, guida incorporata in **otto
lingue**, manuali HTML, metadati di build e artefatto GitHub Actions.
Per ulteriori dettagli: `Doc/RELEASE_NOTES_0.99.66.md` e
`Doc/TEST133_SID_AY_NOISE_CONTINUITY.md`.

---

## LJuno-116 0.99.65 — Public release (16 novembre 2026)

Nuova release basata su **TEST130 + TEST131**. I due inviluppi principali ora
sono **AHDSR**: **Attack → Hold → Decay → Sustain → Release**. I nuovi controlli
**Hold** (ADSR principale, `slider463`) e **ADSR2 Hold** (`slider464`) sono
indipendenti, da **0 a 5 secondi** con passi di **1 ms**, e hanno default **0**
per mantenere il suono dei preset esistenti. Compaiono immediatamente dopo Attack
nelle pagine **Env** e **Filter**, anche nei Parameter Locks. Note Off durante
Hold avvia subito Release; il conteggio è indipendente per ogni voce.

Inoltre **Ctrl+Shift+A** abilita/disabilita l'envelope di automazione REAPER
per il parametro selezionato da Grid, Value o editor numerico, senza cancellare
i punti esistenti. NVDA annuncia **", Auto"** quando l'envelope è attivo.

Aggiornati About (Alt+A), metadati VST3, guida incorporata in **otto lingue**, i
manuali HTML e GitHub Actions. I precedenti ID di automazione restano invariati.
Vedi `Doc/RELEASE_NOTES_0.99.65.md`, `Doc/TEST130_HOST_AUTOMATION.md` e
`Doc/TEST131_AHDSR_HOLD.md`.

---

## TEST131 — AHDSR: Hold fra Attack e Decay (16 novembre 2026)

Aggiunti **Hold** e **ADSR2 Hold** ai due inviluppi del motore sonoro, per tutte
le destinazioni che li usano (ampiezza di Layer 1, Layer 2, Noise e modulazioni
di filtro, pitch e pan). I parametri `slider463` e `slider464` vanno da **0 a 5 s**
con precisione di **1 ms**; default **0** per preservare il suono dei preset.
Sono disponibili in **Alt+L → Env** e **Filter**, dopo i rispettivi Attack,
oltre che in automazione REAPER e Parameter Locks del sequencer. Contatori per
voce, Release immediato al Note Off, pieno sostegno del pitch durante Hold.
Al momento di TEST131 la versione pubblica era 0.99.64. Dettagli e prove in
`Doc/TEST131_AHDSR_HOLD.md`.

## TEST130 — Ctrl+Shift+A: automazioni REAPER (16 novembre 2026)

Nella griglia **Alt+L**, in **Value** e nell'editor numerico del valore,
**Ctrl+Shift+A** attiva/disattiva l'envelope del parametro VST3 selezionato
in REAPER. L'indicatore **", Auto"** appare quando l'envelope è realmente
ACTIVE, non quando la sua corsia è soltanto visibile. Disattivare non elimina
i punti di automazione esistenti. Gli ID dei parametri e i preset restano identici.
Durante il sequencer **Alt+Q**, il browser e i dialoghi modali, il comando
non modifica il parametro della griglia sottostante. **Ctrl+Tab** e
**Ctrl+Shift+Tab** mantengono la navigazione bidirezionale già esistente.
Al momento di TEST130 la versione pubblica era 0.99.64. Vedi `Doc/TEST130_HOST_AUTOMATION.md`.

## Version 0.99.58 — TEST123: Input Polyphony indipendente per Layer 1 e Layer 2 (9 novembre 2026)

In **Alt+L → Sequencer** i parametri **Input Polyphony L1** e **Input Polyphony L2** permettono di scegliere **Mono** o **Poly** separatamente per i due layer melodici. Il sequencer Noise resta monofonico. La scelta persiste cambiando traccia o pattern. L'automazione preesistente `slider364` resta associata a Layer 1; il nuovo parametro per Layer 2 usa `slider452`. I preset precedenti conservano la configurazione iniziale grazie alla migrazione del valore condiviso. Aggiornati About, guida incorporata in otto lingue, manuali HTML, note di rilascio, versione CMake e GitHub Actions. Vedi `Doc/RELEASE_NOTES_0.99.58.md` e `Doc/TEST123_INDEPENDENT_SEQUENCER_POLYPHONY.md`.

## Version 0.99.57 — Pubblicazione TEST122 (9 novembre 2026)

Versione pubblicabile del sorgente **TEST122**, con i quattro nuovi riverberi FDN, il reset deterministico degli LFO Free al Play della DAW e la ricerca incrementale dei parametri. Aggiornati About, guida incorporata in otto lingue, metadati CMake, GitHub Actions e controlli di versione. Nessun cambiamento DSP aggiuntivo durante la preparazione della release. Vedi `Doc/RELEASE_NOTES_0.99.57.md`.

## Version 0.99.56 — TEST122: quattro reverberi di LSampler-24 (7 novembre 2026)

Nella pagina **FX, Reverb Type** sono disponibili anche **Studio Room**, **Concert Hall**, **Plate** e **Cathedral** (valori 3–6), derivati dagli algoritmi FDN di LSampler-24 TEST178. **Reverb 1** e **Reverb 2** rimangono esattamente dove erano, con lo stesso codice DSP e gli stessi preset. Le nuove modalità riutilizzano Predelay, XOver / Open Sky, Bass / Warmth, Decay, Width, Early Reflections e i tre **Reverb Send** per Layer 1, Layer 2 e Noise. Sei nuovi parametri automatizzabili (`slider446`–`slider451`) compaiono **solo** con i nuovi reverberi: Room Size, FDN Damping, Tail Tone, Gain, Gate Threshold e Gate Decay. Il gate è disattivato di default (-80 dB). La rete alloca tutto in preparazione audio ed evita calcoli quando è inattiva. Compatibilità con progetti e preset esistenti. Vedi `Doc/TEST122_SAMPLER_FDN_REVERBS.md`.

## Version 0.99.56 — TEST121: LFO Free ripetibili al Play della DAW (5 novembre 2026)

LFO 1 e LFO 2 in modalità **Free** ripartono dalla Phase impostata a ogni nuovo Play di REAPER o di altre DAW che comunicano il trasporto VST3. La ripartenza comprende gli stati degli LFO polifonici, Sample & Hold, Smooth, Delay e One Shot, con sequenza pseudo-casuale indipendente e ripetibile. Gli LFO **Triggered** e il resto del sintetizzatore sono invariati; Free non è agganciato continuamente alla griglia o al BPM. La rilevazione avviene anche in deep idle; non servono nuove azioni o parametri. Vedi `Doc/TEST121_FREE_LFO_HOST_PLAY.md`.

## Version 0.99.56 — TEST120: ricerca incrementale (4 novembre 2026)

La **Grid principale (Alt+L)** e il selettore **Parameter Locks (Alt+Q, pagina Parameters, Invio)** usano ora la ricerca incrementale di LReaParams/LSampler-24 TEST165: più lettere consecutive, priorità ai prefissi dei nomi, corrispondenze anche all'inizio delle parole interne, ritorno circolare e ricerca inversa con **Shift+lettere/numeri** (Shift+1 cerca 1, non `!`). Pausa di 1 secondo o frecce avviano una nuova ricerca. About e guida nelle otto lingue aggiornati alla versione 0.99.56. Nessun cambio a DSP, MIDI, parameter ID o formato preset. Vedi `Doc/RELEASE_NOTES_0.99.56.md`.

## TEST118 — Esc cancels MIDI Step Entry

**Ctrl+K** starts the session. MIDI notes and computer Space write Note/Velocity
or Pause, including overwriting existing steps. **Escape** restores the exact
previous step values from before Ctrl+K and announces `MIDI Step Entry Cancelled`;
Alt+Q remains open. **Ctrl+K again** or completing End Step **confirms** the
session. A confirmed session is one Undo operation. During recording, Ctrl+M
controls only the announcements caused by incoming MIDI notes; computer keyboard
navigation always speaks. Outside recording, Escape behaves as before.

## TEST117 — MIDI Step Entry: annunci e tastiera accessibile

Ctrl+K annuncia sempre lo step iniziale. Ctrl+M comanda soltanto gli annunci automatici degli avanzamenti MIDI; Q–I, A–K, Tab, Shift+Tab e la pausa con Spazio parlano anche con Ctrl+M Off. Le notifiche MIDI sono differite leggermente per NVDA. Nessuna modifica al motore audio.

## TEST116 — Aggiornamento artefatto GitHub Actions

Consulta `Doc/TEST116_GITHUB_ACTIONS_REPACKAGE.md` per l’estrazione nel repository e il nuovo identificativo della build. Il comportamento sonoro rimane quello della versione precedente.

## TEST115 — Preview also works with Direct Note Source; silent Space

With Alt+P set to Preview, Space starts/stops all three sequencer lanes, even when Layer 1, Layer 2 and Noise Note Source are Direct (or LArp). This is a **temporary audition-only routing**: after playback stops, the Note Source values and normal live MIDI behavior stay unchanged. Changing Note Source during preview does not stop the preview. The preview clock continues through rests. Starting/stopping with Space is silent; Alt+P and Alt+M still announce their modes. No changes to pattern data, Song, presets or VST3 IDs.

## TEST112 — Fix GitHub Actions (Windows UTF-8)

Corretto il blocco della TEST111 nei controlli preliminari: `test111_altq_parameter_focus.py` legge ora `PluginEditor.cpp`, `PluginEditor.h` e il workflow usando esplicitamente UTF-8, senza dipendere dalla codifica Windows cp1252. Aggiunto un test di regressione. Nessuna modifica ai sorgenti C++, al DSP, alla UI Alt+Q, alle memorie degli step o ai preset. Vedi `Doc/TEST112_WINDOWS_PYTHON_UTF8.md`.

## TEST111 — Alt+Q: parametri e pagine separati

In Alt+Q le **pagine degli step** sono **1 Note, 2 Length, 3 Velocity, 4 Repeat, 5 Shift, 6 Parameters**. I tasti **7 Launch Step, 8 Layer 1 Note Source, 9 Layer 2 Note Source e 0 Noise Note Source** selezionano invece un **parametro**, senza cambiare la pagina degli step corrente. Su/Giù modifica il parametro; per i Note Source Sinistra/Destra funziona come prima. Backspace ripristina Launch Step a 1 e Note Source a Direct. Premendo un tasto step (Q–I o A–K) o Tab si torna alla pagina Note/Length/Velocity/Repeat/Shift/Parameters precedentemente selezionata. I messaggi per 7–0 non dicono più “Page”. Nessuna modifica al DSP, ai preset, ai 64 pattern o al Song Editor.

## TEST110 — Memoria individuale Note + Length in Alt+Q (1 novembre 2026)

Nella **pagina 1 Note**, **Invio** ora alterna **Pause ↔ ultima nota del medesimo step**. Esempio: **72 → Pause → 72**, indipendentemente per ciascuno degli step selezionati, nei 64 pattern delle tre tracce. Uno step mai programmato parte in Pause e il suo primo Invio inserisce **C4 (60)**. Le frecce che modificano una nota attiva aggiornano anche la memoria del relativo step. **La pagina 2 Length continua a ricordare il proprio valore:** ad esempio **37 → 101 → 37**, indipendentemente dalla nota, anche quando questa è in pausa. Copia/taglia/incolla di step e pattern, Undo/Redo e salvataggi conservano entrambi i valori.

**Compatibilità:** il sequencer passa da **LSQ2 v6 a v7**, ma legge ancora v1–v6. Nei vecchi progetti una nota attiva diventa il valore ricordato; una pausa priva di memoria inizializza il ricordo a C4. I pattern esistenti, i 64 slot per traccia, Song, i Parameter Locks, gli ID VST3 e il motore audio non cambiano. Il reset completo di uno step o pattern ricomincia da Pause con memoria C4 / Length 50.

## TEST109 — Pattern vuoti: tutti gli step inizialmente in pausa (1 novembre 2026)

I nuovi pattern di **Layer 1, Layer 2 e Noise** ora partono con **tutti i 128 step in Pause (nota 0)**, non con 16 o 128 note C4 già attive. Vale anche quando si estende End Step da 16 a 128 o si seleziona un nuovo pattern fra P1 e P64. **Alt+R** (reset del pattern), **Alt+Shift+R** (reset delle tre tracce) e **Backspace** sugli step reimpostano la nota su Pause senza cancellare i Parameter Locks con Backspace. **Invio nella pagina Note** resta invariato: Pause → C4 (60) → Pause. I preset e progetti già salvati conservano tutte le note programmate, anche C4; nessun cambio a LSQ2 v6, Song, ID VST3 o DSP.

## TEST108 — Annuncio breve del pattern in Alt+Q (1 novembre 2026)

Con **Ctrl+Freccia su/giù** nell'editor step di **Alt+Q**, il numero del pattern viene annunciato come nella griglia principale: **"Layer 1, Pattern 5"**, **"Layer 2, Pattern 5"** oppure **"Noise, Pattern 5"**. Non viene più letto "Pattern 5 of 64, Layer 1". La selezione P1–P64, gli step, Song, DSP, preset e ID VST3 rimangono invariati. Al limite P1/P64 il comando rimane silenzioso.

## TEST107 — 64 pattern per traccia (31 ottobre 2026)

Il sequencer di LJuno-116 ora dispone di **64 pattern per Layer 1, 64 per Layer 2 e 64 per Noise: 192 pattern indipendenti**. Ogni pattern mantiene il limite di 128 step. I tre selettori VST3 già presenti (`slider443`, `slider444`, `slider445`) conservano i propri ID, ma l'intervallo passa da 1–16 a **1–64**. In Alt+Q premi **Ctrl+Freccia su/giù** per cambiare il pattern della traccia corrente, con limite silenzioso P1/P64. Nel Song Editor (Alt+S) ogni colonna può richiamare da P1 a P64; **Ctrl+Freccia su/giù** cambia il pattern della riga, **Alt+I** inserisce una riga, **Ctrl+C/X/V** lavora sulle righe selezionate.

**Compatibilità:** i 48 slot preesistenti (P1–P16 delle tre tracce) mantengono gli indici fisici originali. LSQ2 v6 salva 192 slot; il lettore riconosce v1–v3 (16 slot), v4–v5 (48 slot), e v6 (192 slot). I nuovi slot P17–P64 si inizializzano con i valori di default quando si caricano stati precedenti. Il formato Song LJS1 v1 rimane invariato perché il suo pattern a 1 byte contiene già 0–63. Parametri/lock, clipboard degli step e dei pattern, Undo/Redo, Length 101 e note source non cambiano. **Attenzione:** le automazioni host dei tre selettori di pattern possono richiedere verifica perché cambia la conversione tra valore normalizzato e numero del pattern, anche se gli ID rimangono stabili.

## TEST106F — Alt+Q page 2: Enter toggles Length 101 with per-step recall (0.99.55)

In Alt+Q, press **2** (Length) and then **Enter** to switch between legato Length 101 and the actual previous length of each step. For example, **37 → 101 → 37** or **80 → 101 → 80**. Each selected step keeps its own length; selected groups toggle independently. Editing a normal length updates that step's remembered value. The memory is kept by step/pattern copying, Undo/Redo and preset/REAPER-project saves. Serialized sequencer format 5 reads formats 1–4. For an old preset with an already active 101 and no saved previous length, the first return uses 50. Page 1 (Note) and page 3 (Velocity) are unchanged. The continuous Length 101 playback introduced in TEST106E is preserved.

## TEST106E — Legato 101 continuo tra step e nel loop (0.99.55)

Il sequencer Alt+Q ora mantiene l'inviluppo della voce mono fra note diverse quando lo step precedente usa Length 101, anche se il normale Mono Note Mode è impostato su Retrigger. Su note uguali, non viene emesso un nuovo Note On e il gate resta continuo. Gli step consecutivi con 101 possono proseguire senza limite e oltre il confine 16 → 1 in riproduzione ciclica; il successivo step di lunghezza normale determina il rilascio del gate. Pausa e Stop rilasciano. Il normale suono delle note non legate, Pattern/Song, browser e Help/About restano invariati. La memoria Invio per Length (pagina 2) è stata aggiunta separatamente nella TEST106F; il comportamento Invio della pagina Note rimane invece quello della TEST106E, senza importare la TEST107.

## Version 0.99.55 — 27 October 2026 (TEST106D)

The built-in eight-language Help and accessible About have been brought up to date with the TEST106C source. About (Alt+A) and the VST3 version metadata now report **0.99.55** and **27 October 2026**. The Help documents 16 patterns per track (48 total), the independent three-track Song Editor, selection and clipboard shortcuts, Delete deselection, and preset browser recall of the **last confirmed load only**. The previous 0.99.54 release notes remain available as historical documentation. This is a documentation/version update: DSP, parameters, sequencer operation and preset formats have not been changed.

In About, use **Ctrl+A** then **Ctrl+C** while the read-only text has focus to copy the release information. **Alt+H** opens the language selector for Help. This TEST106C-derived build still uses Pause ↔ C4 (60) on Enter in the Note page; it does not include TEST107's value-memory patch.

See `Doc/RELEASE_NOTES_0.99.55.md`.

## TEST106C — Preset browser: ultima selezione caricata permanente

Questa variante deriva dalla **TEST106 fornita** (non include la TEST107 su Note/Length). Alt+B riparte dalla cartella e dalla riga dell'ultimo preset **effettivamente caricato e confermato**, anche nella stessa istanza e dopo mesi di inattività. Scorrere, ascoltare un'anteprima o uscire senza Invio non cambia questa posizione; nemmeno il salvataggio di un preset la modifica. La memoria è permanente e distinta dai progetti REAPER e da LB-303. Rinomina e cancellazione aggiornano o invalidano il percorso. Se non esiste alcun preset precedentemente confermato e valido, il browser parte dall'inizio della libreria. Nessun preset viene caricato automaticamente all'avvio del VST.

Nessuna modifica al motore audio, all'editor degli step o alla disposizione dei parametri.

# TEST106 — Delete deseleziona tutti gli step
In Alt+Q, nella vista Steps, **Delete** deseleziona tutti gli step (anche selezioni non consecutive), non cancella note né valori e annuncia "All steps deselected" via NVDA. Il focus rimane sullo step corrente. Nel Song Editor Delete continua a rimuovere righe, mentre nel Parameter Lock picker rimangono le sue scorciatoie. Nella pagina Parameters, quando non esiste alcuna selezione di step, Delete conserva l'eliminazione del lock corrente.

**TEST105:** Correzione selezione step nell’editor Alt+Q: Invio sulla pagina Note commuta tutte le note esplicitamente selezionate fra pausa e C4, ogni nota in modo indipendente. Su/Giù e Pagina Su/Giù modificano i valori degli step selezionati in modo relativo, conservando le differenze originali; le pause restano pause durante la trasposizione di gruppo. Backspace reimposta gli step selezionati senza cancellare Parameter Locks; pagina 7 Parameters resta individuale. Ogni modifica collettiva è annullabile in un colpo.

**TEST104:** Nel Song Editor (Alt+Q, Alt+S) soltanto **Shift+Spazio** attiva o disattiva la selezione puntuale; Ctrl+Spazio non è più assegnato alla selezione. Quando una sola riga è esplicitamente selezionata, NVDA annuncia `Selected Pn, x of y` anche tornando su di essa con le normali frecce e Tab riferisce `1 selected`. La selezione singola resta memorizzata mentre si naviga, fino a deselezione o alle operazioni già previste. Spazio non modificato continua a gestire l'anteprima se Alt+P lo abilita. Invariati audio, Song, 48 pattern, preset e routing.

**TEST103:** Dentro Alt+Q → Alt+S (Song), **Shift+Spazio** seleziona o deseleziona esplicitamente anche un solo elemento della colonna corrente. **Ctrl+Spazio** non è più un'alternativa; copia, taglio e Delete rispettano la selezione esplicita di un solo elemento anche dopo aver spostato il cursore. Se nessuno è selezionato, il comando agisce sull'elemento focalizzato. NVDA annuncia l'azione `Selected P...` o `Deselected P...`; Spazio da solo conserva il controllo dell'anteprima secondo Alt+P. Nessuna modifica audio o preset.

**TEST102:** Accessible three-column Song Editor inside Alt+Q / Alt+S, independent Layer 1, Layer 2 and Noise playheads, Alt+M Pattern/Song selection, Ctrl+Up/Down pattern switching, discontinuous Song copy/cut/paste, independent Loop and preset persistence. See `Doc/TEST102_THREE_TRACK_SONG_EDITOR.md`.

**TEST101:** In Alt+Q Ctrl+C/X/V operates on selected steps, Ctrl+Shift+C/X/V on the current pattern only (with Windows clipboard); see `Doc/TEST101_CLIPBOARD_SHORTCUTS.md`.

# LJuno-116

## TEST96 — Sequencer keyboard navigation (after TEST95)

In the Alt+Q step editor, **Tab / Shift+Tab** move through 16-step blocks only within the selected sequence's active **Start Step / End Step** limits (Z/X and C/V). At the first/last active block the keys are silent. For example, Start 1 / End 32 exposes just the 1–16 and 17–32 blocks; Start 17 / End 32 exposes only 17–32. On a changed sequence or a reduced active range, the editor moves the cursor to the nearest valid step. Step keys outside the active range are silent and cannot modify inactive steps. Hidden step data are preserved.

In **Page 1 — Note**, **Enter** toggles the current step between **Pause (0)** and **C4 (60)** and announces the result. In **Page 7 — Parameters**, Enter still opens the Parameter Lock picker; other pages are unchanged. This patch changes no DSP or parameter IDs.


## Release 0.99.54 — 14 October 2026

This source release updates the built-in Help in eight languages and the About/version metadata.
Since the publicly announced 0.99.53 release, LJuno-116 adds:

- **Degrade**: four host-automatable FX parameters (Amount 0–100%, Bits 1–16, Hold 1–64 samples, Jitter 0–100%). At Amount 0 the module bypasses processing. The direct stereo input is excluded.
- **Sequencer step editor button**: accessible on every parameter page, placed immediately after the Value control; activate it with the keyboard or **Alt+Q**.
- **Sequencer Parameters picker**: **Alt+Enter** toggles the selected step Parameter Lock in place; Enter adds and returns to the step.

**Previously available but omitted from the 0.99.53 email**: Delay 2 (dual-tape stereo delay) and Reverb 2 (Open Courtyard eight-line FDN reverb). Both retain the original engine choices for old presets and use contextual FX parameters.

**Grid rows**: Alt+comma decreases and Alt+period increases rows per column (default eight); the setting persists between sessions.

For public GitHub release text, see `Doc/RELEASE_NOTES_0.99.54.md`.


LJuno-116 is an accessible polyphonic synthesizer being migrated from JSFX to a
cross-platform JUCE VST3 plug-in.

The project is in an early migration stage. The original JSFX remains the sound
reference; the C++ plug-in must not be considered sonically complete until the
DSP comparison tests pass.

The current C++ engine includes both oscillators, oscillator interaction and
wave-mod controls, continuous oscillator morph, both five-step SuperWave
generators, the vowel formant bank, ADSR1/ADSR2 routing, pitch and filter
envelopes, resonant 12/24 dB low-pass and high-pass filters, key and velocity
filtering, independent pre-main LP/HP filters for Layer 1, Layer 2 and Noise, including independent 12/24 dB local LP slopes,
tracking, two tempo-aware LFOs, noise, pan routing, portamento, drift, and pitch
bend. Mono trigger/legato operation, mono portamento modes, unison, and keyboard
split routing are also active. The dry stereo input path, JSFX chorus, tape
delay, six-band EQ, compressor, sidechain routing, glue stage and eight-line
RC reverb are active as well. The integrated LArp and final sonic parity work
still require migration.

The Osc page places Noise Type and Noise Pitch directly after Noise Level.
Classic Color is the original white/pink/brown Noise Color path and remains the
default; the classic white, pink and brown modes intentionally have no pitch.
Radio Static, Radio Tuning and Radio Crackle provide disturbed-radio textures.
The Biscot SID 6581, Amstrad CPC AY, 8-Bit Metallic and Digital Dust modes use a
per-voice clock that follows oscillator pitch and portamento. Noise Pitch sets
the base tuning, while LFO1 Noise Pitch and LFO2 Noise Pitch independently
modulate it from their respective pages. Noise Color is a centred 0..1 control:
0.5 preserves each generator's native character, with darker and brighter
settings available for every type. Noise Stereo runs from mono at its default
zero to independently generated stereo at one.

The Arp 2 page ports Biscot1's SID-style internal frequency arpeggiator. Layer 1
and Layer 2 have independent patterns, rates, octave ranges, glide, volume and
PWM movement; LP, HP and stereo movement are shared. Its glide acts directly on
the generated pitch and is independent of the synth portamento. The latched
phrase and step sequence remain stable throughout envelope release. The two
LFOs also provide independent Upper Squash and Lower Squash controls. LSH-2's
Free mode is exposed as Free Played Order, and each layer can disable Pitch
Movement while its level/PWM and shared filter/stereo movements keep running.
The final routing/performance page order places Global immediately after SuperWave L2, followed by Arp, Arp Modulation, Arp 2 and Sequencer.

The audio engine enters a deep-idle path after voices, stereo input and effect
tails have become silent. In that state an empty block avoids parameter, LFO,
voice and effect processing, and wakes immediately for MIDI, audio input or a
parameter change. Mono unison follows the JSFX topology: its clones receive
independent random phase offsets on every true retrigger, and Voice Pan
Alternate spreads the clones without panning the complete mono voice left.

The original REAPER RPL library is embedded in the plug-in. On first preset
use, its 67 patches are converted to readable `.Ljuno` text files under
`Documents/LJuno-116/Factory`. User presets are stored in
`Documents/LJuno-116`; folders created there become browser categories
automatically. The custom extension identifies this synth's presets; their
contents remain plain text, and the browser never speaks the extension.

## Licence

LJuno-116 is free software licensed under `AGPL-3.0-or-later`. JUCE is consumed
under its AGPLv3 option. See `LICENSE.md`.

## Configure and build on Windows

```powershell
powershell -ExecutionPolicy Bypass -File Tools/build-windows.ps1
```

The script locates Visual Studio Build Tools and opens its C++ build
environment automatically. The first configure downloads the pinned JUCE
source dependency.

The generated plug-in is written to:

`build/nmake-release/LJuno116_artefacts/Release/VST3/LJuno-116.vst3`

## Accessible keyboard controls

The visual editor is styled as a Commodore 64 power-on screen. It uses VIC-II
power-on colours 6 (dark-blue background) and 14 (light-blue border, text and
reverse-video selection), square character-cell controls, monospaced type and a
40 by 25 visual grid. A blinking character-sized block cursor can be moved with
the mouse. It is purely decorative and is excluded from the accessibility tree.

- Opening the plug-in transfers keyboard focus to the parameter-page selector,
  because REAPER otherwise provides no reliable keyboard route into the editor.
  The transfer waits until both the host peer and native accessibility provider
  are ready, then creates a real component-focus event so the initial selection
  is immediately visible to screen readers without requiring Tab then Shift+Tab.
  The unnamed editor root is ignored by accessibility clients because REAPER
  already announces the plug-in window title; this avoids repeating the title
  before the page selector is announced.
- `Alt+P`: toggle the destination of Space between **DAW** (default; REAPER
  transport) and **Sequencer preview**. NVDA announces the current choice.
  In Preview mode, Space starts/stops all LJuno sequencer lanes whose Global
  Note Source is Sequencer. This works from the parameter pages, the Alt+Q
  step editor, its parameter picker, and the preset browser. Closing Alt+Q
  does not stop the preview, so synthesis parameters can be edited while
  playing; closing the plug-in window stops the preview. Switching back to
  DAW also stops any playing preview. This preference belongs only to the
  current editor instance; it is not saved with presets or projects.
  **TEST99:** while Sequencer Preview is playing, MIDI Note On changes only
  the pitch transposition of Layer 1, Layer 2 and Noise, without restarting
  their patterns or stopping Noise. Note Off leaves the preview playing at the
  last selected pitch. The same rule applies to mono and Poly sequencer input.
  Outside preview, the existing MIDI Input Modes still operate normally.
- `Alt+Shift+P` / `Alt+N`: previous or next parameter page.
  At the first or last page the corresponding shortcut is silent. When focus
  is on the page selector, the arrow keys change only its selected page;
  `Alt+L` remains the direct command for entering the parameter list.
- `Alt+Shift+letter`: open the page beginning with that letter and focus its
  parameter list. Repeating the shortcut cycles through matching pages, such as
  Env/EQ, LFO 1/LFO 2, Filter/FX, SuperWave L1/L2 and all three Arp pages.
- `Alt+D`: focus the parameter-page selector. Its accessible description also
  exposes the shortcut.
- `Alt++` / `Alt+-`: load the next or previous preset. The order is
  deterministic across every valid preset in the library and wraps at its ends.
- `Alt+B`: open the internal preset browser. Enter opens a category or confirms
  a preset; Backspace returns to the parent category but never above LJuno-116.
  Up/Down moves one entry, Page Up/Page Down moves ten, and Home/End selects the
  first or last entry. Letters and digits jump to the next preset beginning
  with that character and cycle through further matches; the displayed row
  number is not part of the search name. F2 renames a user preset or folder.
  The Applications key or Shift+F10 opens `Preset actions`, with `New folder`
  and `Rename`. Delete opens a Yes/No confirmation for user presets. Selecting
  a preset previews it immediately, and Enter confirms the current preview.
  If the sequencer preview is playing, changing a preset lets its selected
  patterns be heard; if stopped, browsing does not auto-start playback.
  `Alt+P` and Space have the same transport meaning here as in the grids.
  `Alt+C`, Escape, the Close button, or closing the editor cancel the preview
  and restore the complete sound from before the browser was opened.
- `Factory` is read-only. Nothing in `Documents/LJuno-116/Factory` can be
  overwritten, renamed or deleted, and new folders cannot be created there.
- `Alt+S`: open Save preset. Save uses the last writable folder visited in the
  preset browser. If no writable folder is remembered, it uses the
  `Documents/LJuno-116` root. Loading a Factory preset never makes Factory the
  save destination. If the target name already exists, an accessible Yes/No
  overwrite confirmation opens with No selected by default.
- The preset browser remembers its last folder, selected entry and last writable
  user folder. Reopening it returns to that position when possible.
- `Alt+L`, `Alt+V`, `Alt+E`: focus the parameter list, focus its value,
  or type a value. The value control exposes `Alt+V` in its accessible
  description.
- Parameter names shown by the VST3 and spoken in each page come from the
  user-facing label in the second quoted argument of the Lua binding. Stable
  slider IDs and original JSFX names remain available internally for preset
  compatibility.
- `Alt+R`: reset the selected parameter to its value in the Lua Init patch.
- `Alt+I`: initialize every synth and LArp parameter using the accessible Lua
  Init patch. The graphical Initialize synth button performs the same action.
- `Alt+Up` / `Alt+Down`: change the selected parameter from anywhere in
  the editor. `Alt+Page Up` / `Alt+Page Down` applies 40 steps, and
  `Alt+Home` / `Alt+End` selects its maximum or minimum.
- On the value control, the same value commands work without `Alt`.
  Home selects the maximum and End selects the minimum. Left and Right
  change the step width through 1, 5, 10, 15, and 20.
- In the parameter list, Up and Down move within an eight-item column;
  Left and Right move between columns. Page Up and Page Down move five
  parameters. Home and End select the first or last parameter in the current
  column, while `Ctrl+Home` and `Ctrl+End` select the first or last parameter
  on the current page.
- In the parameter list, typing a letter or number selects the next parameter
  on the current page whose name begins with that character. Repeating the same
  key cycles through matches and wraps to the beginning.

## Regenerating the parameter catalogue

After changing JSFX slider declarations, run:

```powershell
python Tools/generate_parameters.py
```

Parameter IDs are based on the original JSFX slider numbers and must remain
stable after release so that host automation and saved sessions keep working.


## Dual delay and reverb engines

The VST3 now exposes three-state engine selectors for the shared effects:

- **Delay Type**: Off, Delay 1 (the existing LJuno delay), Delay 2 (the LWS-7 compact dual-tape delay).
- **Reverb Type**: Off, Reverb 1 (the existing LJuno reverb), Reverb 2 (the LWS-7 Open Courtyard 8-line FDN reverb).

Values 0 and 1 keep their previous meanings, so existing presets that used Off/On continue to select Off/Delay 1 and Off/Reverb 1. On the FX page the delay controls are contextual: Off shows only Delay Type; Delay 1 shows the original Time, Sync, Feedback, Tone, Mode, Mix and LFO controls; Delay 2 hides those Delay-1-only controls and exposes its own Tape Glide, Tape 1/2 Speed, Tape 1/2 Feedback, Tape 1/2 Filter, Stereo Spread and Tape Drive controls. Delay Mix remains the shared dry/wet control and is labelled for the selected engine. Delay 2 Tape 1/2 Feedback use the same 0..2 linear law as the original delay: normal settings decay smoothly, while the upper range can reach unity feedback and sustain a loop. Reverb 2 contextually reuses the existing reverb sound controls: Predelay becomes Distance, XOver becomes Open Sky, Bass Multiplier becomes Warmth, Decay becomes RT60, Damping becomes Tail Tone, Early Level becomes Early Reflections, the magnitude of Early Pan becomes Tail Motion, and Early Ratio becomes Body Volume. Width and Wet remain Width and Mix.


## Degrade (VST3 FX page)

LJuno-116 exposes four independent, host-automatable parameters copied from
LSampler-24's Degrade algorithm: **Degrade Amount** (0–100%, default 0),
**Degrade Bits** (1–16 bits, default 8), **Degrade Hold** (1–64 samples,
default 4) and **Degrade Jitter** (0–100%, default 0). Amount blends in the
low-bit-rate, sample-held signal; Bits and Hold scale progressively with Amount,
and Jitter varies the hold duration without randomising pitch.

The module runs after the synth/FX mix as an FX insert on the four internal
stereo stems (Layer 1, Layer 2, Noise and wet FX), before the linked glue and
limiter. This preserves the existing master/aux routing. Direct stereo input is
not degraded, matching its existing finaliser bypass. Amount 0 entirely skips
the module and preserves the prior synth sound/CPU path. Existing patches omit
these new parameter IDs and therefore load Amount 0.

The user-facing sources in this archive intentionally retain their existing
VST3 generated catalogues. When the original JSFX/Lua reference sources are
available again, `Tools/generate_parameters.py` also knows about IDs 420–423
and preserves the four rows of the FX page.

### TEST90 – Global pre-Chorus FX distortion

The FX page starts with **FX Distortion Type**, **FX Distortion Amount (0–100)**
and **FX Harmonics Even Odd (-100 to +100)**. Twelve distortion characters
plus Off are available, from Warm Tube and Tape to Wave Fold and Broken Radio.
The sound is shaped **before Chorus, Delay and Reverb sends**, while the three
OSC saturators and existing aux/stem routing remain intact. Type Off or Amount
zero preserves the previous audio path. The bipolar balance says Even, Both or
Odd to screen readers. See `Doc/TEST90_FX_DISTORTION_PRE_CHORUS.md`.



## TEST91 — Independent keyboard scaling

See `Doc/TEST91_KEYBOARD_SCALE.md` for the three new OSC Keyboard Scale sliders (L1/L2/Noise), defaults 100 and C4 anchor at zero.


## TEST92 — Triangle Classic Tine

The existing `Metal L1`/`Metal L2` sliders now add a dedicated progressive wavefold and tuned overtone shimmer on Triangle Classic instead of applying the Sine Metallizer to this waveform. `Metal 0` is transparent; the Sine Metallizer and Triangle Sharktooth/`Shark Harm` remain as before. The same triangle treatment is available inside Morph and SuperWave steps. No new parameter IDs, and no change to the FX/chorus routing. Older Triangle Classic presets with nonzero Metal will intentionally have a changed character; see `Doc/TEST92_TRIANGLE_TINE.md`.

## TEST95 — LFO BPM Sync (LJuno-116)

LFO 1 and LFO 2 now each have an independent **BPM Sync** Off/On parameter next to Frequency. Defaults **On** to preserve LJuno's original always-tempo-scaled LFO behavior. Off uses an absolute frequency in Hz. See `Doc/TEST95_LFO_BPM_SYNC.md`.


### TEST97 — 16 pattern indipendenti per traccia

LJuno offre 16 pattern per ciascuna delle tre tracce Layer 1, Layer 2 e Noise:
48 pattern totali, fino a 128 step ognuno. Nella pagina **Sequencer** i tre
selettori VST3 automatizzabili sono **Pattern Layer 1**, **Pattern Layer 2**
e **Pattern Noise**. Il cambio di un pattern non cambia gli altri.

Nell'editor step (**Alt+Q**), **Home/End** cambiano traccia, mentre
**Ctrl+Freccia su/giù** cambiano avanti/indietro il pattern della traccia
selezionata (1–16, limite silenzioso). **Z/X/C/V** e **Tab** seguono
Start/End del pattern attivo. Tutti gli step, i Parameter Locks, le
configurazioni e i pattern selezionati vengono memorizzati nei preset
LJuno e nei progetti REAPER. Le tre sequenze originarie restano
rispettivamente nel Pattern 1 di Layer 1/Layer 2/Noise quando si carica
uno stato della TEST96.

**Nota:** non sono state introdotte nuove sorgenti sonore: 48 pattern sono
memoria per tre tracce che suonano in parallelo, non 48 tracce audio.


### TEST100 — Ctrl+A selects the focused 16-step sequencer page

With Alt+Q open, **Ctrl+A** selects the 16 steps mapped to Q..I/A..K on
the currently focused Tab page, not all 128 steps of the pattern. Previous
step selections are cleared. Steps outside the current pattern's active
Start/End range are never selected. NVDA announces the selected range and
count. The previous step editing, pattern clipboard, 48 patterns, MIDI
preview and Alt+P behaviour are unchanged.


### TEST106C - Browser: ricorda soltanto un caricamento confermato
- Il browser riapre sull'ultimo preset effettivamente caricato con Invio o comandi di caricamento.
- Navigazione/anteprima non confermate non spostano la memoria, neppure nella stessa istanza.
- Salva preset è distinto da carica preset; l'operazione di salvataggio non aggiorna la posizione ricordata.
- La memoria rimane persistente tra progetti, istanze e riavvii.
- I vecchi campi di navigazione non confermata sono ignorati e ripuliti.


## TEST113 — MIDI Step Entry (monophonic)

Inside Alt+Q, Ctrl+K starts or stops MIDI Step Entry on the selected pattern and
step. Each incoming MIDI Note On writes pitch and Velocity, overwriting only those
fields, then advances to the next active step; MIDI Note Off is ignored. Space
writes a Pause without starting the host transport. The Q–I and A–K step keys
can jump freely within the selected 16-step block, including back to previously
recorded steps for correction. Tab moves to the next active block.

Ctrl+M is available **only** while recording: it enables or disables short
`Step N` announcements. The initial state is off, with no automatic speech even
at End Step; when enabled, the last entry announces `End of Pattern`. Ctrl+K
can exit early without changing the normal Alt+Q step page. Only MIDI notes
from the first key depressed in a chord are stored, until all keys are released.
Length, Repeat, Shift, locks, and effect sends are preserved. No sequencer
state format or VST parameter IDs are changed. Note input requires REAPER to
route MIDI from the hardware keyboard into this plugin instance.

**Format note:** The current LJuno step format uses note 0 for Pause; physical
MIDI note 0 is therefore stored as note 1 in this monophonic entry mode.


## TEST114 — Accessible MIDI Step Entry and automatic Pattern/Song preview

Ctrl+K inside Alt+Q announces `MIDI Step Entry On. Step N`. Pressing Ctrl+K again
announces `MIDI Step Entry Off`. Ctrl+M is Off at the start of each session;
recording notes/pauses or jumping to another step is silent until Ctrl+M is On.
Ctrl+M On announces every destination `Step N`, including after each MIDI input;
its On/Off changes are announced. Finishing the last step always announces
`End of Pattern. MIDI Step Entry Off`, even with Ctrl+M Off.

Entering Steps selects Pattern preview, entering Song via Alt+S selects Song
preview, and returning via Alt+S selects Pattern preview. Alt+M still overrides
the automatic choice while remaining in the same context. No step, voice,
parameter, preset format, or audio DSP change.

## TEST119 – Alt+Q track BPM Division shortcut

Inside Alt+Q Steps, Ctrl+Page Up/Down changes the current track’s existing BPM Division in 0.0625 increments. NVDA announces the track and value. Available for the two LB-303 basslines or the three LJuno layers; also works during Ctrl+K MIDI Step Entry. REAPER’s master tempo remains unchanged.


### LJuno-116 0.99.59 — Polyrhythmic LFOs (TEST124)

Both LFOs include optional **Phase Drift** (Amount, Cycle 1–32) and **Lace** (Source, Rate, Mix) for deterministic multi-cycle modulation. Accessible in LFO 1/LFO 2 pages; each LFO can modulate Layer 1, Layer 2 and Noise. Parameters append as slider453–slider462, default Off. See `Doc/RELEASE_NOTES_0.99.59.md`.

### LJuno-116 0.99.60 — Self-Lace and direct accessible page navigation (TEST125)

- **LFO Lace Source** now includes the LFO itself on both LFO pages. LFO1 choices are **Off / LFO 2 / LFO 1** (preserving the pre-existing saved meaning of value `1 = LFO 2`); LFO2 choices are **Off / LFO 1 / LFO 2**. Self-Lace uses the previous sample of that same LFO output, preventing instantaneous feedback; Mono and Poly modes are supported.
- **Ctrl+Tab** switches to the next parameter page and **Ctrl+Shift+Tab** switches to the preceding page, while leaving the keyboard focus on the parameter grid. At the first/last page the shortcut is silent. Ordinary Tab and Shift+Tab are unchanged.
- Reopening the plugin window restores focus directly to the previously selected **parameter**, inside its remembered page, instead of entering the Page selector. **Alt+D** still opens the Page selector whenever desired.
- All existing automation IDs and older parameter values are preserved. See `Doc/RELEASE_NOTES_0.99.60.md`.

### LJuno-116 0.99.61 — keyboard navigation fixes (TEST126)

- Fixed Ctrl+Tab and Ctrl+Shift+Tab on Windows (JUCE aliases Command and Control). Page navigation is bounded and silent at the first/last page; focus returns to the parameter grid.
- Main Tab/Shift+Tab loop now contains only **Grid, Value, and numeric value Editor**, in both directions. Page selector and every main button including About are reached by Alt shortcuts only, not Tab.
- **Alt+D** still focuses the Page selector, **Alt+A** opens About. The About dialog retains its separate accessible navigation.
- Values, parameters, presets, LFOs, and three-layer synthesis are unchanged.

### LJuno-116 0.99.62 — step micro-audition (TEST127)

- Alt+Q Steps: editing any note, gate length, velocity, repeat, shift or Parameter Lock automatically auditions **only the edited lane and current step**, unless the full preview / host DAW transport is playing. No new MIDI events are sent to downstream instruments.
- **Ctrl+Space** triggers the selected preview interval independently of the ordinary Space/Alt+P transport routing. **Ctrl+P** cycles Current step; Start to current step; Current step to end. The first mode is the default.
- **Tab** speaks the current Layer, Pattern and Step. **Ctrl+Tab / Ctrl+Shift+Tab** move forwards/backwards through the 16-step blocks, silently at their boundaries; Shift+Tab still moves backwards. MIDI Step Entry retains its block navigation on Ctrl+Tab.
- No changes to serialized presets, sequence data, parameters, LFO Lace/Drift or the full three-lane playback.
- See `Doc/RELEASE_NOTES_0.99.62.md`.

### LJuno-116 0.99.63 TEST128 — shorter local preview shortcut

Within Alt+Q Steps, **Ctrl+P** (shortcut simplified in TEST128) cycles Current step / Start to current / Current to end. **Ctrl+Space** previews the selected range independently of Alt+P. Automatic edit preview still plays only the focused step. All audio code from TEST127 is unchanged.


### LJuno-116 0.99.64 TEST129 — immediate step-key audition

In Alt+Q Steps, pressing any active step key (Q–I, A–K) immediately plays **that one step on the selected Layer 1, Layer 2 or Noise lane**, using its real parameter locks. The existing double-press step selection remains available. The automatic preview after editing a step remains available too. No preview is started during host playback, full sequencer preview or MIDI Step Entry.

**Ctrl+P** now cycles only two manual range modes: **Start to current** and **Current to end** (default: Start to current). **Ctrl+Space** plays the selected range independently of Alt+P. Current-step audition no longer occupies a Ctrl+P choice, because each physical step key plays that step directly.
