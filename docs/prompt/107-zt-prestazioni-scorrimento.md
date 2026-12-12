# 107 · [z]t: la barra di scorrimento di Prestazioni
Stato: in corso · ramo `dev-zt` · Dopo: 101 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t` (e `dev-core` se serve il passo 1)

## Obiettivo
La pagina Prestazioni di [z]t ha la barra di scorrimento delle tabelle: si vede quanto resta sotto,
il cursore si trascina e un clic sulla traccia lo porta lì.

## Perché
Scelta di Zyruel del 12/12/2026 nel 101 (fase 3), con la ragione "si vede quanto resta sotto"
(`locale/scelte-design.md`, [z]t §7). Oggi la pagina scorre solo con rotellina e tasti
(`prestazioni.cpp`: `perfScrollBy`, `perfKey`, `scrollY`/`scrollTarget`, `contentH`).

## Da leggere
- `docs/core/DESIGN.md` §7, "Barra di scorrimento"; `docs/z-t/DESIGN.md` §7, Prestazioni.
- `core/table-rows.cpp`: `tableThumb`, `tableScrollBarDraw`, `tableScrollBarDown`/`Move`/`End` (il gesto
  con `SetCapture`, Esc che rimette lo scorrimento di prima). Dipendono da `TableState`/`TableLines`
  e da `tableContentLen`, cioè dalle righe: per una pagina in pixel non si usano così.

## Da fare
1. Decidere, guardando il codice, se la barra delle tabelle si generalizza nel motore (una barra su
   una lunghezza in pixel, che le tabelle usano con la loro): in quel caso un prompt per `dev-core`
   prima di questo, con `prove/motore-minimo.cpp`. Altrimenti la barra della pagina con
   `panelThumb` e le stesse misure (`UI.sbW`, `GAP_XS`, `C_SCROLL`, `THUMB_MIN`).
2. In Prestazioni: la barra a destra della pagina, solo se il contenuto non ci sta; il trascinamento
   come gesto (`appBusy`: tutto il resto inibito, Esc annulla); la griglia lascia `UI.sbW` a destra.
3. DESIGN di [z]t §7 (la riga "la pagina non ha la barra di scorrimento" cambia), ARCHITETTURA
   "Prestazioni", NOVITA; le prove in `prove\da-verificare.md`.

## Fuori dal compito
Il resto di Prestazioni.

## Fatto quando
- MSVC e zig senza avvisi; la barra provata a schermo (con "Per processore" aperto e la finestra
  bassa); `/controllo` sul codice cambiato con la sezione Interazione (doppio clic, rotellina durante
  il trascinamento, Esc, Alt+Tab).
