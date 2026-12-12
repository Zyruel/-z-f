# 100 · Motore: il grafico degli ultimi secondi
Stato: pronto · Dopo: 077 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
`core/` ha il componente grafico descritto nel DESIGN comune §7 dal 077: una storia di campioni e
il suo disegno, che [z]t userà in Prestazioni e nel pannello di dettaglio.

## Perché
La parte Prestazioni di [z]t (prompt 101) e, se il 077 lo ha deciso, le barre del pannello di
dettaglio (`detGraph` in `app/z-t/dettaglio.cpp`, oggi fatte in casa). Un componente che serve a
più posti sta nel motore (CLAUDE.md, principio 4).

## Da leggere
- `docs/core/DESIGN.md` §7, il grafico (scritto dal 077), §2 e §5.
- `core/draw.cpp`, come sono fatti `drawSwitch` e `drawPanelScroll` (firma, stato dell'app, `px()`).
- `core/theme.h`, come si aggiungono un colore (i due valori) e una misura.

## Da fare
1. La storia dei campioni (un anello di N valori, chi scrive e chi legge, sullo stesso thread
   dell'interfaccia: il thread di lettura consegna solo il campione nuovo) e il disegno, con le
   primitive `rect`/`rrect`; colori e misure in `core/theme.h`, nessun numero visivo nel codice.
2. Il tooltip del grafico, se il 077 lo ha deciso, con `tipTrack`/`tipRow`.
3. Un programma di misura in `prove\` (sul modello di `prove\costi-frame.cpp`): il costo del disegno
   di 8 grafici da 60 campioni e di un grafico per processore con 32 processori.
4. `prove\motore-minimo.cpp` lo usa: `build.bat motore avvio`, zero avvisi con MSVC e zig.

## Fuori dal compito
[z]t e [z]f: le app possono non compilare finché non uniscono `dev-core` (il 101 lo unisce e si
adatta). Non si cambia il design del 077: un dubbio si chiede a Zyruel.

## Fatto quando
- Il componente è nel motore e nel DESIGN comune §7 con le sue funzioni; la riga in CLAUDE.md
  "Componenti da riusare del motore" si scrive alla chiusura, su `dev` (come il 097).
- Il disegno di 8 grafici misurato (riferimento: frame sotto 1 ms in tutto), il numero scritto nel
  DESIGN comune accanto al componente (il motore non ha un ARCHITETTURA suo).
- `build.bat motore avvio` senza avvisi con MSVC e zig; `/controllo` sul codice nuovo; commit su
  `dev-core`.
