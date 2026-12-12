# 101 · [z]t, sesta fase: Prestazioni, i grafici
Stato: pronto · Dopo: 100 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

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
(La scrive il 077.)

## Da fare
1. `git merge dev`, poi `git merge dev-core`, e adattare [z]t finché compila senza avvisi.
2. GPU: un programma in `prove\` misura senza diritti D3DKMT (`D3DKMTQueryStatistics`) e i
   contatori "GPU Engine" (PDH), totale e per processo, tempo e cosa danno; si sceglie con Zyruel
   con i numeri. Allo stesso modo la CPU per processore (`NtQuerySystemInformation`,
   `SystemProcessorPerformanceInformation`, da verificare).
3. Le letture nuove in `sysRead` sul thread dei totali, la storia di 60 campioni per ogni serie
   nella presa; la parte Prestazioni con i grafici del motore; i totali della barra laterale
   cliccabili (oggi no: `barra.cpp`, il commento "finché Prestazioni (077)"); `--parte=prestazioni`
   come le altre parti.
4. Se il 077 lo ha deciso, `detGraph` del pannello di dettaglio diventa il grafico del motore.
5. Nessun disegno con la finestra ridotta a icona (`workEveryPause` c'è già per la lettura).

## Fuori dal compito
Il motore: un difetto del componente si scrive per un prompt di `dev-core`, non si corregge qui.
La rete per processo (ARCHITETTURA, "non fattibile senza diritti").

## Fatto quando
- Frame sotto 1 ms con Prestazioni a schermo (F12), costo delle letture nuove sul thread in F12
  "totali (thread)" e nel registro oltre la soglia; misure in ARCHITETTURA "Totali".
- DESIGN di [z]t §3 e §7 (con il design di questo prompt), ARCHITETTURA, NOVITA aggiornati; le
  prove a schermo fatte (`/prova`) e quelle a mano in `prove\da-verificare.md`.
- Zero avvisi con MSVC e zig; `/controllo` sui file cambiati; commit su `dev-zt`.
