# 104 · [z]f: l'icona "[f]"
Stato: in corso · Dopo: — (103 chiuso, commit 979a5b8 su `dev-core`) · In parallelo con: 105 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
L'exe di [z]f ha l'icona "[f]" disegnata dallo script del 103.

## Perché
Seconda parte della richiesta di Zyruel del 12 dicembre 2026 (prompt 103).

## Da leggere
- La sezione dell'icona in `docs/core/DESIGN.md` (scritta dal 103).
- `docs/z-f/ARCHITETTURA.md`, "Il file dell'icona" e la riga di `z-f.rc` nella tabella dei moduli.

## Da fare
1. Unire `dev-core` nel ramo (lo script nuovo arriva da lì).
2. `python strumenti\icona.py z-f`, poi compilare `build.bat z-f dev`.
3. Togliere la sezione "Icona dell'applicazione" da `docs/z-f/DESIGN.md` (ora nel DESIGN comune),
   lasciando un rimando; aggiornare `docs/z-f/ARCHITETTURA.md` (comando nuovo) e `NOVITA.md`.
4. Prove: l'icona della finestra, nella barra delle applicazioni e quella vicino all'orologio
   (`z-f.exe --icona`, stessa risorsa) mostrano "[f]" a 175%. Quello che non si vede con
   `finestra-prova.py` va in `prove\da-verificare.md`.

## Fuori dal compito
Il disegno (103), [z]t (105).

## Fatto quando
- `app\z-f\z-f.ico` è quello scritto dallo script con "[f]", committato su `dev-zf`.
- Zero avvisi con MSVC; l'icona "[f]" è vista nella finestra o messa fra le prove a mano.
