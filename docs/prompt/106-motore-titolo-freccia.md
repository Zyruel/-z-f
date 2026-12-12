# 106 · Il motore: il titolo con la freccia che apre e chiude
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
Il titolo che apre e chiude qualcosa con la freccia ˅/› (il gruppo della tabella, la sezione della
barra laterale) è un componente del motore, con disegno, hover e tooltip in un posto solo, e le app
lo usano invece delle loro copie.

## Perché
Il controllo del 101 (fase 2) l'ha trovato alla quarta copia: la freccia `IC_CHEVRON_DOWN` /
`IC_CHEVRON_RIGHT` in `C_FAINT`, `C_DIM` col mouse sopra, il nome in `C_TEXT`, si disegna a mano in
`core/table-rows.cpp` (`tableGroupHeadsDraw`), `core/sidebar.cpp` (le sezioni), e in [z]t in
`app/z-t/dettaglio.cpp` ("File aperti") e `app/z-t/prestazioni.cpp` (il titolo della CPU, "Per
processore"); [z]f ne ha altre in `app/z-f/sidebar.cpp`. Le misure non sono le stesse (la freccia
larga `F.lineH` o `I.size`, lo spazio `GAP_XS` o `GAP_M`). CLAUDE.md, principio 4.

## Da leggere
- `docs/core/DESIGN.md` §7 (gruppi della tabella, barra laterale) e le righe sopra di ogni copia.
- `core/draw.cpp` per come stanno gli altri componenti (`drawSwitch`, `drawPanelItem`).

## Da fare
1. Una funzione del motore in `core/draw.cpp` (per esempio `drawFold(x, y, h, open, hot, nome, …)`)
   che disegna freccia e nome e dice la larghezza per l'hit test; le misure in `core/theme.h`, una
   sola per freccia e spazio; DESIGN comune §7.
2. Le due copie del motore la usano; prova con `prove/motore-minimo.cpp` (`build.bat motore avvio`,
   MSVC e zig senza avvisi).
3. Le copie delle app passano al componente nelle sessioni di [z]f e [z]t dopo l'unione di
   `dev-core` (un prompt per app, o una voce nel prompt dopo di ognuna).

## Fuori dal compito
Le app: qui solo il motore.

## Da chiedere a Zyruel
Le misure, se le quattro copie danno un aspetto diverso a schermo: quale tenere.

## Fatto quando
- Il componente c'è, il motore non ha più copie, `motore-minimo` compila senza avvisi.
- DESIGN comune §7 lo descrive; `/controllo` sul codice cambiato.
