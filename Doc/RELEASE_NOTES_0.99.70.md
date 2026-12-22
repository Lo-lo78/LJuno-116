# LJuno-116 0.99.70 — 22 December 2026

## Biscot 8580 Warm multimode filters

Filter Routing now provides five new controls independently for Layer 1,
Layer 2 and Noise: Warm LP, Warm BP, Warm HP (Off/On), Warm Cutoff
(0–2047, step 1, default 1200) and Warm Resonance (0–15, step 0.1,
default 0). The names end in L1, L2 or Noise. There are 15 new
automatable VST3 parameters (IDs slider473–slider487); the previous
472 IDs and parameter defaults are unchanged. All nine switches default to Off.

The original Biscot 8580 Warm algorithm is used, with independent stereo
filter states per voice and source. LP, BP and HP are simultaneous outputs
of a single multimode filter, not three filters cascaded in series. Any
nonzero combination replaces the original local and main LP/HP filters
for that source only. All three switches Off restores the original path.
Formant, saturation, individual source routing and shared effects remain
available. Legacy cutoff, resonance and slope controls are not applied
to a Warm source. The Warm cutoff uses Biscot's 11-bit register scale,
not the old normalized cutoff scale. Each active source has one cutoff
and resonance shared by its enabled taps.

Existing envelope and velocity cutoff modulation continue to work. LP
movement (including key follow, LFO, Arp and Micro Motion) is used for
LP or LP+BP; HP movement is used for HP or HP+BP. BP alone or LP+HP
(including all three) uses the average of the LP and HP modulation in
octaves. Existing linked BP LFO depth is applied once. The stored Warm
Cutoff is not changed by modulation. Switching between legacy and Warm
resets only that source's filter states; live switching may cause a
transient. Switching active Warm taps keeps the integrator state.

To try a mixed patch, open the Filter Routing section (Alt+D, by default,
opens the section list), turn Warm LP L1 On and lower Warm Cutoff L1;
keep Layer 2's three Warm switches Off, and turn Warm BP Noise On.
Adjust the new resonance independently. Standard/Keyboard navigation,
host automation and sequencer Parameter Locks use the existing parameter
catalog. Old presets/projects without the added fields default to Off.

## Italiano — Filtro a tre stadi Biscot 8580 Warm

In Filter Routing, dopo i precedenti filtri locali di ogni sorgente,
si trovano Warm LP, Warm BP, Warm HP (Off/On), Warm Cutoff (0–2047,
passo 1, default 1200) e Warm Resonance (0–15, passo 0,1, default 0).
I nomi terminano in L1, L2 o Noise. I 15 parametri sono automatizzabili
e gli ID dei 472 precedenti non cambiano. Tutti gli interruttori
partono da Off: i vecchi preset mantengono il percorso originale.

LP (passa basso), BP (passa banda) e HP (passa alto) sono tre uscite
combinabili dello stesso filtro multimodo, non tre filtri in cascata.
Quando almeno una è On, il filtro Warm sostituisce sia il filtro locale
sia LP/HP principale per quella sola sorgente. Con tutti e tre Off
torna il filtro tradizionale. Il formante rimane disponibile; saturazione,
routing ed effetti condivisi restano invariati. Ogni voce e sorgente
dispone di stati stereo indipendenti. Cutoff, risonanza e pendenza
tradizionali non modificano la sorgente Warm; il nuovo cutoff usa la
scala a 11 bit di Biscot. Le bande attive condividono cutoff e risonanza.

Inviluppo e velocity continuano a modulare il cutoff. LP o LP+BP
seguono le modulazioni LP; HP o HP+BP seguono le modulazioni HP.
Solo BP oppure LP+HP, incluso LP+BP+HP, seguono la media in ottave
delle modulazioni LP e HP; i depth BP degli LFO non vengono raddoppiati.
Key Follow, Arp e Micro Motion seguono la medesima regola. Le modulazioni
non cambiano il valore memorizzato. Passando da Warm a tradizionale
o viceversa si reinizializza solo la sorgente interessata: durante una
nota può esserci un transitorio. Cambiare banda mantenendo Warm attivo
conserva lo stato del filtro.

Esempio: apri Filter Routing dall'elenco sezioni (Alt+D di default),
attiva Warm LP L1 e abbassa Warm Cutoff L1. Lascia L2 con i tre switch
Off e attiva Warm BP Noise. Regola indipendentemente le risonanze.
Funzionano la navigazione Standard/Keyboard, l'automazione e i Parameter
Locks del sequencer. About (Alt+A), la guida integrata in otto lingue
e i sei manuali HTML sono aggiornati.

## Validation / Verifica

- 35 combinations of sample rate and active taps tested against the original
  uncached Biscot Warm core, including stereo signals and moving cutoff.
- Real SynthEngine offline rendering: 21 isolated source/mode combinations,
  mixed routing, legacy filter bypass, formant and modulation.
- In the tested legacy patch (all Warm switches Off), the 0.99.69 and
  0.99.70 renders are byte-identical across 8192 samples and eight channels.
- The standalone core and real-host render tests are included in the Windows
  build workflow. Local DSP rendering used a test-only JUCE shim. The actual
  Windows VST3 build and NVDA interaction remain to be verified on Windows.
