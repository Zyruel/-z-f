---
name: prove-schermo
description: Una sessione di prove a schermo di [z]f fatte da Claude, su un blocco di prove aperte di prove\da-verificare.md (circa 30, dalla sezione più nuova): compila, prepara cartella e dati di prova con gli script di prove\, prova e basta, scrive gli esiti, mette i difetti in docs/z-f/da-sistemare.md senza correggerli, si ferma a fine blocco o verso i 300k di contesto e propone il blocco dopo in una sessione nuova. Da usare quando Zyruel è al PC e chiede di fare le prove ("sono al pc, ci sono delle verifiche"), o prima di un rilascio. Argomento facoltativo: la sezione o il prompt da cui partire.
---

# /prove-schermo — un blocco di prove a schermo

Le regole per provare (compilare, finestra separata, permesso dello schermo, rispetto per Zyruel,
registro) sono in `/prova`: si caricano prima. Qui c'è solo **come si fa una sessione di prove**.

Perché esiste: nella 1.0.0-beta.11 sette sessioni di prove a schermo hanno letto il 49% dei token
del ciclo, ognuna ripartendo da capo. Quelle che hanno solo provato sono rimaste sotto i 400k di
contesto (60 prove, picco 375k); quelle che hanno anche corretto no (45 giri oltre 400k in una).

## 1. Prima dello schermo

- **Zyruel è al PC?** Le prove a messaggi (`finestra-prova.py`, `/prova` §4.1) non chiedono il
  permesso e non toccano mouse e tastiera: si fanno anche se scrive da lontano. Quelle che vogliono
  lo strumento dello schermo (`/prova` §4.2: Ctrl, tooltip, mouse vero) no: se scrive da lontano si
  saltano e si dicono in una riga.
- **Il blocco:** dalla sezione più nuova di `prove\da-verificare.md` (o da quella dell'argomento),
  le voci `- [ ]` che Claude può fare, fino a circa 30. Quelle che Claude non può fare sono in
  `prove\solo-zyruel.md` e non entrano. Se una voce di `da-verificare.md` chiede una rete vera,
  un'altra app, il secondo monitor, le impostazioni di Windows, un tasto tenuto, un giudizio di
  Zyruel (cursore, "si vede bene"), si salta e si sposta là. Il blocco si dice in tre righe prima
  di cominciare.
- **Lavoro non committato nella cartella:** `git status --short`. Se c'è lavoro di un'altra
  sessione, si dice e si chiede se provare sopra quello (la build lo contiene) o aspettare.
- **Build:** `cmd //c '.\build.bat z-f dev'`, zero avvisi.
- **Cartella e dati:** `bash prove/cartella.sh <nome> --apri` (cartella con file finti, finestra
  di prova, PID); se le prove cambiano profili, preferiti o impostazioni,
  `bash prove/dati-dev.sh salva` prima. I casi particolari (anteprima, griglia, formattata) con gli
  script `*-prova.py` di `prove\`.
- **Il permesso:** prima si prova senza: se la voce è un menu, un pannello, un filtro, un clic o un
  tasto senza Ctrl, la fa `finestra-prova.py` (`/prova` §4.1), anche con Zyruel al lavoro; se è un
  tooltip, un Ctrl o un lancio, la fa uno script con `finestre-prova.py` come libreria (`/prova`
  §3), a PC fermo, senza permesso e senza lo strumento dello schermo (prompt 054: tutte e 6 le
  voci, una sessione sola). Solo se serve davvero lo strumento (un clic dove gli script non
  arrivano, una finestra non nostra): "sta per comparire la richiesta, premi Consenti", poi
  `request_access` come in `/prova` §4.3.

## 2. Le prove

- **Prima di scrivere un difetto**, si legge la regola di `docs/z-f/DESIGN.md` di quel punto: nella
  1.0.0-beta.12 due "difetti" erano il comportamento voluto (il clic che conferma la rinomina,
  DESIGN §7; la copia "nome (2)" che non prende il cursore). Se DESIGN non dice niente, la voce va
  in "Da decidere" di `da-sistemare.md`, non in "Da correggere".
- **Si prova e basta.** Un difetto trovato non si corregge in questa sessione: va in
  `docs/z-f/da-sistemare.md` con cosa si è fatto, cosa si è visto, il file e la funzione sospetta. Le
  correzioni le fa un'altra sessione, con un prompt o da `da-sistemare.md`. Così il contesto resta
  quello delle prove, e la correzione si fa con un controllo a contesto nuovo.
- **Screenshot piccoli:** per guardare basta `scale` 0,5–0,7 nel batch; per leggere un testo
  minuto lo zoom sulla zona; i colori del tema chiaro con `prove\cattura.ps1`. Uno screenshot
  intero solo quando servono le coordinate per un clic (`/prova` §4: le coordinate si leggono da
  lì).
- **Più prove per batch:** azioni, attesa e uno screenshot finale nello stesso `computer_batch`.
- **Zyruel usa il PC** (un'app davanti che non è z-f-dev né il desktop, un gioco, testo non nostro
  nel filtro): ci si ferma, si dice dove si è arrivati e si aspetta.
- **Gli esiti si scrivono man mano** in `prove\da-verificare.md`: la prova fatta si toglie (resta
  nella storia di git), quella fatta in parte resta aperta con tra parentesi la parte provata e da
  chi ("Claude, 2/12"), quella che Claude non può fare passa in `prove\solo-zyruel.md`, nella
  sezione con lo stesso titolo, con `(Zyruel)` o `(lavoro)` all'inizio e il perché, così il blocco
  dopo non la rilegge. Una misura va in
  `docs/z-f/ARCHITETTURA.md` ("Misurato: …").

## 3. Fermarsi

- **A fine blocco, o verso i 300k di contesto** (anche a metà blocco): si chiude la finestra di
  prova per PID, `bash prove/dati-dev.sh rimetti` se si erano salvati i dati,
  `bash prove/cartella.sh --via <nome>`, si legge il registro (`/prova` §6).
- **Il resoconto:** prove passate, non passate (con la voce di `da-sistemare.md`), rimaste e
  perché, appunti sostituiti, file cambiati e non committati.
- **Le voci "Da decidere"** aggiunte a `da-sistemare.md` in questa sessione si chiedono subito con
  `/zw:decide` (Zyruel è al PC).
- **Il blocco dopo:** se restano prove che Claude può fare, si propone una sessione nuova
  (contesto "fresh", nella stessa cartella e sullo stesso ramo, senza un worktree nuovo) con questa skill e la sezione da cui
  ripartire. Lo schermo è uno solo: un blocco alla volta, mai due sessioni di prove insieme.
- **Commit:** le modifiche di una sessione di prove sono solo documenti (`da-verificare.md`,
  `da-sistemare.md`, `ARCHITETTURA.md`, `/prova`); si propone il commit con i file per nome, così
  la sessione dopo parte da una cartella pulita.
- Le lezioni sullo strumento dello schermo vanno in `/prova`, non qui e non in memoria.
