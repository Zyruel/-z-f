# 105 · [z]t: l'icona "[t]"
Stato: in corso · Dopo: — (103 chiuso, commit 979a5b8 su `dev-core`, e d1910ed che corregge la "f"; 101 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t ha la sua icona, "[t]", in `app\z-t\z-t.ico`, e non usa più quella di [z]f.

## Perché
Terza parte della richiesta di Zyruel del 12 dicembre 2026 (prompt 103). Oggi `app/z-t/z-t.rc`
dice `ZF_ICON ICON "app/z-f/z-f.ico"`. Dopo il 101, che è in corso sullo stesso ramo.

## Da leggere
- La sezione dell'icona in `docs/core/DESIGN.md` (scritta dal 103).
- `app/z-t/z-t.rc`, `app/z-t/risorse.h`; `docs/z-t/ARCHITETTURA.md`, la riga di `z-t.rc` nella
  tabella dei moduli ("per ora quella di [z]f").

## Da fare
1. Unire `dev-core` nel ramo (lo script nuovo arriva da lì).
2. `python strumenti\icona.py z-t` scrive `app\z-t\z-t.ico`; `z-t.rc` punta a
   `app/z-t/z-t.ico` e il commento non dice più "finché [z]t non ha la sua".
3. Compilare [z]t con MSVC e zig (anche zig compila il `.rc`); aggiornare ARCHITETTURA e NOVITA di [z]t.
4. Prove: l'icona della finestra e nella barra delle applicazioni mostra "[t]" a 175%; quello che
   non si vede con `finestra-prova.py` va in `prove\da-verificare.md`.

## Fuori dal compito
Il disegno (103), [z]f (104).

## Fatto quando
- `app\z-t\z-t.ico` esiste, committato su `dev-zt`, e `z-t.rc` lo usa.
- Zero avvisi con MSVC e zig; l'icona "[t]" è vista nella finestra o messa fra le prove a mano.
