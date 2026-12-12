# 045 · Confronto tra cartelle e navigazione collegata: design e piano
Stato: bozza · Dopo: 044 · In parallelo con: — · Esecuzione: —

## Obiettivo
Il confronto tra due cartelle (differenze voce per voce, navigazione collegata: scorrimento,
cursore, doppio clic, indietro e su) ha le scelte di Zyruel scritte in `docs/z-f/DESIGN.md` §10 e un
piano in fasi diviso in prompt pronti nella coda. Nessun codice.

## Perché
Richiesta arrivata a Zyruel (chat dell'8/12/2026). Si appoggia ai riquadri affiancati (039–044):
due riquadri collegati, non una vista nuova. Bozza finché Zyruel non ha detto i suoi pensieri e
l'ordine rispetto al resto della coda.

## Da leggere
- `docs/z-f/DESIGN.md` §10 "Riquadri affiancati" (riquadro attivo, trascinamento, profili).
- `docs/z-f/ARCHITETTURA.md`: la lista (`Listing`, ordinamento), colonne di Dettagli e filtro, gruppi,
  totali delle cartelle, osservatore.
- `app/z-f/columns.cpp` (`FileRows`, `colBucket`), `core/table.h` (`TableFilter`, `tableGroupsBuild`), `app/z-f/app.cpp` (`itemRect`,
  `itemAt`, `remapByName`), `app/z-f/app.h` (`ListPane`, `PaneScope`).

## Da fare
1. Misurare: confronto di due `Listing` già ordinate (unione per nome, un passaggio) su 10k e
   100k voci; se supera circa 1 ms va su un thread con la generazione.
2. Le scelte di Zyruel (sotto), una per domanda, con un disegno a caratteri per opzione.
3. Scrivere le scelte in DESIGN §10, le strade non prese in `docs/z-f/idee.md`, e il piano: ogni fase
   un prompt (dal primo numero libero) che compila senza avvisi e lascia [z]f usabile. Divisione
   proposta da Claude: navigazione collegata; confronto con stato per voce; azioni (Copia → / ←
   con `foRun` e `undoPush`) e cartelle "con differenze" ricorsive su un thread.

## Proposte di Claude (8/12, da confermare)
- Due interruttori dello stesso collegamento: navigazione collegata (utile da sola) e confronto.
- Si segue il percorso **relativo** alle due radici fissate al collegamento; sopra la radice o su
  un'altra unità il collegamento si scioglie con `notice()`.
- Lo stato (uguale, diverso, solo qui, solo là) come colonna di Dettagli con `colBucket`: filtro
  "solo differenze", gruppi e ordinamento vengono da lì (Deduzione, da verificare sul codice).
- "Diverso" = dimensione o data, tolleranza 2 s (FAT); il contenuto (hash) solo su comando.

## Da chiedere a Zyruel
- **Liste:** allineate (unione dei nomi, riga vuota "manca", scorrimento e cursore = stesso
  indice; righe fantasma da saltare in disegno e operazioni) o indipendenti (scorrimento agganciato
  per nome). Claude consiglia allineate.
- **Criteri di "diverso"** e se l'hash serve già nella prima versione.
- **Cartella mancante** dall'altra parte: stato vuoto "manca" o il collegamento si sospende.
- **Come si collega:** comando sul riquadro attivo, con i due riquadri affiancati o scegliendo
  l'altro; quanti collegamenti (solo coppie?).
- **Ordine nella coda** rispetto ai prompt del launcher (055–058) e a quanto segue 044.

## Fuori dal compito
Codice; confronto del testo di due file nell'anteprima; aprire due file in un programma di
confronto esterno (idea in `idee.md`, da legare solo come scelta del doppio clic); sincronizzazione automatica tra cartelle
(idee a parte in `idee.md`, se Zyruel le vuole).

## Fatto quando
- Le scelte sono in DESIGN §10 come Deciso, con il motivo di Zyruel; i non scelti in `idee.md`.
- I prompt delle fasi sono nella coda, "pronto", con le dipendenze; la misura del punto 1 è
  scritta con i numeri.
