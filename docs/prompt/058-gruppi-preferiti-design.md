# 058 · I gruppi di preferiti: design e piano
Stato: bozza · Dopo: — (il 057 è chiuso) · In parallelo con: — · Esecuzione: —

## Obiettivo
I gruppi di preferiti (cartelle di preferiti, sottomenu nel launcher, voci richiudibili nella barra
laterale) hanno le scelte di Zyruel in `docs/z-f/DESIGN.md` §10 e un piano in prompt di codice, oppure
sono scartati con il motivo in `docs/z-f/idee.md`. Nessun codice.

## Perché
Il launcher (055–057) è piatto: i gruppi dell'esempio di Zyruel (voci con un sottomenu) sono stati
rimandati a una fase a sé (prompt 031). Bozza finché non si è visto il launcher in uso.

## Da leggere
- `docs/z-f/idee.md`, "I preferiti come launcher" (strade non prese) e le scelte del 031.
- `docs/z-f/DESIGN.md` §7 "Barra laterale" (i preferiti: trascinamento, cestino, file) e §10.
- `docs/z-f/ARCHITETTURA.md`: il formato di `preferiti.txt`, `SideItem`.

## Da fare
1. Le scelte di Zyruel (sotto), con un disegno a caratteri della barra laterale e del menu.
2. Scriverle in DESIGN.md §10 (i non scelti in `idee.md`) e le fasi come prompt: formato di
   `preferiti.txt` (retrocompatibile con le righe di oggi), barra laterale, sottomenu del launcher.

## Fuori dal compito
Codice; i gruppi di altro che non siano i preferiti (viste, schede).

## Da chiedere a Zyruel
- Come si vedono nella barra laterale (una cartella di preferiti richiudibile, un livello o più).
- Come si creano, si rinominano, si spostano le voci (menu, trascinamento) e cosa succede a un gruppo vuoto.
- Il sottomenu nel menu del launcher: la voce del gruppo, la freccia, un livello o più.
- Se un gruppo si può aprire (tutte le sue cartelle in schede) o è solo un contenitore.

## Fatto quando
- DESIGN.md §10 ha le scelte con il motivo in `locale/scelte-design.md` e i prompt delle fasi sono nella coda; oppure `idee.md` dice che è scartato.
