# 101 · [z]t, sesta fase: Prestazioni, i grafici
Stato: pronto · Dopo: — (100 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
La parte Prestazioni di [z]t mostra i grafici degli ultimi 60 secondi di CPU (anche per
processore), memoria, I/O dei dischi, rete e GPU con il grafico del motore, e un clic su un totale
della barra laterale porta lì.

## Perché
La sesta fase di [z]t (DESIGN di [z]t §7). Il design l'ha deciso il 077 (sezione sotto), il
componente l'ha messo nel motore il 100.

## Da leggere
- La sezione "Design deciso" qui sotto; `docs/core/DESIGN.md` §7, il grafico.
- `docs/z-t/DESIGN.md` §3 (barra laterale e totali), §6 (grafici del dettaglio), §7, §8;
  `docs/z-t/ARCHITETTURA.md`, "Come funziona" (i totali, `sysRead` in `totali.cpp`) e "Totali".

## Design deciso
Scelte di Zyruel del 12/12/2026 (prompt 077), da portare nel DESIGN di [z]t §7 (Prestazioni), §3
(il clic sui totali) e §6 (i grafici del dettaglio). Il grafico è quello del motore (DESIGN comune
§7, "Grafico degli ultimi secondi"): area con linea, scale, due serie, righe, tooltip.

- **La pagina:** Prestazioni prende il posto della tabella, senza pannello di dettaglio. Tutti i
  grafici a vista in una griglia che si adatta alla larghezza: due colonne, una se la finestra è
  stretta; ordine CPU, Memoria, I/O, Rete, GPU (come i totali, la GPU in fondo). Se la finestra è
  bassa la pagina scorre con la rotellina. Nessun clic per vedere tutto: la barra laterale fa già
  da elenco. *Deciso* (ragione di Zyruel: nessun clic per vedere tutto). La soglia per passare a una
  colonna e l'altezza di un grafico (in `theme.h`) le propone il 101 a schermo. *Proposta.*
- **Sopra ogni grafico** il nome in `C_DIM`, a destra il valore attuale e il massimo dei 60 s; per
  I/O e rete la scala ("su 2 MB/s"). Scale: CPU e GPU sul 100%, Memoria sul totale, I/O e rete in
  byte al secondo sul massimo arrotondato. Due serie: I/O lettura (area) e scrittura (linea
  `C_GRAPH_2`), rete ricezione (area) e invio (linea). *Deciso* (DESIGN comune).
- **Sotto ogni grafico** una riga in `C_DIM` con poche letture utili. *Deciso.* Quali, *Proposta*
  (si tolgono quelle che costano troppo, con le misure):
  - CPU: processi, thread, attivo da (il tempo dall'avvio di Windows);
  - Memoria: in uso, disponibile, impegnata su limite;
  - I/O: lettura e scrittura, tempo attivo del disco più occupato;
  - Rete: ricezione e invio, velocità del collegamento;
  - GPU: nome della scheda e memoria dedicata, se si leggono senza diritti (passo 2).
- **CPU per processore:** il grafico CPU ha "Per processore" (clic sul titolo, con la freccia ˅/›
  come i gruppi della tabella, e la voce nel menu del tasto destro): sotto si apre una griglia di
  grafici piccoli, uno per processore logico, senza testo sopra (il valore nel tooltip, con il
  numero del processore). Di predefinito chiuso, ricordato in `impostazioni.txt`
  (`per_processore`). *Deciso; la ragione (con 32 processori la griglia sempre aperta occupa metà
  pagina) è proposta da Claude.*
- **Clic su un totale** della barra laterale (CPU, Memoria, I/O, Rete): apre Prestazioni e scorre
  fino al grafico di quel totale, che si accende per un istante (il fondo `C_HOVER` che esce come un
  hover, `TAU_HOVER_OUT`). I totali prendono hover e mano come le voci; il tooltip di oggi resta,
  con in più "Clic: Prestazioni". *Deciso; la ragione (i quattro totali non fanno la stessa cosa) è
  proposta da Claude.*
- **Il pannello di dettaglio:** CPU e Memoria del processo diventano il grafico del motore
  (`detGraph` sparisce): area con linea, CPU sul 100% di tutti i processori, Memoria sul massimo
  arrotondato, tooltip dell'istante. *Deciso* (ragione di Zyruel: niente duplicazioni).
- **Ridotta a icona** niente disegno; le letture continuano con il ritmo di oggi, così i grafici
  non hanno buchi quando la finestra torna. *Proposta.*

## Da fare
1. `git merge dev`, poi `git merge dev-core`, e adattare [z]t finché compila senza avvisi.
2. GPU: un programma in `prove\` misura senza diritti D3DKMT (`D3DKMTQueryStatistics`) e i
   contatori "GPU Engine" (PDH), totale e per processo, tempo e cosa danno; si sceglie con Zyruel
   con i numeri. Allo stesso modo la CPU per processore (`NtQuerySystemInformation`,
   `SystemProcessorPerformanceInformation`, da verificare).
3. Le letture nuove in `sysRead` sul thread dei totali (CPU per processore, GPU, le righe sotto i
   grafici), la storia di 60 campioni per ogni serie nella presa, con le due serie di I/O e rete;
   il costo di ogni lettura in F12, e quelle troppo care fuori dalle righe sotto i grafici, con
   Zyruel.
4. La parte Prestazioni con i grafici del motore, come sopra: la griglia a una o due colonne, lo
   scorrimento, "Per processore" (`per_processore`), `--parte=prestazioni` come le altre parti.
5. I totali della barra laterale cliccabili (oggi no: `barra.cpp`, il commento "finché Prestazioni
   (077)"): hover, mano, il tooltip con "Clic: Prestazioni", lo scorrimento al grafico e il fondo
   che si accende.
6. `detGraph` del pannello di dettaglio diventa il grafico del motore; via `DETAIL_BAR_GAP_MIN` e
   `DETAIL_BAR_ALPHA` da `app/z-t/theme.h` se non servono più.
7. Nessun disegno con la finestra ridotta a icona; le letture continuano.

## Fuori dal compito
Il motore: un difetto del componente si scrive per un prompt di `dev-core`, non si corregge qui.
La rete per processo (ARCHITETTURA, "non fattibile senza diritti").

## Fatto quando
- Frame sotto 1 ms con Prestazioni a schermo (F12), costo delle letture nuove sul thread in F12
  "totali (thread)" e nel registro oltre la soglia; misure in ARCHITETTURA "Totali".
- DESIGN di [z]t §3 e §7 (con il design di questo prompt), ARCHITETTURA, NOVITA aggiornati; le
  prove a schermo fatte (`/prova`) e quelle a mano in `prove\da-verificare.md`.
- Zero avvisi con MSVC e zig; `/controllo` sui file cambiati; commit su `dev-zt`.
