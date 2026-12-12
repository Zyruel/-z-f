# [z]t — regole di interfaccia e di design

[z]t è il task manager della suite [z]: processi, servizi, app di avvio e prestazioni, con la
stessa interfaccia e lo stesso modo di lavorare di [z]f. Le regole generali (principi, colori,
misure, testo, movimento, stati di un elemento) sono in `docs/core/DESIGN.md`, la parte
comune della suite; qui c'è solo ciò che è di [z]t. Componenti già fatti
(tabella, barra laterale, anteprima, menu, avvisi, conferma sul posto) si usano come in [z]f.

Le scelte di Zyruel, con il motivo, sono in `locale/scelte-design.md`, sezione "[z]t"; ciò che è
segnato *Proposta* non è ancora deciso e si guarda a schermo nella sua fase. Cosa si può leggere e
quanto costa: `docs/z-t/ARCHITETTURA.md`.

---

## 1. Perché [z]t

Fa ciò che serve del task manager di Windows (processi, prestazioni, app di avvio, dettagli e
servizi) e toglie i suoi quattro fastidi:

- **si apre subito**, con l'elenco pieno al primo frame (§8);
- **l'elenco non salta** sotto il mouse (§4, "Ordine fermo");
- **dice chi tiene aperto un file**, e quali file tiene aperti un processo (§6);
- **si trova tutto**: digitare filtra, filtro per colonna, gruppi, come in [z]f.

---

## 2. Eccezioni ai principi

- **Zero CPU a riposo** (`docs/core/DESIGN.md` §1.4): [z]t legge i processi una volta al secondo e
  ridisegna ciò che è cambiato, perché i numeri vivi sono la sua funzione. Solo con la finestra
  visibile: ridotta a icona non legge niente, e al ripristino legge subito. *Proposta.*
- **Mai interrompere** (§1.7): resta. Chiudere un processo non chiede niente in una finestra: la
  conferma è sul posto (§5). L'unica finestra è quella di Windows per i diritti di amministratore
  (UAC), solo quando li si chiede (§5, "Diritti"): è una conferma della shell, già tra le
  eccezioni.

---

## 3. La finestra

```text
┌──────────────────┬────────────────────────────────────────────────────┬─────────────────┐
│ [z]t          ⚙  │ Nome                  PID   CPU ↓  Memoria    I/O  │ ▣ vivaldi.exe   │
│                  │ ▣ vivaldi.exe       27404   4,2   233,4 MB  39 KB/s│ Vivaldi         │
│ Processi     272 │ ▣ claude.exe        21448   0,6   645,8 MB         │ C:\Program Fil… │
│ Servizi      131 │ ▣ MsMpEng.exe        5488   0,4   424,1 MB         │                 │
│ App di avvio  15 │ ▣ powershell.exe    25060   0,6    48,0 MB   2 KB/s│ CPU        4,2% │
│ Prestazioni      │ ▣ svchost.exe        4440   0,1    12,3 MB 334 KB/s│ Memoria  233 MB │
│                  │ …                                                  │ Avviato   09:12 │
│                  │                                                    │ Padre explorer… │
│ CPU         6%   │                                                    │ Riga di comando │
│ ▬▬               │                                                    │ "C:\Program…"   │
│ Memoria  13/31 GB│                                                    │                 │
│ ▬▬▬▬▬▬           │                                                    │ File aperti   … │
│ I/O     0,4 MB/s │                                                    │                 │
│ Rete    12 KB/s  │                                                    │                 │
├──────────────────┴────────────────────────────────────────────────────┴─────────────────┤
│ Chiesto a vivaldi.exe di chiudersi    272 processi · 1 selezionato   ⌕ Cerca…   🛡       │
└──────────────────────────────────────────────────────────────────────────────────────────┘
```

- **Barra del titolo:** il nome, ⚙ (opzioni) e i pulsanti di sistema, come la cornice di [z]f;
  niente schede. *Proposta.*
- **Barra laterale** (scelta di Zyruel): le parti di [z]t come voci, con il conteggio in `C_DIM`
  a destra: Processi, Servizi (quelli avviati), App di avvio (quelle accese), Prestazioni. In fondo
  i totali, sempre visibili, con la barra d'uso delle unità di [z]f: CPU, Memoria (in uso su
  totale), I/O, Rete. Un clic su un totale apre Prestazioni. *Proposta: ordine delle voci, totali.*
- **Tabella** al centro: la parte scelta (§4 per i processi, §7 per le altre).
- **Pannello di dettaglio** a destra, come l'anteprima di [z]f (Alt+P lo apre e lo chiude, bordo
  trascinabile): la riga che ha il cursore (§6).
- **Barra in fondo**, come quella di [z]f, da destra: lo scudo dei diritti (§5), il filtro, i
  contatori ("272 processi · 1 selezionato"); a sinistra gli avvisi. *Proposta.*
- **Una finestra sola:** aprire [z]t con [z]t già aperto porta davanti quella che c'è. *Proposta.*

---

## 4. Processi

Una tabella piatta, con i gruppi (scelta di Zyruel; l'albero padre-figli no). È anche la scheda
"Dettagli" del task manager di Windows: le sue informazioni sono colonne.

- **Colonne** (menu delle colonne come in [z]f): Nome (icona dell'exe e nome del file), PID, CPU,
  Memoria, I/O si vedono di predefinito; Descrizione (dalla versione dell'exe), Utente, Riga di
  comando, Percorso, Avviato, Thread, Handle, Priorità, Commit, Connessioni, Servizi (quelli che il
  processo ospita) si scelgono. *Proposta.*
- **Valori:**
  - CPU in % di tutti i processori, con un decimale ("4,2"); Memoria il working set privato
    (la colonna "Memoria" di Windows), in MB con un decimale; I/O letture più scritture al secondo
    (file, anche dalla cache e dalla rete), in KB/s o MB/s;
  - numeri a destra (`docs/core/DESIGN.md` §4); uno zero si scrive vuoto, così l'occhio va su chi
    consuma. *Proposta.*
- **Un processo che non si può aprire** (servizi, csrss, dwm…; `ARCHITETTURA.md`) ha comunque
  nome, PID, CPU, Memoria, I/O e percorso; le celle che non si leggono restano vuote e il tooltip
  dice "Accesso negato · 🛡 per i diritti di amministratore". *Proposta.*
- **Ordine fermo** (scelta di Zyruel): ordinata per una colonna che cambia (CPU, Memoria, I/O), con
  il mouse sulla tabella o un menu aperto da lì i numeri cambiano ma le righe restano al loro
  posto; si riordina quando il mouse esce dalla tabella o con un clic sull'intestazione.
  - mentre l'ordine è fermo, un processo nuovo va in fondo e uno finito resta in `C_FAINT` fino al
    riordino: niente si sposta sotto il mouse. *Proposta*;
  - selezione e cursore seguono il processo, non la posizione; con la tastiera l'ordine si ferma
    anche per qualche secondo dopo una freccia. *Proposta*;
  - una riga nuova entra con la dissolvenza leggera; una che sparisce va via di colpo (§5 di
    `docs/core/DESIGN.md`).
- **Ordine predefinito:** CPU, dal più alto, senza gruppi. *Proposta.*
- **Gruppi** (Raggruppa per…, come in [z]f): App (stesso exe: "vivaldi.exe · 14"), Utente, Tipo
  (App con finestre, In background, Servizi). L'intestazione del gruppo ha i totali nelle colonne
  dei numeri. *Proposta: i valori e i totali.*
- **Filtro:** digitare filtra subito per nome, descrizione e PID; filtro per colonna su Utente,
  Tipo, Priorità e sulle fasce di CPU e Memoria, con il menu del filtro di [z]f. *Proposta.*
- **Tooltip** di una riga: percorso, descrizione, riga di comando, utente, avvio, padre.

---

## 5. Azioni sui processi

Dal menu del tasto destro, dalle scorciatoie (`kShortcuts`) e da "Vai a", sulle righe selezionate.

- **Chiudi** (Canc), prima gentile poi forzata (scelta di Zyruel):
  - il primo Canc chiede alle finestre del processo di chiudersi, come un clic sulla loro ×:
    l'app può chiedere di salvare. Avviso "Chiesto a vivaldi.exe di chiudersi";
  - se dopo `CLOSE_WAIT` (2 s) il processo è vivo, o non ha finestre, la riga passa alla **conferma sul
    posto** del cestino dei preferiti: "Terminare?" in `C_ERR`; il secondo Canc lo termina
    ("vivaldi.exe terminato"). Uscendo dalla riga, con un altro tasto o con Esc la conferma si
    annulla. *Proposta: il tempo e le parole;*
  - **Chiudi l'albero:** il processo con tutti quelli nati da lui, con la stessa conferma.
- **Sospendi e Riprendi:** un processo sospeso ha CPU vuota e "Sospeso" in `C_DIM` nella colonna
  CPU. *Proposta: l'aspetto.*
- **Priorità** (sottomenu a scelta sola: Alta, Sopra la norma, Normale, Sotto la norma, Bassa) e
  **Affinità** (sottomenu con un processore per voce, voci a spunta che non chiudono il menu),
  **Modalità efficienza** (a spunta). Tempo reale non c'è. *Proposta.*
- **Apri percorso** (scelta di Zyruel): la cartella dell'exe con l'exe selezionato, nel file
  explorer predefinito di Windows: [z]f se è attivo "[z]f al posto di Explorer", altrimenti Esplora
  file.
- **Copia** (Ctrl+C): le righe selezionate come testo, con le colonne che si vedono. *Proposta.*
- **Un'azione che non riesce** (processo di un altro utente, elevato, protetto) dà l'errore con
  `notice`: "Accesso negato a csrss.exe"; niente finestre.
- **Diritti** (scelta di Zyruel: su richiesta): [z]t parte senza diritti di amministratore. Lo
  scudo 🛡 nella barra in fondo, in `C_DIM`, apre la richiesta di Windows e riapre [z]t con i
  diritti, nella stessa parte e con lo stesso filtro; con i diritti lo scudo è in `C_ACCENT` e non
  fa niente. Anche nel menu ("Riavvia come amministratore"). *Proposta: lo scudo e dove sta.*

---

## 6. Pannello di dettaglio e file aperti

- **Dettaglio** della riga col cursore, come l'anteprima di [z]f: icona grande, nome, descrizione,
  percorso (collegamento: Apri percorso), riga di comando, utente, avvio, padre e figli
  (collegamenti: portano il cursore lì), CPU e Memoria degli ultimi 60 secondi in piccolo, servizi
  ospitati, connessioni, **file aperti**. *Proposta.*
- **File aperti da un processo:** i file su disco che tiene aperti, letti a richiesta (si apre la
  sezione), solo per i processi dell'utente senza i diritti.
- **Chi tiene aperto un file:** un percorso scritto nel filtro, o un file trascinato su [z]t (anche
  da [z]f), mostra i processi che lo tengono aperto, con la conferma sul posto per chiuderli.
  *Proposta: come si chiede.*

---

## 7. Servizi, App di avvio, Prestazioni

Fasi dopo i processi; ognuna rilegge questo paragrafo e lo completa.

- **Servizi:** tabella con nome, descrizione, stato, avvio, PID (collegamento al processo);
  avvia, ferma, riavvia solo con i diritti, altrimenti l'avviso dice di prenderli (§5).
- **App di avvio:** tabella con nome, editore, dove sta (registro dell'utente, di tutti, cartella
  Esecuzione automatica), accesa o spenta; l'interruttore come quello delle opzioni di [z]f. Le voci
  di tutti gli utenti si cambiano solo con i diritti.
- **Prestazioni:** grafici degli ultimi 60 secondi di CPU (anche per processore), memoria, I/O dei
  dischi, rete, GPU; un componente nuovo del motore, con il suo design nella sua fase.

---

## 8. Tempi

- **Contenuto a schermo:** l'elenco pieno (nomi, PID, Memoria, I/O vuoto) nello stesso tempo di
  [z]f, 64–80 ms dall'avvio; la lettura dei processi costa 1 ms. *Proposta.*
- **CPU:** vuota al primo frame; la prima stima dopo una seconda lettura a 250 ms, poi ogni
  secondo. *Proposta.*
- **Icone:** arrivano su un thread con la dissolvenza delle icone di [z]f; lo spazio è fisso, niente
  si sposta. *Proposta.*
- **Aggiornamento al secondo:** lettura e differenze sul thread entro 2 ms, lavoro del thread
  dell'interfaccia entro 0,5 ms, frame sotto 1 ms con 300 righe (riferimento: il frame di [z]f, 0,10
  ms). *Proposta.*
