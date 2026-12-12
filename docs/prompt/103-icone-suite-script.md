# 103 · Icone della suite: lo script disegna "[f]" e "[t]"
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
`strumenti\icona.py` disegna l'icona di un'app della suite con la sua lettera ("[f]" per [z]f,
"[t]" per [z]t) e la sezione dell'icona sta nel DESIGN comune; i file `.ico` delle app li
rigenerano i prompt 104 e 105.

## Perché
Richiesta di Zyruel (12 dicembre 2026): le icone restano "[lettera]", ma quella di [z]f diventa
"[f]" e quella di [z]t "[t]". Oggi l'icona è una sola, "[z]", e [z]t usa quella di [z]f
(`app/z-t/z-t.rc` punta a `app/z-f/z-f.ico`, "finché [z]t non ha la sua").

## Da leggere
- `strumenti\icona.py` (174 righe): geometria di "[z]" dalla 24 in su, disegni a pixel a mano per 16 e 20.
- `docs/z-f/DESIGN.md`, "Icona dell'applicazione" (righe 1172–1187 su `dev`): le regole che valgono.
- `prove\icona-misure.cpp`, se serve controllare le misure.

## Da fare
1. Lo script prende l'app (`python strumenti\icona.py z-f|z-t [--anteprima cartella]`): lettera
   `f` o `t`, uscita `app\<app>\<app>.ico`. Su `dev-core` si usa solo con `--anteprima`: gli
   `.ico` delle app non si committano qui (il ramo tocca solo il motore).
2. Al posto della "z": una "f" e una "t" minuscole, geometriche (rettangoli e poligoni, senza
   font), stesso spessore dei tratti e delle parentesi, centrate fra le parentesi. Parentesi,
   fondo, angoli, margini e misure non cambiano.
3. Disegni a pixel a mano di "f" e "t" per 16 e 20 px, con le regole di oggi (tratti di 2 px).
4. Anteprime delle due icone (`--anteprima` nello scratchpad) mostrate a Zyruel prima del commit:
   il disegno lo approva lui.
5. La sezione "Icona dell'applicazione" passa in `docs/core/DESIGN.md` (vale per la suite), con la
   lettera per app; in `docs/z-f/DESIGN.md` la toglie il 104, non questo prompt.

## Fuori dal compito
Generare e committare `z-f.ico` e `z-t.ico`, cambiare `z-t.rc`: prompt 104 e 105.

## Da chiedere a Zyruel
- Il colore: stesso `C_ACCENT` per tutte e due (proposta), o un colore per app?
- Il disegno delle lettere, sulle anteprime.

## Fatto quando
- `python strumenti\icona.py z-f --anteprima <c>` e `z-t --anteprima <c>` scrivono le anteprime
  con "[f]" e "[t]" a ogni misura, approvate da Zyruel.
- `docs/core/DESIGN.md` descrive l'icona con la lettera per app.
