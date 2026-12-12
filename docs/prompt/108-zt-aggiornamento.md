# 108 · [z]t si aggiorna da solo, prima del suo primo rilascio
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zt, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t controlla gli aggiornamenti dalle sue Release (tag `z-t-v…`), li scarica, li verifica e riavvia
le sue finestre come [z]f; così può uscire per la prima volta.

## Perché
Nel rilascio della 1.0.0-beta.14 di [z]f (12/12/2026) Zyruel aveva scelto di far uscire anche [z]t,
ma [z]t non usa l'aggiornamento: `core/update.cpp` è compilato (`app/z-t/z-t.cpp:44`, "in questa fase
non parte"), però [z]t non chiama mai `updCheck`, `drawUpdateIcon` né `updRestartAll`, e
`appRestartSave`/`appRestartArgs` sono vuoti (`app/z-t/input.cpp:769`). Una copia pubblicata così non si
aggiornerebbe mai. Scelta di Zyruel: prima questo prompt, poi [z]t esce al rilascio successivo.

## Da leggere
- `core/update.cpp` (le funzioni pubbliche e ciò che chiede all'app) e `core/app-richiami.h`.
- Come lo usa [z]f: `app/z-f/options.cpp` (`updCheck`, `updRestartAll`, `drawUpdateIcon`) e il suo
  avvio (`updStartup`, il controllo di ogni giorno).
- `docs/core/DESIGN.md` sull'aggiornamento; `docs/z-t/DESIGN.md` per dove metterlo in [z]t.
- `.claude/skills/rilascio/SKILL.md`, la tabella "Le app".

## Da fare
1. Collegare in [z]t il controllo all'avvio e quello di ogni giorno, l'icona dell'aggiornamento e il
   riavvio di tutte le finestre, con lo stato da riaprire (`appRestartSave`/`appRestartArgs`: la
   parte aperta, Processi o Servizi…). Il posto nell'interfaccia lo decide Zyruel (sotto).
2. Togliere i commenti "in questa fase non parte" (`z-t.cpp`, `id.h`).
3. Provare con una Release finta o un server locale come per [z]f (`/prova`); quello che non si può
   provare va in `prove\da-verificare.md`.
4. Aggiungere a `/rilascio` la riga di [z]t nella tabella "Le app" (prefisso `z-t-v`, file
   `z-t-$V.exe` e `.sig`, note `docs/z-t/NOVITA.md`): con un commit a parte su `dev`, nella
   cartella principale.

## Fuori dal compito
Il rilascio stesso: lo fa `/rilascio` dopo questo prompt.

## Da chiedere a Zyruel
- **La versione del primo rilascio** (oggi `ZF_VERSION L"0.1.0"` in `app/z-t/id.h`). Il canale beta
  si accende da solo solo se la versione ha un trattino (`core/update.cpp:75`): per uscire a beta
  serve un suffisso, `1.0.0-beta.1` (come [z]f) o `0.1.0-beta.1`.
- Dove stanno in [z]t l'icona dell'aggiornamento e "Controlla aggiornamenti" ([z]t non ha le opzioni
  di [z]f).

## Fatto quando
- `build.bat z-t` compila senza avvisi con MSVC e con zig.
- [z]t con una versione più vecchia trova la Release di prova `z-t-v…` e ignora quelle di [z]f.
- Dopo il riavvio le finestre di [z]t tornano sulla parte che avevano.
- `/rilascio` ha la riga di [z]t.
