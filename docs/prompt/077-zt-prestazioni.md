# 077 · [z]t, Prestazioni: il design del grafico e della parte
Stato: pronto · Dopo: — (098 chiuso, commit `db6ebbe` su `dev-zt`) · In parallelo con: — · Esecuzione: — · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
Il grafico è un componente del motore descritto in `docs/core/DESIGN.md` §7, con le scelte di
Zyruel segnate *Deciso*, e la parte Prestazioni di [z]t ha il suo design scritto nel prompt 101.

## Perché
La sesta fase di [z]t (Prestazioni, DESIGN di [z]t §7: grafici degli ultimi 60 secondi di CPU,
anche per processore, memoria, I/O dei dischi, rete, GPU). Zyruel usa la scheda Prestazioni del
task manager di Windows (prompt 063). Il design si fa prima e in una sessione a sé: il codice lo
scrivono il 100 (motore) e il 101 ([z]t), in sessioni nuove.

## Da leggere
- `docs/core/DESIGN.md` §2 (Colori), §5 (Movimento), §7 (come è scritto un componente:
  l'interruttore, la barra laterale).
- Nel ramo `dev-zt` (`-z-\.claude\worktrees\z-t`): `docs/z-t/DESIGN.md` §3 (la barra laterale e i
  totali: "Un clic su un totale aprirà Prestazioni"), §6 (i grafici del pannello di dettaglio) e §7;
  `docs/z-t/ARCHITETTURA.md`, "Totali" e "Cosa chiede al motore"; `detGraph` in
  `app/z-t/dettaglio.cpp`, le barre di oggi (60 campioni `HIST_N`, scala sul massimo, `C_ACCENT`
  all'85% su `C_INPUT`).

## Da fare
1. Con Zyruel (skill `decide`), il componente: linee o barre o area piena, scala (fissa a 100% per
   CPU e GPU, sul massimo per I/O e rete?), griglia e assi, etichette, più serie nello stesso
   grafico (lettura e scrittura, invio e ricezione), colori nuovi (con i due valori in
   `core/theme.h`), cosa fa il mouse (il valore di un istante nel tooltip?), cosa si vede prima dei
   60 campioni. Se il componente sostituisce anche le barre del pannello di dettaglio di [z]t.
2. Con Zyruel, la parte Prestazioni: com'è fatta la pagina (un grafico grande e l'elenco delle
   risorse a sinistra, o tutti insieme), la CPU per processore, cosa si legge sotto ogni grafico,
   dove porta il clic su ciascun totale della barra laterale.
3. Scrivere il componente in `docs/core/DESIGN.md` §7 (nel ramo `dev-core`, commit) e il design della
   parte nel prompt 101, sezione "Design deciso" (su `dev`, nella cartella principale, commit
   "Coda: …"): il 101 lo porta nel DESIGN di [z]t §7.
4. Completare i prompt 100 e 101 con ciò che il design ha cambiato (passi, misure).

## Fuori dal compito
Codice. La GPU (cosa si può leggere senza diritti) si misura nel 101: qui si decide solo come si
mostra.

## Fatto quando
- Il componente è in `docs/core/DESIGN.md` §7 con le scelte segnate *Deciso* o *Proposta*, i
  colori nuovi con i loro due valori, e le opzioni non scelte in `docs/z-f/idee.md`.
- Il prompt 101 ha la sezione "Design deciso"; 100 e 101 sono pronti.
