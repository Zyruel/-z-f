# Idee per [z]f

Cose venute in mente, non ancora decise né in programma. Per ognuna: da dove viene, cosa
servirebbe, cosa la frena rispetto ai principi di `CLAUDE.md`. Quando un'idea diventa lavoro
diventa un prompt in `prompt/` e si toglie da qui. Le piccole correzioni sono in
`da-sistemare.md`, le prove a mano in `prove\da-verificare.md`.

## Interfaccia

Le tre idee che seguono vengono dalla revisione di design del 27/11 (dopo la 1.0.0-beta.7); le
correzioni piccole della stessa revisione sono in `da-sistemare.md`.

### Il pannello delle opzioni dalla tastiera (novembre 2026)

Nel pannello funzionano solo Esc, ↑↓, PagSu/PagGiù e la ricerca (`optionsKey`): un interruttore o
un selettore si cambia solo col mouse, mentre il resto di [z]f si usa tutto da tastiera.

- **Cosa servirebbe:** un controllo attivo (indice nell'elenco `OP.hits`, senza titolo e piede),
  Tab / Shift+Tab per spostarlo, Spazio o Invio per cambiarlo, ← → sui selettori, un contorno
  `C_SEL_EDGE` sul controllo attivo (lo stesso colore del cursore della lista), e lo scorrimento
  che lo tiene in vista. Le lettere restano alla ricerca.
- **Frena:** oggi ogni tasto che non è di navigazione va alla ricerca: Spazio e Tab andrebbero
  tolti alla casella. Poco codice, ma un comportamento nuovo da scrivere in DESIGN §8.

### Colonne vicine al nome nelle finestre larghe (novembre 2026)

A finestra ingrandita su uno schermo da 2560 px, i nomi stanno a sinistra e Data modifica e
Dimensione all'estremo destro: fra "esempio.cpp" e "22 B" ci sono circa 2.000 px vuoti, e si
segue la riga con l'occhio per capire quale data è di quale file. La riga sotto il mouse aiuta, ma
una voce alla volta.

- **Cosa servirebbe:** la colonna Nome larga quanto il nome più lungo visibile, con un massimo, e
  le altre colonne subito dopo (lo spazio in più a destra resta vuoto); oppure una fascia
  leggerissima a righe alterne, solo oltre una certa larghezza.
- **Frena:** la colonna Nome che cambia larghezza da una cartella all'altra fa saltare le colonne
  a ogni cambio; misurare il nome più lungo costa `textWidth` su tutte le voci (da misurare con
  le cartelle grandi). Le righe alterne sono decorazione, che DESIGN §1.5 chiede di evitare.

### Cartella vuota e filtro senza risultati: cosa fare (novembre 2026)

"Cartella vuota" e "Nessun risultato per il filtro" dicono bene lo stato, in `C_FAINT` in alto a
sinistra (`render.cpp`). Potrebbero dire anche cosa si può fare: "Nessun risultato per «zzq» · Esc
toglie il filtro", "Cartella vuota · Ctrl+Shift+N per una nuova cartella".

- **Cosa servirebbe:** solo i testi, con le scorciatoie prese da `shortcutsOf` (non scritte a
  mano).
- **Frena:** DESIGN §1.5 ("poco testo"): chi usa [z]f ogni giorno lo sa già, e il testo in più si
  vede in ogni cartella vuota. È una scelta di Zyruel.

### Alt da solo: la strada non presa (novembre 2026, revisione prima della 1.0.0-beta.10)

- **Lasciare che Alt da solo entri nella modalità menu di Windows** (`SC_KEYMENU`), il
  comportamento standard delle finestre senza barra dei menu, togliendo solo dal registro il
  "messaggio lento 0x0105", che è tempo dell'utente. Non scelta da Zyruel il 30/11: Alt non passa
  più a `DefWindowProc`, come F10 (`ARCHITETTURA.md`, "Menu e comandi della shell"; fatto nel
  prompt 008). Motivo proposto da Claude, da confermare: i tasti dopo Alt arrivano subito a [z]f.

### File tra i preferiti: le strade non prese (30/11/2026, prompt 012)

Scelte di Zyruel il 30/11 (DESIGN §7, "Barra laterale"), con i motivi confermati da lui. Non
scelti:
- **Clic centrale e Ctrl+clic su un preferito-file che lo aprono come il clic:** più semplice da
  ricordare, ma il gesto "nuova scheda" su un file non farebbe niente di diverso. Scelta: la
  cartella che lo contiene in una nuova scheda, con il file selezionato ("nuova scheda" vuol dire
  la stessa cosa ovunque).
- **Menu del preferito-file con solo Apri:** più corto, ma la cartella del file resterebbe solo al
  clic centrale. Scelta: anche "Apri percorso file", come per i collegamenti nella lista.
- **Trascinati sui preferiti, solo le cartelle come prima:** i file solo dal menu della lista.
  Scelta: file e cartelle, come dal menu.

### Tema scelto a mano già alla comparsa della finestra: la correzione non fatta (novembre 2026, prompt 010)

Un tema scelto a mano diverso da quello di Windows arriva con `impostazioni.txt` dopo
`ShowWindow`: per 20–30 ms fondo GDI e cornice sono dell'altro tema (`ARCHITETTURA.md`, "Tema").
Con le animazioni di Windows accese non si vede (`prove\tema-avvio.cpp`); Zyruel il 30/11 ha
scelto di non correggerlo ora. Motivo proposto da Claude, da confermare: il lampo non si vede.

- **Aspettare `impostazioni.txt` prima di `ShowWindow`:** il thread veloce dell'avvio, appena letto
  il file, dà il tema con un evento; il thread UI lo aspetta un tempo massimo e poi applica il
  tema come prima della finestra. Costo stimato sotto 1 ms sul contenuto visibile (la lettura parte
  subito prima, in `sideStartFast`), da misurare con `prove\avvio.bat` a giri alternati.
- **Far partire il thread veloce prima di `CreateWindowEx`:** la lettura corre insieme alla
  creazione della finestra e l'attesa sarebbe quasi sempre zero, ma il thread deve aspettare la
  finestra per consegnare il resto: più codice nell'avvio.
- Resta il caso del disco lento: se il file arriva dopo l'attesa di 100 ms del primo frame, il
  primo frame è nell'altro tema, e nessuna delle due lo toglie.

### Segnalare un problema su GitHub da [z]f (Zyruel, 02/12/2026)

Un pulsante piccolo a forma di insetto, fisso in basso a sinistra nella barra laterale, che apre un
modulo per scrivere una issue su GitHub, con la possibilità di allegare un'immagine. Fatti
verificati il 02/12 sulla documentazione di GitHub:
[creare una issue dall'indirizzo](https://docs.github.com/en/issues/tracking-your-work-with-issues/using-issues/creating-an-issue)
accetta `title`, `body`, `labels` e `template`, senza allegati;
[l'API delle issue](https://docs.github.com/en/rest/issues/issues#create-an-issue) vuole un token
e il corpo è solo testo, senza un modo per caricare immagini (pagina letta solo in parte: da
verificare che non ci sia altrove); il
[device flow](https://docs.github.com/en/apps/oauth-apps/building-oauth-apps/authorizing-oauth-apps)
chiede solo il `client_id`, senza segreto.

- **A. Il pannello prepara, il browser invia (proposta di Claude):** un pannello sovrapposto
  (`panelEnter`/`drawPanel`, `TextField` per titolo e descrizione), con "allega uno screenshot di
  [z]f" e la sua anteprima. "Apri su GitHub" apre con `shellOpenStart` la pagina della issue nuova
  già compilata (versione, Windows, ultime righe di `z-f-log.txt`), mette lo screenshot negli
  appunti e avvisa con `notice()` di incollarlo con Ctrl+V. Niente token né rete nuova; l'utente
  deve avere un account GitHub ed essere entrato nel browser. Da verificare: il limite di
  lunghezza dell'indirizzo (qualche migliaio di caratteri), che obbliga a tagliare il log.
- **B. Tutto dentro [z]f:** accesso con il device flow, token salvato cifrato, issue creata con
  WinHTTP (c'è già, in `update.cpp`). Le immagini restano senza soluzione: senza un'API per gli
  allegati andrebbero caricate altrove, e l'utente non può scrivere in `Zyruel/-z-`. Il permesso
  `public_repo` dà lettura e scrittura del codice su tutti i repository pubblici dell'utente: è
  molto da chiedere per una segnalazione.
- **C. Un token di Zyruel dentro l'exe:** da escludere. Il programma è pubblico, il token si
  estrae e si usa per spam o altro.
- **Frena:** le issue sono pubbliche, e screenshot e log mostrano nomi di file e percorsi
  dell'utente: il pannello deve far vedere esattamente cosa parte, con lo screenshot spento
  all'inizio. È un elemento nuovo, da scrivere in DESIGN.md. Da verificare: se in fondo alla
  barra laterale c'è posto e se il font di icone di Windows ha un glifo a insetto.

### Il rettangolo che esclude un file arrivato dopo l'ultima voce (dicembre 2026, non scelta)

Rettangolo partito dallo spazio vuoto sotto l'ultima riga, e intanto un file nuovo arriva dopo
l'ultima voce: la sua riga finisce dentro il rettangolo disegnato e si seleziona. Zyruel ha scelto
di tenerlo così il 2/12 (DESIGN §7, "Rettangolo di selezione").

- **L'alternativa non scelta:** l'inizio resta attaccato all'ultima voce di prima, e la riga nuova
  resta fuori anche se il rettangolo la copre (dal ricontrollo del prompt 016).
- **Frena:** la selezione non corrisponderebbe più a ciò che il rettangolo copre a schermo, e
  servirebbe codice in più in `mqFollow` per ricordare da che lato della cella si è premuto.

### Cartelle e file mescolati nell'ordinamento (Zyruel, 02/12/2026)

Oggi le cartelle stanno sempre in cima, con ogni colonna e in tutti e due i versi
(`FileRows::less`, `columns.cpp`): il verso inverte l'ordine solo dentro le cartelle e dentro i
file.
Un'opzione per mescolarle servirebbe soprattutto con Data modifica: un elenco solo di ciò che è
cambiato da poco, cartelle comprese.

- **Cosa servirebbe:** un interruttore nel pannello delle opzioni, salvato in `impostazioni.txt`;
  il confronto di `FileRows::less` (`columns.cpp`, quello di `sortListing`) salta "cartelle sempre
  prima" quando è acceso. Lo stesso ordine nel contenuto di una cartella mostrato in anteprima
  (`preview.cpp`, "ordinato come la lista") e da ricontrollare con i gruppi (`tableGroupsBuild`).
- **Frena:** con Nome e Tipo mescolare serve a poco (le cartelle non hanno estensione); con
  Dimensione le cartelle di cui non si conosce ancora il totale valgono 0 e finirebbero tra i file
  vuoti. La data di una cartella cambia quando si aggiunge, toglie o rinomina qualcosa
  direttamente al suo interno, non quando si modifica un file o una sottocartella (da verificare
  su NTFS): in cima può non esserci la cartella dove si è lavorato davvero. Da
  decidere se l'opzione vale per tutte le colonne o solo per le date.

### L'interfaccia anche in inglese (Zyruel, 02/12/2026)

Oggi i testi dell'interfaccia sono in italiano e scritti direttamente nel codice (`CLAUDE.md`,
"Lingua"). Zyruel vorrebbe anche l'inglese e chiede quanto costa un sistema di traduzione e quanto
pesa su dimensione e velocità.

- **Cosa c'è già (contato il 02/12 con uno script sui sorgenti, a meno dei commenti; stima):**
  circa 920 testi dell'interfaccia, 750 diversi, 18.700 caratteri. Stanno soprattutto in
  `options.cpp` (199: opzioni e scorciatoie), `render.cpp` (184), `tooltip.cpp` (140),
  `fileops.cpp` (77), `menu.cpp` (61), `columns.cpp` (45). Le voci della shell arrivano già
  tradotte da Windows. Date, numeri e dimensioni sono all'italiana scritti a mano: `fmtDate`
  (`gg/mm/aaaa`) e `decimalComma` in `app.cpp`, `withThousands` (punto delle migliaia) in `core/draw.cpp`. Molte frasi
  sono composte a pezzi e concordano col genere ("file aggiunti", "cartelle aggiunte",
  `drag.cpp`); i nomi dei tasti sono italiani ("Invio", "Spazio", `options.cpp`); `driveKind` usa
  "le parole di Windows" in italiano.
- **Cosa servirebbe (Proposta):** una tabella dei testi compilata nell'exe, una riga per testo con
  un identificatore (`T(S_COPIA)` → `kTesti[lingua][S_COPIA]`); le frasi composte diventano
  modelli con i segnaposto e la forma singolare/plurale; date e numeri dal formato dell'utente
  (`GetLocaleInfoEx`, da verificare) o della lingua scelta. La lingua è quella dell'interfaccia di
  Windows (`GetUserDefaultUILanguage`), con un'opzione per cambiarla.
- **Peso e velocità (Deduzione):** circa 37 KB in più per lingua (18.700 caratteri in UTF-16)
  su un exe di 1,44 MB (`build\z-f.exe` del 02/12), cioè il 2–3%. A ogni testo si aggiunge
  la lettura di una casella in una tabella: non misurabile né all'avvio né nel frame. I file di
  lingua esterni (`.txt` letti all'avvio, aperti alle traduzioni della comunità) costerebbero
  invece una lettura dal disco prima del primo frame, contro il contenuto visibile a 64–80 ms.
- **Il costo vero è il lavoro, non il peso:** passare i 920 testi alla tabella, modulo per modulo;
  rifare le frasi composte; per sempre ogni testo nuovo in due lingue, con `/controllo` che lo
  verifica. Cambia una regola di `CLAUDE.md` (testi in italiano), quindi è da decidere. L'inglese
  è più corto dell'italiano e le colonne e i pannelli si adattano già al testo (da verificare
  con una prova a schermo); con altre lingue (il tedesco) i testi si allungano.
- **Strade alternative:** solo il README e le note dei rilasci in inglese, senza toccare
  l'interfaccia (costo piccolo, parla a chi trova [z]f su GitHub); oppure l'interfaccia solo in
  inglese, senza sistema di traduzione (un cambio solo, ma Zyruel perde l'italiano).
- **Da decidere con Zyruel:** se farlo; tabella compilata o file esterni (proposta di Claude:
  compilata, per leggerezza e avvio); se partire dal README in inglese.

### Le domande di da-sistemare: le strade non prese (2/12/2026)

Zyruel il 2/12 ha risposto alle domande ferme in `da-sistemare.md`; le scelte che cambiano il
codice sono lì, da fare, le altre in DESIGN e ARCHITETTURA. Motivi scelti da Zyruel tra quelli
proposti da Claude. Non scelti:

- **Glifo di un preferito non raggiungibile che scivola a sinistra quando entra il cestino**
  (com'era): un clic poco dopo l'arrivo armava "Togli?" invece del menu del glifo. Scelta: glifo
  fermo e cestino alla sua sinistra, perché niente si sposta sotto il mouse.
- **Indietro che seleziona la cartella lasciata solo se ci sta dentro, come Su:** meno codice, ma
  tornando da un preferito o da "Vai a" il cursore resterebbe sulla prima voce. Scelta: ogni passo
  della cronologia ricorda la sua voce, perché si riprende da dove si era.
- **F5 che lascia "fresche" le sottocartelle per un minuto:** F5 leggero, ma dopo F5 un totale
  vecchio. Scelta: F5 riconta le sottocartelle dirette, perché F5 deve mostrare il vero.
- **Avviso anche per una copia "nome (2)" solo fuori dalla parte visibile:** scelto di no, perché
  si trova scorrendo.
- **Pannello F12 che lascia passare hover e clic** (com'era), o anche il tooltip: scelto che non
  passi niente, come per gli altri pannelli sovrapposti.
- **Pannello F12 fermo sopra le barre della lista con l'anteprima in basso** (com'era): scelto che
  copra anche l'anteprima, perché serve leggere tutto.
- **Schede che si stringono sotto `TAB_MIN`, o che scorrono con la rotellina,** quando in una
  finestra al minimo non ci stanno: scelto di lasciare com'è, perché si allarga la finestra.
- **Lista e anteprima in Icone con un atlante solo** (com'era): niente memoria in più, ma
  miniature vuote quando la lista prende tutti i posti. Scelto un atlante per l'anteprima (+16 MB
  di memoria video), perché le miniature non devono mai restare vuote.
- **Soprannome dei preferiti:** il nome scritto a mano dopo il tab in `preferiti.txt` che vince
  anche per le cartelle (oggi lo sostituisce il nome di Windows). Zyruel il 2/12: "al momento" non
  si gestisce; servirebbe distinguere il soprannome dalla copia del nome di Windows che il file
  tiene per le unità lente, e un modo per scriverlo dall'interfaccia.
- **Ctrl+Shift+F (o Ctrl+Shift+N) con la rinomina di una voce nuova aperta che la conferma e crea
  la voce dopo** (4/12/2026, dalle prove di Claude): scelto da Zyruel di no, perché con una casella
  aperta la tastiera è sua, come in Explorer, e la seconda voce nascerebbe confermando un nome non
  scelto (motivo proposto da Claude, confermato).

### Le domande di da-sistemare: le strade non prese (10/12/2026)

Zyruel il 10/12 ha deciso tutte le voci da decidere di `da-sistemare.md`, ora in "Da correggere"
con il motivo (proposto da Claude, scelto da Zyruel). Non scelti:

- **I principi lasciati in due posti** (`CLAUDE.md` per chi scrive il codice, DESIGN §1 per
  l'interfaccia), o **in un posto solo ma in `CLAUDE.md`**, con DESIGN che rimanda lì. Scelto DESIGN
  §1, perché una cosa sta in un posto e DESIGN è il più completo ed è della suite.
- **Un thread che non parte lasciato senza avviso** (caso estremo, con handle o memoria esauriti):
  scelto un avviso comune, perché un'azione non deve sparire senza dire niente.
- **`schede.txt` bloccato oltre i 100 ms trattato come mancante** (com'è): scelto di non
  sovrascriverlo finché non si legge, perché la sessione salvata è un dato dell'utente.
- **L'esito di un lavoro nel riquadro attivo alla fine**, dove si sta guardando, cambiando DESIGN
  §7: scelto il riquadro che l'ha chiesto, perché l'avviso ha senso accanto alla sua cartella.
- **Riquadro stretto in Dettagli: `PANE_MIN_W` alzato da 340 a circa 450**, o lasciato com'è:
  scelto di nascondere da sole le colonne che non ci stanno, perché il nome deve restare
  leggibile e i riquadri stretti devono restare possibili (alzare il minimo allargava molto la
  finestra minima con più riquadri e non toccava il caso con un riquadro solo).
- **⚙ e il pulsante dei profili che attivano il riquadro sotto di loro** (com'è): scelto di no,
  perché sono della finestra.
- **La fila di schede di un riquadro non attivo che trascina la finestra senza attivarlo** (com'è,
  con un'eccezione in DESIGN): scelto che lo attivi, perché DESIGN dice "in qualunque punto".
- **I tasti laterali sopra la barra del titolo che navigano il riquadro attivo** (com'è): scelto
  il riquadro sotto il mouse, perché lo stesso tasto fa la stessa cosa ovunque.
- **Timer dell'anteprima e caratteri del Markdown lasciati della finestra, con un commento**
  (consigliato da Claude per l'effetto piccolo), o corretti solo i caratteri: scelto di farli di
  ogni riquadro, perché un riquadro non deve mai disturbare quello attivo.
- **Zip e Questo PC riletti a ogni attivazione del riquadro** (com'è): scelto che `watchRetry` li
  salti, perché si aggiornano già per altre vie.
- **Rotellina e Ctrl+rotellina ferme anche durante il rettangolo**, come con la scheda in mano:
  scelto di tenerle come eccezione scritta, perché servono ad allungare il rettangolo oltre la
  parte visibile.
- **Quello che ogni app rifà da sé lasciato all'app fino a [z]t** (prompt 084: `WM_APP_SETTINGS`
  ricevuto da `settingsFromOther`, `rowHeightNow` e la misura delle icone al cambio di DPI,
  l'elenco degli stati per finestra del motore in `winStateNew`), da spostare nel 071 quando [z]t
  ne avesse bisogno: scelto di spostarli nel motore subito, perché [z]t deve partire da un motore
  che non chiede di ricopiare codice di [z]f.

### "Vai a" esegue file e comandi: le strade non prese (Zyruel, 09/12/2026, prompt 054)

Deciso (Zyruel, 09/12): percorsi *e* comandi, cartella di lavoro la cartella aperta, riga "Esegui" in
cima. Non scelti o rimandati:
- **Solo percorsi di file:** meno codice, ma `notepad`, `cmd` e `calc` non funzionerebbero.
- **Come Windows (cartella di lavoro = profilo, nomi solo nel PATH):** identico a Esegui, meno utile
  in un file explorer.
- **Nessuna indicazione, Invio decide:** non si vede in anticipo cosa succede, e `notepad` può
  essere un comando o una cartella `Notepad++`.
- **Rimandato, non nel 054:** eseguire come amministratore (Ctrl+Maiusc+Invio, come Esegui); la
  cronologia dei comandi eseguiti; indirizzi e `shell:` (`https://…`, `shell:startup`,
  `ms-settings:`); un suggerimento nel campo vuoto ("Vai a una cartella o esegui…"); un nome come
  `git` o `code`, che sta anche nel PATH, mette la riga "Esegui" prima della cartella con lo stesso
  nome: se dà fastidio, per i nomi senza percorso la riga potrebbe andare dopo le cartelle trovate.
- **La voce col testo scritto sotto "Esegui:"** (9/12/2026, dalle prove del prompt 054): deciso da
  Zyruel di toglierla quando c'è "Esegui:" (motivo: meno rumore, icona della cartella sbagliata su un
  file). Non scelti: *lasciarla com'è* (nessuna modifica, ma due righe quasi uguali per ogni comando);
  *toglierla quando il testo non è una cartella*, anche senza "Esegui:" (con `notepad.ex` la lista
  resterebbe vuota invece dell'avviso "Percorso non trovato"; tocca un comportamento che c'era già).

## Operazioni sui file

### Copia nella stessa cartella: le strade non prese (30/11/2026, prompt 011)

Copiando un elemento nella sua stessa cartella la shell dice "la cartella di destinazione e quella
di origine coincidono" (Ignora o Annulla): Zyruel il 30/11 ha scelto il nome nuovo "nome (2)"
(prompt 011). Non scelti:

- **"nome - Copia", poi "nome - Copia (2)"**, come Esplora file in italiano. Motivo della scelta
  non detto.
- **Nome nuovo anche incollando da un'altra cartella** dove c'è già lo stesso nome (oggi la
  finestra della shell a tre scelte, che permette di sostituire), o anche per lo spostamento:
  proposta di Claude tenerla, non chiesta a Zyruel.
- **Un nome che finisce già con " (2)" diventa " (2) (2)"** invece di " (3)": il più semplice, ma
  ogni copia di una copia allunga il nome. Zyruel il 30/11 ha scelto " (3)", "come Windows".

## Finestre

### Riquadri affiancati (era: cartelle affiancate, fino a 4 liste; Zyruel, 30/11/2026)

Due cartelle una accanto all'altra (o una sotto l'altra), fino a quattro.

- **Cosa servirebbe:** la base c'è: `ListPane` e `PaneScope` (`app.h`) fanno già dell'anteprima di
  una cartella una seconda lista con le sue voci, filtro e tastiera. Andrebbero generalizzati a N
  liste vere, ognuna con la sua cartella, cronologia e barra del percorso (oggi `crumbs.cpp` è
  legata a `CB`, lo stesso nodo di "Navigazione dentro l'anteprima"); la lista attiva riceve
  tastiera e comandi (Incolla, Nuova cartella); il trascinamento tra due liste è una copia o uno
  spostamento già gestito da `drag.cpp`.
- **Frena:** è il lavoro più grande dell'elenco: una lista attiva al posto di "la" lista tocca
  quasi ogni modulo che usa `A`, e va deciso in DESIGN.md come si vede quale lista è attiva, come
  si dividono e si richiudono, cosa succede alle schede (una fila per lista o una per finestra) e
  all'anteprima. Memoria: una `Listing` e le sue icone per lista, nessun device in più. Prima un
  piano in più fasi e le scelte di design con Zyruel.
- **Scelte (prompt 028, 4/12/2026):** diventata "Riquadri affiancati", costruita nei prompt
  039–044 (`DESIGN.md` §7, "Riquadri"; data e motivo delle scelte in `locale/scelte-design.md`).
  Strade non prese:
  - **Disposizioni fisse** (1, 2 affiancate, 2 una sopra l'altra, 3 con una grande, 2×2, come le
    zone del desktop), o solo 1, 2 e 4: l'idea di partenza di Zyruel, superata dalla sua risposta
    ("affiancare finestre finché lo reputa necessario").
  - **Al massimo 4 riquadri:** più semplice da provare, ma può non bastare su un monitor grande.
  - **Una scheda come disposizione intera** (la fila resta una nella barra del titolo, ogni scheda
    tiene i suoi riquadri), o una fila sola che mostra le schede del riquadro attivo: niente righe
    in più, ma lo screenshot di esempio di Zyruel ha una fila per riquadro.
  - **Barra del titolo a parte**, larga quanto la finestra, sopra le file dei riquadri: più facile
    da trascinare, ma una riga in più.
  - **Una sola riga del percorso, del riquadro attivo:** meno spazio, ma non si vedono le cartelle
    degli altri.
- **Schede del primo riquadro allineate (prompt 047, 9/12/2026):** Zyruel ha scelto il blocco ⚙,
  profili e ▯ in alto a sinistra, sopra la barra laterale e indipendente da lei, e la regola
  sempre (DESIGN §7, "Riquadri", "Composizione"). Strade non prese:
  - **⚙ e profili a destra, prima di – □ ×:** schede allineate, ma i pulsanti lontani dalla barra
    laterale, in uno spazio che oggi serve a trascinare la finestra.
  - **Il blocco in una fila a sé:** sempre allineato e indipendente da tutto, ma un'altezza in più
    sempre occupata.
  - **Barra laterale mai più stretta del blocco** (al posto di sparire resta una colonna larga
    quanto lui): schede sempre allineate, anche a barra nascosta, ma ▯ non nasconderebbe più del
    tutto la barra.
  - **Solo con più riquadri:** la finestra con un riquadro solo resta com'è, ma le schede si
    spostano quando si divide o si richiude e le regole sono due.
  - **Riquadro attivo segnato da un contorno** (si confonde con la destinazione di un
    trascinamento) **o dagli altri più tenui** (meno leggibili proprio quando si confrontano).
  - **Un'anteprima per la finestra** che segue il riquadro attivo: Zyruel vuole il corpo più la sua
    anteprima.
  - **Profili con le sole schede:** la disposizione andrebbe rifatta a mano.
  - **Dividere solo con i comandi**, senza trascinare una scheda: Zyruel vuole anche il
    trascinamento.
  - **Un puntatore al riquadro attivo in ogni accesso** (prompt 028, 4/12/2026; Proposta di
    Claude): il più esplicito, ma circa 1900 righe da cambiare sui 4052 accessi `A.` in 31 file.
    Scelto: il riquadro attivo nei campi di `App`, gli altri scambiati con `PaneOn` (ARCHITETTURA,
    "Riquadri").
  - **Scheda trascinata** (prompt 043, 8/12/2026; Zyruel ha deciso che si trascina e il 9/12 che,
    rilasciata fuori dalla finestra, ne apre una nuova; il resto è di Claude): la finestra nuova
    riceve solo il percorso, non selezione, filtro e cronologia (alternativa non presa: passare lo
    stato intero della scheda tra finestre, thread diversi, molto più lavoro). Non presi: riordino con le schede che scorrono a ogni movimento (più disegno, più stato; ora una
    linea d'inserimento e lo spostamento al rilascio); passare a un riquadro rilasciando sul suo
    corpo (al centro non succede niente, solo le file e i bordi); dividere solo a destra e in basso
    (come i comandi: a sinistra e sopra il riquadro nuovo nasce dove si rilascia).
  - **Guide della scheda trascinata** (prompt 048, 9/12/2026; Zyruel ha scelto la croce al centro
    di ogni riquadro con "sposta qui", la guida in accento al 60% e niente area del riquadro nuovo,
    per una funzione chiara e non ridondante). Non presi: bande visibili lungo i bordi di ogni
    riquadro (la fascia di prima, resa visibile: più movimento per arrivarci); la croce solo nel
    riquadro sotto il mouse (meno rumore, ma non si vede dove si può rilasciare negli altri); colore
    `C_MARQUEE` più pieno (un colore nuovo); l'area del riquadro nuovo sotto la guida (ridondante
    con la guida); tenere anche la fascia lungo i bordi insieme alla croce (due modi per la stessa
    cosa). La guida al centro sostituisce il "passare a un riquadro rilasciando sul suo corpo" non
    preso nel prompt 043, ma solo sopra la guida.
  - **Scorciatoie per dividere** (prompt 041, 8/12/2026; scelte Alt+Shift+→ e ↓): Ctrl+\ e
    Ctrl+Shift+\ (come "Dividi editor" di VS Code, con una mano sola, ma il tasto non dice la
    direzione); Ctrl+Shift+D e Ctrl+Shift+E (E non ricorda "in basso", e Ctrl+D è accanto).
  - **Osservatori e miniature dei riquadri non attivi** (prompt 042, 8/12/2026; Claude, da
    confermare): un osservatore per la scheda attiva di ogni riquadro, e due atlanti per finestra
    condivisi (non uno per riquadro: 64 MB sulla scheda video ciascuno e un'altra texture nello
    shader). Non prese: aggiornare i riquadri non attivi solo all'attivazione (la cartella
    resterebbe vecchia a occhio); una coda di totali delle cartelle e una dei collegamenti per
    riquadro (una per finestra, che segue il riquadro attivo: i totali e le destinazioni dei
    riquadri non attivi arrivano quando li si attiva; da rivedere se un riquadro in Dettagli con i
    totali acceso accanto a un altro lo rende lento).
  - **Avviso di un riquadro non attivo nella barra del riquadro attivo** (prove del prompt 042,
    8/12/2026; scelto da Zyruel: nella barra del riquadro da cui viene): costo zero, ma un avviso
    su un altro riquadro si legge come se riguardasse quello attivo.
  - **Osservatore perso che riparte solo all'attivazione del riquadro** (prove del prompt 042,
    8/12/2026; scelto da Zyruel: riparte quando l'unità torna): costo zero, ma una lista visibile
    resta vecchia senza dirlo.

### Aprire due file in un programma di confronto (Zyruel, 08/12/2026)

Nel confronto tra cartelle (prompt 045), un file diverso dai due lati si apre nel programma di
confronto che l'utente usa (WinMerge, Beyond Compare, `code --diff`…), con i due percorsi come
argomenti. Fuori dal confronto, lo stesso comando su due file selezionati.

- **Cosa servirebbe:** un'impostazione con il comando e il segnaposto dei due percorsi (vuota =
  voce nascosta); una voce di menu sul file diverso, e forse il doppio clic quando il confronto è
  acceso; l'avvio su un thread come `shellOpenStart`, con un `notice()` se il programma non parte.
- **Frena:** nessuna dipendenza nostra, ma un'impostazione da scrivere a mano; da decidere in 045
  se il doppio clic apre il file del lato cliccato (come oggi) o il confronto. I file dentro uno
  zip andrebbero prima estratti (`zipJobStart`). Proposta di Claude, da confermare.

### I preferiti come launcher, da un'icona fissa nell'area di notifica (Zyruel, 02/12/2026)

Un'icona di [z]f sempre presente nell'area di notifica (la system tray, vicino all'orologio): un
clic apre un menu con i preferiti, e scegliere una voce apre la cartella in [z]f o avvia il file o
il programma. L'esempio che Zyruel ha mostrato (uno screenshot) è il menu di un launcher: programmi,
cartelle, voci con un sottomenu (gruppi di voci), poi "Configurazione…" e "Chiudi".

- **Cosa c'è già (verificato il 02/12 nel codice e in `ARCHITETTURA.md`):** i preferiti tengono
  cartelle e file (`preferiti.txt`, `SideItem::file`, prompt 012), quindi anche gli exe e i
  collegamenti; aprire un file con la sua app è `shellOpenStart`. Il menu nostro (`menuAdd`,
  `menuPlace`) non ha sottomenu: quelli che ci sono vengono dalle estensioni della shell
  (`shell.cpp`). I preferiti sono un elenco piatto, senza gruppi.
- **Cosa servirebbe:** un'icona con `Shell_NotifyIcon` (non usata finora in [z]f) tenuta da un
  processo che resta acceso anche senza finestre aperte; il menu dell'icona, disegnato col nostro
  menu in una finestra senza cornice (coerente con DESIGN.md) o con un menu di Windows
  (`TrackPopupMenu`, già usato in `chrome.cpp`: più semplice, ma fuori dal nostro stile); per
  avvicinarsi all'esempio, i gruppi di preferiti (cartelle di preferiti, mostrate come sottomenu
  qui e come voci richiudibili nella barra laterale) e un modo di aprirli all'avvio di Windows.
- **Frena:** il principio della leggerezza: un processo sempre acceso è proprio quello che [z]f
  evita (Deduzione: una finestra oggi pesa circa 75 MB per il device Direct3D, un processo con
  la sola icona e un menu di Windows ne peserebbe molto meno, da misurare). Si lega a "Tutte le
  finestre in un solo processo" qui sotto: con un processo solo, l'icona sarebbe naturalmente sua.
  I gruppi di preferiti sono un cambio di formato di `preferiti.txt` e della barra laterale, da
  decidere con Zyruel prima. Elementi nuovi (icona, menu dell'icona, gruppi) da scrivere in
  DESIGN.md.
- **Scelte (prompt 031, 9/12/2026):** icona e menu in `DESIGN.md` §7 ("Launcher", prima in §10), costruiti
  nei prompt 055–057, i gruppi in 058 (design); misure in `ARCHITETTURA.md` (processo con la sola
  icona: 1,5 MB di privata; primo frame a freddo con WARP: 33–42 ms); data e motivo in
  `locale/scelte-design.md`. Strade non prese:
  - **Il processo unico resta acceso senza finestre**, con l'icona e il menu suoi: un processo solo,
    ma tiene device e cache (circa 52 MB di privata e 25 sulla GPU, misurati il 3/12 con un device e
    una finestra; il peso senza finestre non è misurato) o li ricrea al clic (143–167 ms il device);
    cambia la regola "il processo finisce con l'ultima finestra", `schede.txt` e gli aggiornamenti.
    Scelto da Zyruel: il processo leggero a parte.
  - **L'icona solo mentre [z]f ha finestre:** costo zero, ma non è un launcher.
  - **Il menu di Windows** (`TrackPopupMenu`, già usato in `chrome.cpp`): istantaneo (31 ms per 18
    voci con le icone della shell), sottomenu e tastiera pronti, ma l'aspetto è di Windows e il
    tema segue Windows, non quello di [z]f. Scelto da Zyruel: il nostro menu, disegnato da [z]f; il
    primo disegno a freddo (33–42 ms con WARP, 157–207 con la GPU) non è un problema con WARP.
  - **Un device Direct3D nel processo leggero** per disegnare il menu da sé: 52 MB di privata e 25
    sulla GPU, contro 1,5 MB, e 157–207 ms al primo clic.
  - **I gruppi di preferiti prima del menu** (l'ordine del prompt 031): più lavoro prima di vedere
    un launcher. Scelto da Zyruel: menu piatto prima, gruppi poi.
  - **Il processo del menu che diventa il principale** (prompt 055, 9/12/2026): con [z]f spento, una
    scelta che apre una finestra la aprirebbe nello stesso processo (WARP, senza passare dall'avvio
    ibrido), invece di avviare un [z]f normale e uscire. Un avvio in meno (circa 48 ms di un processo
    che parte), ma un secondo percorso di avvio da tenere e la GPU da caricare dopo il menu. Scelto da
    Zyruel: il processo normale (A).
  - **Niente gruppi** e **niente avvio con Windows** (solo la cartella Esecuzione automatica di
    Windows): non scelti.
  - **L'icona che esce dopo i tentativi** (prompt 057, 10/12/2026): dopo un minuto senza area di
    notifica il processo finisce, nessun processo inutile, ma con un Explorer lento l'icona manca
    fino al prossimo accesso. Scelto da Zyruel: restare viva aspettando `TaskbarCreated`.
  - **Riscrivere la voce `Run` se [z]f si sposta** (prompt 057, 10/12/2026): al primo avvio, se la voce
    è accesa con un altro percorso, la si riscrive. Costa una lettura del registro in più all'avvio
    (da misurare), e due copie di [z]f se la contenderebbero a ogni avvio. Scelto da Zyruel: lasciare
    il clic sull'interruttore, perché una copia in un'altra cartella non deve prendere la voce.
  - **Voci fisse solo "Configurazione…" e "Chiudi"** (l'esempio di Zyruel): non scelte, c'è anche
    "Nuova finestra" e la parola è "Opzioni…" come nel resto di [z]f.

### Tutte le finestre in un solo processo, con i profili (novembre 2026, dopo la 1.0.0-beta.5)

Oggi ogni finestra è un processo con il suo device Direct3D: circa 75 MB di memoria privata a
finestra, quasi tutti del driver della GPU (`ARCHITETTURA.md`, misure della memoria). Zyruel
preferisce lavorare con tutto in una finestra e con una gestione dei profili: i profili ci sono
dal prompt 013 (le schede di una finestra; sezione qui sotto), e con un processo solo potrebbero
tenere tutte le finestre.

- **Cosa servirebbe:** lo stesso device per tutte le finestre, ognuna con la sua swapchain. Un
  processo con un device per finestra risparmierebbe poco, se la memoria del driver è per device.
  **Misurato (Verificato, 3/12/2026, prompt 029, `prove\device-misura.cpp`; numeri in
  `ARCHITETTURA.md`, misure della memoria):** la memoria del driver è soprattutto per processo,
  non per device. In un processo che ha già un device, un secondo device con la sua finestra
  costa circa 13 MB di privata, 25 MB sulla GPU e 10 thread, e si crea in 33–48 ms. Una seconda
  swapchain sullo stesso device costa solo i suoi buffer (12,5 MB sulla GPU a 1600×1000, niente
  di privata) e si crea in 1–2 ms. *Deduzione:* oggi una finestra in più è un processo intero
  (circa 75 MB di privata); in un processo solo costerebbe circa 13 MB con un device per
  finestra, poco più dei buffer della swapchain con il device comune. Il grosso del risparmio
  viene già dal processo unico; il device comune toglie ancora i 13 MB e i 10 thread. Poi
  lo stato di ogni finestra (`A`, `G` e gli `static` dei moduli) separato, per esempio un thread
  per finestra con `thread_local`, e le cache di icone e miniature condivise.
- **Frena:** un crash chiuderebbe tutte le finestre (si attenua riaprendole con le schede,
  `tabsSerialize`), e con `thread_local` un thread di lavoro che legge `A` troverebbe una copia
  vuota senza che nessuno se ne accorga. Ristrutturazione grande.
- **Scelte (prompt 030, 3/12/2026):** costruito nei prompt 032–038 (`DESIGN.md` §7, "Più
  finestre" e "Finestre riaperte"; il codice in `ARCHITETTURA.md`, "Stato della finestra"; data e
  motivo delle scelte in `locale/scelte-design.md`). Strade non prese:
  - **Un thread UI per tutte le finestre** (la riserva, se la prima fase dice che `thread_local`
    costa troppo): un ciclo dei messaggi solo, `A` un puntatore cambiato all'ingresso di ogni
    WndProc, drop target OLE, hook e disegno. Niente lock né device da proteggere; ma un punto
    d'ingresso dimenticato agisce sulla finestra sbagliata senza avvisi, il ciclo principale va
    riscritto per più swapchain, e un frame lento o un menu modale di una finestra pesa su tutte.
  - **Un contesto esplicito passato a ogni funzione:** il più pulito, ma tocca quasi tutte le
    2558 righe con `A.` in 30 file (conteggio del 3/12).
  - **Dopo un crash, schede solo con l'opzione (come oggi):** un crash perderebbe il lavoro di
    tutte le finestre insieme.
  - **Un modo per aprire una finestra in un processo a parte** (Ctrl+Shift+N o un'opzione):
    isolerebbe una finestra dai crash delle altre, ma sono due strade da mantenere.
  - **Profili che restano le schede di una finestra:** Zyruel vuole la configurazione completa.
  - **Le copie in RAM delle miniature in comune tra le finestre, con un lock** (3/12/2026; Proposta
    di Claude): più codice subito, che il device comune avrebbe rifatto. Scelto da Zyruel: thread,
    code e lock del processo, mappa e copie in RAM della finestra.
  - **Una coda delle dimensioni delle cartelle per finestra, servita a turno** (3/12/2026): più
    codice, più disco occupato insieme. Scelto da Zyruel: la coda segue la finestra attiva.
  - **Con "Schede riaperte all'avvio", solo la finestra principale** (5/12/2026), come fino alla
    1.0.0-beta.12. Scelto da Zyruel: tutte le finestre, come dopo un crash.
  - **L'avviso dopo un crash** (5/12/2026): "Dopo un crash: …" (falso se il processo è stato chiuso
    a forza), "Finestre e schede di prima riaperte" (non dice che qualcosa è andato storto). Scelto
    da Zyruel: "[z]f non si era chiuso bene: finestre e schede riaperte".
  - **La prima finestra riceve le cartelle da fuori**, con il ruolo che passa alla più vecchia
    quando si chiude (5/12/2026). Scelta da Zyruel: la finestra più in alto, quella usata per
    ultima.
- **Riunire gli atlanti di icone e miniature sul device comune** (8/12/2026, prompt 036; Proposta
  di Claude, da decidere): con il device comune sono in comune device, contesto, shader e stati;
  atlanti, mappe e copie in RAM restano della finestra (gli atlanti del testo dipendono dai DPI), e
  la stessa icona in due finestre si chiede due volte alla shell, che la tiene in cache.
  - **Cosa servirebbe** (Deduzione, da verificare nel codice): atlanti di icone e miniature del
    processo, con la mappa protetta da un lock.
  - **Frena:** un lavoro a parte, che tocca le code di icone e miniature; da misurare quanto
    risparmia con più finestre sulla stessa cartella.
- **Profili con tutte le finestre (8/12/2026, prompt 037):** fatto (DESIGN §7, "Profili"). Strade
  non prese, scelte di Zyruel l'8/12: profili senza posto e misure delle finestre (si
  aprirebbero dove le mette Windows: più adatti a monitor diversi, ma la disposizione si perde);
  il posto per tutte tranne la finestra da cui si apre il profilo (meno salti, ma la disposizione
  non è quella salvata); aprendo "al posto delle schede", lasciare com'erano le finestre in più
  (niente si perde, ma sullo schermo non c'è più il profilo).
- **Code delle miniature con più finestre (4/12/2026, da da-sistemare):** riprendersi le richieste
  con le code miste (`thQueuesTakeBack`) ora compatta sul posto, ma con code lunghe costa ancora
  centinaia di µs sotto `THS.lock` (mediana 360–381 µs con 6000 richieste per finestra,
  `ARCHITETTURA.md`, miniature), e succede a ogni riga di scorrimento. Strade non prese, Proposta
  di Claude: una coda per finestra e lista, che i thread visitano a turno (riprendersi le richieste
  torna uno scambio, ma cambia come i thread scelgono il lavoro); oppure richieste scartate dai
  thread con una generazione per finestra invece di riprenderle (niente lavoro sotto il lock, ma le
  voci in comune tra le due liste, `thOthersResync`, vanno ripensate). Con 1000 richieste per
  finestra sono 47–49 µs (misurato); a zoom normale le code sono più corte (Deduzione): per ora non
  servono.

### Profili: le strade non prese (30/11/2026, prompt 013)

Scelte di Zyruel il 30/11 (DESIGN §7, "Profili"): un profilo tiene le schede di una finestra
(cartelle, ordine, voce selezionata) e l'anteprima (aperta, posizione, misure); un'opzione dice
se aprirlo sostituisce le schede (predefinito) o apre una finestra nuova; una tendina nella barra
del titolo dopo ⚙, con i profili, i glifi salva ed elimina al passaggio e "Crea profilo…" in
fondo. Motivo (Zyruel): più lavori, si passa dall'uno all'altro con un clic. Non scelti:
- **Le schede di tutte le finestre:** ogni finestra è un processo, servirebbe chiederle a ognuna
  con un messaggio e ricreare più finestre all'apertura. Con un processo solo (sezione sopra)
  tornerebbe semplice. *Fatto* con il processo unico (prompt 037, 8/12/2026).
- **Aggiungere le schede del profilo a quelle aperte:** niente si perde, ma le schede si
  accumulano.
- **Salvare e scegliere dal menu delle schede, o da "Vai a", o da un gruppo della barra
  laterale:** il menu è nascosto sotto il tasto destro; "Vai a" va bene da tastiera ma non mostra
  l'elenco; la barra laterale occupa spazio. Si potrebbe aggiungere "Vai a" in un secondo tempo.
- **Pulsante dopo il + delle schede, o solo un'icona:** il primo si sposta con le schede, il
  secondo non dice quale profilo è aperto.
- **Dell'anteprima solo aperta/chiusa e posizione, o solo la posizione:** Zyruel vuole anche le
  misure, così il profilo riporta la finestra com'era.

## Anteprima

### Navigazione dentro l'anteprima (novembre 2026, durante la 1.0.0-beta.7)

Ora l'anteprima di una cartella è una seconda lista. Il doppio clic su una sua cartella la apre in
una nuova scheda in background, perché nell'anteprima non si scende. Zyruel ha pensato di farci
scendere, lasciando la lista principale dov'è, ma lo ha rimandato: per non aggiungere elementi a
caso.

- **Cosa servirebbe:**
  - una barra di navigazione nell'anteprima, al posto del titolo, quando mostra una cartella. Da
    decidere: se il percorso parte dalla voce sotto il cursore della lista o da Questo PC, se ha i
    segmenti cliccabili, ← → ↑ e i menu "›";
  - cosa succede alla discesa quando il cursore della lista si sposta;
  - Alt+↑ con la tastiera nell'anteprima;
  - `PV.item` diverso dalla voce sotto il cursore (oggi `previewSync` li tiene uguali);
  - la barra del percorso (`crumbs.cpp`) usabile anche per una seconda riga, oggi legata a `CB`.
- **Frena:** è un elemento nuovo in un pannello stretto (DESIGN §1: si inventa solo per elementi
  davvero nuovi), e due percorsi visibili insieme possono confondere su quale cartella agiscono
  Incolla e Nuova cartella.

### JSON formattato: le strade non prese (novembre 2026, prompt 002 della 1.0.0-beta.10)

Il JSON nell'anteprima ha colori e nodi richiudibili (DESIGN.md, "testo formattato"). Restano qui
le opzioni che Zyruel non ha scelto e una proposta fuori dal compito:

- **Scartate da Zyruel il 29/11/2026:** le frecce ˅/› dei gruppi al posto del quadratino con + e
  −; il clic su tutta la riga del nodo (toglierebbe la selezione del testo su quella riga);
  ricordare i nodi chiusi di un file finché [z]f è aperto (oggi tornando su un file si riapre
  tutto); una tavolozza più sobria, con le chiavi in `C_TEXT`.
- **Proposta, non chiesta a Zyruel: riformattare un JSON minimizzato** (su più righe, rientrato),
  così si legge e ha i nodi. Costo: il testo mostrato non sarebbe più quello del file, quindi
  servirebbe un secondo testo con la mappa degli offset per la selezione e la copia (che oggi
  copia esattamente il file), più memoria (fino a circa il doppio dei 256 KB) e tempo sul thread;
  e un modo di dire che il testo è riformattato (la banda in fondo).

### XML formattato: le strade non prese (novembre 2026, prompt 003 della 1.0.0-beta.10)

L'XML nell'anteprima ha i colori e i nodi del JSON (DESIGN.md, "testo formattato"). Restano qui
le opzioni che Zyruel non ha scelto il 29/11/2026 e due proposte fuori dal compito:

- **Scartate da Zyruel:** come estensioni XML, solo le otto già lette come testo più `.xaml`; o
  in più ogni testo che comincia con `<?xml` (`.gpx`, `.kml`, `.rss`…), che avrebbe cambiato la
  regola "decide l'estensione"; colori più calmi, col nome del tag in `C_SYN_KEY` e gli attributi
  in `C_TEXT`; "… N elementi" al posto di "… N voci" (un elemento con solo testo direbbe "0
  elementi").
- **Proposta, non chiesta a Zyruel: un elemento che si chiude da solo su più righe come nodo**
  (`<path d="…" … />` degli SVG, `<PackageReference … />` con gli attributi a capo). Oggi non lo
  è, perché non ha figli: "… 0 voci" non direbbe niente. Si potrebbe chiudere su
  `<path … />` contando gli attributi; costo piccolo nel tokenizer, ma un testo nuovo da decidere.
- **Proposta, non chiesta a Zyruel: HTML** (fuori dal compito del 003). Il tokenizer dell'XML
  lo colora già quasi tutto, ma i nodi sarebbero sbagliati: gli elementi senza chiusura (`<br>`,
  `<img>`, `<p>` e `<li>` lasciati aperti) resterebbero sulla pila. Servirebbe la tabella degli
  elementi vuoti e le chiusure implicite, e `<script>`/`<style>` come testo.

### Markdown letto: le strade non prese (novembre 2026, prompt 004 della 1.0.0-beta.10)

Il Markdown nell'anteprima si legge formattato (DESIGN.md, "Markdown letto"). Restano qui le
opzioni che Zyruel non ha scelto il 29/11/2026 e le proposte rimandate:

- **Scartate da Zyruel:** il sorgente colorato come negli editor (monospazio, segni visibili in
  `C_DIM`, titoli richiudibili come i nodi del JSON; una sessione sola); il Markdown letto con i
  titoli alla misura del testo (righe alte uguali, due sessioni); titoli come la pagina di GitHub
  (livello 1 a 2×, livello 2 a 1,5×, con una linea sotto); Ctrl+C che copia il Markdown del file
  con i segni (costo quasi nullo, ma incollando compaiono segni che non si vedevano).
- **Triplo clic, scartate da Zyruel il 29/11/2026 (prompt 006):** il blocco intero (un blocco
  di codice o una tabella interi con un clic) e la riga a schermo (in un paragrafo lungo ne prende
  un pezzo, diversa dal testo semplice che prende la riga del file). Tutte e tre costavano uguale;
  Zyruel ha scelto gli a capo veri perché coerenti col testo semplice e uguali ai browser.
- **Tabelle, scartate da Zyruel il 29/11/2026:** come aspetto, solo linee orizzontali (sotto
  l'intestazione e tra le righe, niente verticali né righe alterne, come la vista Dettagli:
  consigliata da Claude) o solo la linea sotto l'intestazione; per una tabella più larga del
  pannello, solo le celle a capo senza scorrere (consigliata da Claude prima di sapere che GitHub
  fa le due cose), ogni riga su una riga sola che scorre sempre di lato, o la tabella tagliata al
  bordo.
- **Tabella che scorre di lato, scartate da Zyruel il 29/11/2026 (prompt 007):** la barra sotto la
  tabella sempre visibile (consigliata da Claude: come GitHub su Windows, e dice da sola che c'è
  altro) e spessa come quella di Elenco (striscia `SCROLL_W`, cursore spesso 6: consigliata da
  Claude, più facile da prendere); nessun segno al bordo, come GitHub (consigliato da Claude). Scelte
  invece: barra solo col mouse sopra, sottile `EDGE`, ombra al bordo. Presa la consigliata: la
  selezione trascinata oltre il bordo che fa scorrere la tabella (scartato: si ferma al bordo).
- **Rimandate, da proporre con il costo:** le immagini; il clic su un link e il tooltip con l'indirizzo; le voci da
  spuntare (`- [ ]`) con un quadratino; i colori della sintassi nei blocchi di codice con la
  lingua (` ```json `); i titoli richiudibili.

## Archivi

### Modificare gli zip (novembre 2026, dopo la 0.26)

Oggi gli zip sono in sola lettura (`zip.cpp`, `zipout.cpp`): Rinomina, Elimina, Taglia, Incolla e
Nuova cartella sono disattivati, e non si rilascia niente dentro uno zip.

- **Cosa servirebbe:** uno zip non si modifica sul posto. Si riscrive un archivio nuovo accanto,
  copiando così come sono (senza decomprimere) le voci che restano, poi lo si sostituisce con una
  rinomina, come fa `saveDataAsync`. Rinominare ed eliminare costano solo la copia dei byte.
  Aggiungere file richiede un compressore deflate nostro (più lungo dell'inflate), oppure si
  salvano con il metodo "stored" (veloce ma senza compressione).
- **Frena:** è lento sugli archivi grandi (ogni modifica riscrive tutto), va annullato con
  `undoPush` come le altre operazioni, e se qualcosa va storto non deve mai lasciare uno zip
  rovinato. Da fare solo se qualcuno lo chiede.

### 7z, rar e altri formati (novembre 2026, dopo la 0.26)

Oggi solo zip (metodi "stored" e deflate). Deflate64, bzip2, LZMA, zstd e gli zip cifrati
passano a Windows.

- **7z:** il formato ha un'intestazione complicata (spesso compressa a sua volta) e usa LZMA/LZMA2.
  Un decodificatore LZMA nostro è fattibile (qualche centinaio di righe, come l'inflate). Il resto
  del formato è il lavoro grosso.
- **rar:** formato proprietario. Il codice ufficiale per estrarre (unrar) ha una licenza che lo
  permette, ma è una dipendenza grande: contro il principio della leggerezza.
- **Strada da verificare:** Windows 11 (dalla 23H2) apre da sé 7z, rar e tar in Esplora file, con
  libarchive (`archiveint.dll`, non documentata). Usarla darebbe tutti i formati senza scrivere
  decodificatori, ma è un'interfaccia non pubblica che può cambiare. In alternativa, come adesso
  per gli zip non supportati, si lasciano a Windows.
- **tar e tar.gz:** facili (tar è un elenco di intestazioni, gz è deflate: l'inflate c'è già).
  Andrebbero letti tutti per fare l'elenco, perché non hanno una directory centrale.

## Rete

### Condivisioni visitate (novembre 2026)

Mostrare tra le unità le condivisioni già aperte (per esempio quelle di un NAS),
ricavate dalle cartelle recenti, con lo spazio libero. Windows non tiene un elenco simile.

- **Cosa servirebbe:** ricavare da `recenti.txt` le radici `\server\condivisione` e mostrarle
  sotto Questo PC dopo i percorsi di rete, con lo spazio letto dal thread dei percorsi di rete.
- **Frena:** una voce che compare da sola va anche tolta (cestino come i preferiti, o una voce di
  menu), e si mescola con i percorsi di rete veri. Forse basta creare un percorso di rete.

### Dopo "Ricollega…": la strada non presa (novembre 2026, revisione prima della 1.0.0-beta.10)

- **Aprire sempre la voce ricollegata**, anche se intanto la scheda è andata altrove, scrivendo
  in DESIGN §7 che "Ricollega…" è un'eccezione a "l'esito di un lavoro non porta via da dove si è
  andati". Non scelta da Zyruel il 30/11 (`da-sistemare.md`, n. 41): si apre solo se la scheda è
  ferma dov'era.

### Percorso di rete eliminato per sempre: gli avvisi non scelti (novembre 2026, prompt 009)

Senza Cestino la shell elimina per sempre la cartella di "Elimina percorso di rete" (dopo la sua
conferma). Zyruel il 30/11 ha scelto l'avviso "Percorso di rete eliminato definitivamente", perché
la parola dice da sola che Ctrl+Z non lo rimette (DESIGN §7). Non scelti:

- **"Percorso di rete eliminato":** più corto, come gli altri avvisi, ma che non si annulla lo si
  scopre solo con Ctrl+Z ("Niente da annullare").
- **Nessun avviso:** la finestra della shell ha già chiesto l'eliminazione definitiva e la voce
  sparisce dalla barra; ma sarebbe l'unica azione della barra senza un esito scritto.

## Codice

### Confrontare due catture in `finestra-prova.py` (12/12/2026, prompt 099; Proposta di Claude)

Nel 099 le catture "prima" e "dopo" delle opzioni si sono confrontate quattro volte con uno script
scritto sul momento (i pixel dei due PNG uguali o no), e una volta ritagliando e ingrandendo
l'interruttore. Un comando `confronta <a.png> <b.png> [x0 y0 x1 y1]` dello script direbbe "uguali" o
il rettangolo che cambia, e salverebbe il ritaglio ingrandito. Serve a ogni prompt che porta un
componente nel motore con "le catture uguali".

### Il lavoro sui thread: le strade non prese (10/12/2026, prompt 060)

Il piano è in `locale/piani/thread.md` (Proposta di Claude). Non scelti:

- **Una classe base virtuale per i risultati** (il drain chiama il distruttore): un puntatore in più
  in ognuno dei 28 tipi e una chiamata indiretta a ogni `delete`; la tabella per messaggio
  (`ZF_WORK`) fa lo stesso solo alla chiusura di una finestra.
- **Una tabella dei gestori al posto dei `case` di `wndProc`:** ogni gestore ha la sua firma
  (`wParam`, errori, il riquadro); la tabella nasconderebbe dove va un messaggio senza togliere
  righe vere.
- **Chiudere la finestra di tempo tra `workDrain` e la distruzione della finestra** (un
  risultato consegnato lì resta in memoria, scritto in `work.h`, `workDrain`): cambia il
  comportamento, quindi è fuori dai prompt 061 e 062. Servirebbe un controllo di `WinLive::closed` con un lock prima di
  ogni `PostMessage`, come fanno già le code delle miniature e delle icone. Da misurare se vale.

### Le verifiche di un passo del motore in un comando (Proposta di Claude, 10/12/2026)

Nei prompt 069 e 079 ogni passo si chiude con quattro comandi scritti a mano: `build.bat z-f dev`,
`build_zig.bat z-f verifica`, il programma minimo (`build.bat prova prove\motore-minimo.cpp …`) e
`confronto.sh prove/tabella-misura.cpp HEAD 5`; nel 079 ripetuti due volte per sessione. Uno
script (`prove/motore-verifica.sh`) li farebbe in fila e direbbe in una riga per ognuno avvisi,
"Fatto" e "verifica: uguali". Da fare prima dell'080, che chiede le stesse verifiche.

### Le catture della lista prima e dopo, con i messaggi alla finestra (Proposta di Claude, 10/12/2026)

Nel prompt 080 il confronto a schermo l'hanno fatto due script scritti al volo nello scratchpad,
usati 5 volte. Il primo prova i tasti (frecce, Pag, Home/Fine), il filtro e il rettangolo; il
secondo il clic sulle intestazioni dei gruppi e la barra trascinata. Tutti e due mandano
`WM_KEYDOWN`, `WM_CHAR` e i messaggi del mouse a una finestra di z-f-dev, la catturano con
`PrintWindow` in ogni vista e gruppo (da `viste.txt`) e contano i pixel diversi tra la build di un
commit e quella della cartella. Uno script in `prove\` (`confronto-schermo.py`, con la build di
prima come `confronto.sh`) eviterebbe di riscriverli per ogni cambio al disegno della lista. Le
lezioni da metterci:
- un primo giro per scaldare le cache delle icone e delle miniature, che contano solo il secondo;
- la data relativa dell'anteprima ("8 min fa") cambia tra due catture;
- Maiusc e Ctrl non si possono mandare così, perché `onKey` legge `GetKeyState`.

### Lasciati dal prompt 076 ([z]t, Servizi e App di avvio, 12/12/2026)

Il 076 è nel commit `e72e805` su `dev-zt`. Restano tre lavori fuori dal suo ramo:
- **L'interruttore nel motore:** scelto da Zyruel il 12/12, prima del 077: prompt 097 (motore),
  098 ([z]t) e 099 ([z]f). Non scelti: lasciarlo solo qui tra le idee, o farlo dopo il 077.
- **L'avviso dei diritti** di [z]t: Zyruel il 12/12 ha scelto lo scudo nell'avviso (un avviso con
  icona nel motore, prompt 097 e 098). Non scelti: il testo corto "Servono i diritti di
  amministratore" senza scudo (Proposta di Claude), o lasciarlo com'è, lungo e troncato a 984 px.

### Lasciati dal prompt 101 ([z]t, Prestazioni, 12/12/2026)

Zyruel ha scelto i numeri in due forme, la barra di scorrimento della pagina e Ctrl+1…4 per le
parti (`locale/scelte-design.md`). Non scelti:
- **Un formato solo dei numeri:** tutto arrotondato come la barra laterale (si perde precisione
  sotto 10 MB/s o con pochi GB), o tutto con un decimale come la pagina (i testi della barra si
  allungano e a 210 px si tagliano).
- **La pagina senza barra di scorrimento:** solo rotellina e tasti; non si vede quanto resta sotto.
- **Ctrl+Tab per le parti** (la dopo e la prima, come le schede: tre colpi da Processi a
  Prestazioni), o **nessun tasto** (solo il mouse).

## Altre app con lo stesso motore

### Task manager, peso delle cartelle, file aperti (Zyruel, 02/12/2026)

Zyruel vorrebbe sviluppare tre programmi con la stessa filosofia di [z]f (interfaccia, modo di
lavorare, codice leggero): un task manager, un'analisi del peso delle cartelle (un albero con le
dimensioni) e un catalogo dei file aperti, cioè chi tiene occupato un file; gli ultimi due anche
in rete. La domanda: cosa si può mettere in comune tra le app.

- **Cosa c'è già (verificato il 02/12 contando nel codice gli usi di `A.`, lo stato di [z]f):**
  `base.h`, `gfx.cpp` e `text.cpp` non usano `A` (0 volte), `theme.h` 2 volte: sono già
  indipendenti. `update.cpp` (24), `dirsize.cpp` (10) e `icons.cpp` (2) poco legati;
  `render.cpp` (309), `input.cpp` (189) e `menu.cpp` (119) legati a [z]f. Anche le funzioni
  generiche passano da `A`: `drawPanel`/`panelEnter` e `px()` leggono `A.scale`, `A.animations`,
  `A.animActive` (`render.cpp`, `app.h`).
- **Cosa si metterebbe in comune, a strati (Proposta):**
  - *motore dell'interfaccia*, per tutte: `base.h` (tempo, registro dei rallentamenti),
    `theme.h` e `DESIGN.md` (divisi in una parte comune e una per app), `gfx.cpp`, `hybrid.cpp`,
    `text.cpp`, le primitive di `render.cpp` (pannelli, voci, barre di scorrimento,
    `drawSpinner`, barre in fondo), la parte generica di `menu.cpp`, il disegno del tooltip,
    `notice`, le animazioni, `chrome.cpp`, il ciclo dei messaggi, il pannello F12, `settings.cpp`
    con `saveDataAsync`, `update.cpp` con il repository come parametro, `icons.cpp` (anche le
    icone degli exe per il task manager);
  - *lo schema dei thread* (thread di lavoro, `PostMessage`, contatore di generazione) come un
    piccolo modello comune invece di una regola riscritta in ogni modulo;
  - *la tabella*: le tre app sono tabelle (processi, file aperti, albero di cartelle), e
    `columns.cpp` ha già colonne, ordinamento, filtro per valore (`ColFilter`, `colValues`) e
    gruppi, `listmouse.cpp` il rettangolo e le colonne ridimensionabili; oggi lavorano su `Entry`,
    quindi servirebbero colonne generiche con una funzione che legge il valore della riga. È il
    pezzo più prezioso e il lavoro più grosso;
  - *moduli di dominio*, a coppie: file system (`listing.cpp`, `dirsize.cpp`, `fileops.cpp`) per
    [z]f e il peso delle cartelle; rete (`slowPath`, `uncShareRoot`, `netPlacesRead`,
    "Ricollega…") per il peso delle cartelle e i file aperti; processi (non c'è) per task manager
    e file aperti, che fanno da ponte;
  - *modo di lavorare*: il plugin `zw` è già generico; `build.bat` da rendere parametrico;
    `/prova` e `/controllo` per metà generici; il pre-push del repository pubblico e
    `strumenti\firma.cpp` riusabili così come sono.
- **Come organizzarlo (Proposta):** un repository solo, con `core/` (motore, tabella, thread,
  impostazioni, aggiornamento), `dominio/` (fs, rete, processi) e `app/<nome>/`; ogni app è un
  solo `.cpp` della unity build che include i file di `core/`. Niente librerie né DLL in comune,
  quindi nessun costo all'avvio (Deduzione). Il motore non si estrae a vuoto: quando parte la
  seconda app, un pezzo alla volta: prima i file già liberi (`base.h`, `gfx.cpp`, `text.cpp`,
  `theme.h`), poi la divisione di `A` in stato dell'interfaccia (`scale`, `theme`, `dirty`,
  `animActive`, `hwnd`) e stato dell'app, poi la tabella generica la prima volta che serve a una
  seconda app.
- **Fattibilità, solo dove cambia l'architettura (da verificare):** per sapere chi tiene aperto
  un file in locale c'è il Restart Manager (`RmGetList`); l'elenco completo dei file aperti
  passa da un'API non documentata (`NtQuerySystemInformation`) e chiede i diritti di
  amministratore. In rete, `NetFileEnum` e `NetSessionEnum` interrogano il server, probabilmente
  con i diritti di amministratore su quel server. Il peso delle cartelle in rete è lento come
  ogni lettura su SMB (il protocollo delle condivisioni di Windows): `dirsize.cpp` per questo
  non conta da solo le unità di rete.
- **Da decidere con Zyruel:**
  - il peso delle cartelle come app a sé o come vista dentro [z]f, che ha già lettura,
    dimensioni con cache, eliminazione con annulla, anteprima, trascinamento e menu della shell;
    lo stesso, in piccolo, per "chi blocca questo file" quando un'eliminazione fallisce. Proposta
    di Claude: partire da funzioni di [z]f; Zyruel ha parlato di applicativi separati;
  - un repository solo o uno per app. Proposta di Claude: uno solo, perché il motore resti in un
    posto.
- **Frena:** estrarre il motore tocca centinaia di usi di `A` (`render.cpp`, `input.cpp`,
  `menu.cpp`) e va misurato perché l'avvio e il frame non peggiorino; ogni app in più porta il
  suo `DESIGN.md`, le sue prove e i suoi rilasci.
- **Ripreso il 10/12/2026:** Zyruel vuole la suite (codice di interfaccia, uso e logica in comune,
  senza duplicarlo, con la stessa anima: solidità, prestazioni, efficacia, efficienza) e ha chiesto
  i prompt del lavoro. Seconda app: **[z]t, il task manager**, se ha più valore; Claude: sì
  (Deduzione), perché obbliga a fare la tabella generica, che servirà anche al peso delle cartelle e
  ai file aperti, e porta i processi, il ponte verso i file aperti; [z]l metterebbe alla prova solo
  il menu. Da confermare con un sì di Zyruel.
  - *Misurato il 10/12 (righe con `A.`):* 0 in `gfx.cpp`, `text.cpp`, `zip.cpp`, `lnk.cpp`,
    `runcmd.cpp`; 326 in `render.cpp` (primitive generiche e disegno della lista nello stesso
    file); 126 in `menu.cpp`, 215 in `input.cpp`, 421 in `app.cpp`. Il "di cui 119 `A.cur`" di
    allora non si riproduce: ricontato nel 065, sono 27 righe (`locale/piani/motore.md`).
  - *La logica dei thread non è un componente:* 42 punti che avviano un thread in 26 file, circa 70
    `PostMessage`, 15 contatori di generazione diversi. Serve già a [z]f da solo: prompt 060–062.
  - *Il percorso, nei prompt 059–071:* repository (059), thread (060–062), [z]t design (063),
    principi e DESIGN comuni (064), piano del motore (065), spostamento (066), stato
    dell'interfaccia (067), componenti in `core/` (068), tabella generica (069), rilasci per app
    (070), prima fase di [z]t (071).
  - *Deciso nel prompt 059 (Zyruel, 10/12):* un repository solo (`core/`, `app/z-f/`, `app/z-t/`);
    la suite si chiama [z], il repository e la cartella sul PC `-z-`, rinominati subito (prompt
    072); versioni indipendenti per app, con il prefisso nei tag (`z-f-v…`, `z-t-v…`) e per [z]f un
    rilascio ponte, perché le copie installate riconoscono solo `v…`; una coda di prompt e una
    documentazione per app e per `core/` (`docs/core/`, `docs/z-f/`, `docs/z-t/`).

### Il motore della suite: le strade non prese (10/12/2026, prompt 065)

Il piano è in `locale/piani/motore.md` (Proposta di Claude, prompt 066–069 e 078–081). Non scelti:

- **Una funzione per colonna dietro un puntatore** (come diceva il prompt 065) invece della
  sorgente delle righe come parametro di template: più semplice da leggere, ma ordinare 100.000
  voci farebbe circa 1,7 milioni di chiamate indirette che il compilatore non espande; il template
  dà il codice di oggi.
- **Richiami dell'app come puntatori a funzione** o come una classe con metodi virtuali: in una
  unity build una funzione con un nome fisso, dichiarata dal motore e definita dall'app, costa come
  una chiamata diretta e, se manca, non compila.
- **Il codice di [z]f riscritto con un nome nuovo per lo stato comune** (`UI.scale` ovunque) invece
  di `App` che eredita `UiState`: centinaia di righe cambiate senza effetto.
- **Il campo `MenuExtra` dentro `PopupMenu`** invece di una base: `A.menu.side` diventerebbe
  `A.menu.x.side` in 14 righe.
- **Un prefisso della suite per gli identificatori del motore** (`Z_WIN`, `Z_WORK` invece di
  `ZF_WIN`, `ZF_WORK`): coerente col nome, ma un diff grande senza effetto. Da riprendere se crea
  confusione in [z]t.
- **Lo `switch` dei messaggi di [z]f nel motore**: sposta 900 righe, il più rischioso. Il motore
  ha la procedura della classe (`uiWindowProc`), che dà i messaggi comuni a `uiWndProc` e gli altri
  all'`appWndProc` dell'app, dove lo `switch` resta.
- **Il `wndProc` dell'app che chiama `uiWndProc` per primo** (il piano del 078): la misura dei
  messaggi lenti e dei cicli modali la rifarebbe ogni app. Scelta l'altra strada con Zyruel il
  10/12/2026; il motivo è di Claude, non confermato.
- **I messaggi del motore da `WM_APP + 1`**: costringerebbe a rinumerare tutti quelli di [z]f; dal
  fondo della tabella di `work.h` (`WM_APP + 48`…`+ 63`) si rinumerano solo quelli che si spostano.
- **La tabella prima del motore** (069 subito dopo il 068): funziona lo stesso; il motore prima dà
  il programma minimo, la prova che `core/` sta in piedi da solo, prima del lavoro più grosso.
- **Un prompt solo per la tabella**, o il 068 intero in una sessione: non ci stanno (CLAUDE.md, "Una
  funzione grande in più sessioni").

### La tabella in core/, le colonne: le strade non prese (10/12/2026, prompt 079)

Il piano è in `locale/piani/079-colonne.md` (Proposta di Claude). Non scelti:

- **`tableColsPlace` template sul numero di colonne**, per riprendere i circa 6 ns per disposizione
  che costa il motore: la disposizione si rifà solo quando la lista si ridispone e non si vede.
  Tenuto il costo con il sì di Zyruel; il motivo è di Claude, non confermato.
- **Il testo di ogni riga per adattare una colonna** (`text(col, row, buf)`, come diceva il
  prompt): con 100.000 voci sarebbero 100.000 date da formattare. Scelti i testi da misurare dati
  dalla sorgente (`fitTexts`), Proposta di Claude.
- **Le regole visive dell'intestazione e dei menu nel DESIGN comune già nel 079**, o lasciate in
  quello di [z]f finché [z]t non le usa: Zyruel ha scelto di portarle con l'080, con quelle delle
  righe, in una volta.
- **Le funzioni che [z]f non usa più lasciate in [z]f per la prova** (`colHeadParts`,
  `colGlyphShown`, `colBorderX`, con `[[maybe_unused]]`): codice morto in [z]f; la prova le
  definisce lei dietro `__has_include`.

### Il motore per la seconda app: le strade non prese (10/12/2026, prompt 086)

- **Il clic sulla traccia della barra di scorrimento sposta di una pagina**, come le barre di
  Windows e come [z]t nella prima fase. Zyruel ha scelto quello di [z]f: il cursore salta sotto il
  mouse e si prende.
- **L'attivazione dopo il primo frame dentro `render`**: avrebbe tenuto il contesto Direct3D alle
  altre finestre per i 15–80 ms della prima attivazione. Sta in `loopStep`, dopo il frame.
- **Gli elenchi del 088 e del 089 in un documento nuovo in `docs/core/`** (un ARCHITETTURA del
  motore): scritti nei due prompt, che li usano; il motore ha ancora il suo posto in
  `docs/z-f/ARCHITETTURA.md`.

### La conferma sul posto del motore: le strade non prese (11/12/2026, prompt 090)

- **L'unione con le regole di [z]t** (l'attesa "Chiusura…" in `C_DIM`, annullare con un clic destro
  altrove, con un filtro, un ordine o F12, Maiusc da solo che non annulla): messa nel motore da
  Claude e tolta; Zyruel ha scelto le regole attuali di [z]f. Restano di [z]t, che le tiene da sé o
  le propone al motore quando lo adotta (prompt per ramo, "Dopo: 090").
- **Canc con "Togli?" acceso** (prompt 091): Zyruel ha scelto che tolga solo la domanda. Non
  scelte: Canc che conferma "Togli?" come nei profili (il preferito sparirebbe anche col mouse
  altrove), e Canc che annulla e arriva alla lista (la regola del motore pura: i file selezionati
  andrebbero nel Cestino).
- **Da decidere quando [z]t adotta `confirm*`:** [z]t arma da tastiera (Canc), e il motore annulla
  quando il mouse esce dall'elemento: un pixel di mouse mosso fuori dalla riga armata la annulla.
  Con le regole di [z]f o [z]t annulla solo uscendo dalla riga, o il motore ha un modo "armata da
  tastiera"?

### La barra laterale del motore: le strade non prese (12/12/2026, prompt 093)

Decise da Zyruel (nel prompt): al motore passano disegno e stato; la barra di [z]t si ridimensiona e
si nasconde come quella di [z]f. Non scelte da Zyruel:
- **solo il disegno al motore**, con lo stato (aperta, larghezza, scorrimento, hover) riscritto da
  ogni app;
- **in [z]t una barra fissa**, larga `SIDE_W` e sempre visibile.

Scelte di Claude nel 093 (Proposta), con le alternative:
- **Il bordo si trascina con il gesto dei bordi della tabella** (`tableDragStart/Move/End`, come oggi
  in [z]f con `EDGE_SIDE` in `FileEdges`), e il motore dà solo i pezzi della barra (`sidebarChosen`,
  `sidebarShown`, `sidebarWidthSet`, `sidebarEdgeAt`, `sidebarEdgeReset`). Non scelto: un gesto suo
  della barra, che ripeterebbe Esc, cattura del mouse e salvataggio al rilascio. Costo: un'app ha
  bisogno di un `TableWin` per trascinare il bordo ([z]f e [z]t ne hanno uno).
- **L'hit test resta dell'app**: il motore dà la geometria (`sidebarContentY`, `sidebarSectionH`,
  l'altezza di una voce) e l'app conosce il suo contenuto. Non scelto: il motore che ricorda le voci
  disegnate all'ultimo frame, che sbaglierebbe tra un cambio del contenuto e il frame dopo.
- **Ciò che una voce ha in più lo disegna l'app in un lambda** (`sidebarRow` è un template), dopo
  fondo, pillola, icona, testo a destra e barra d'uso, e prima del nome, che si ferma dove l'app dice
  (`SidebarRowAt::right`). Non scelto: dividere la voce in due funzioni (inizio e nome), da chiamare
  in coppia.
- **Le chiavi `barra_laterale` e `barra_laterale_larghezza` restano con lo stesso nome**, ora del
  motore: il file di chi usa [z]f non cambia. Il massimo letto è `COL_MAX` (4000) invece di 8000.

Il 094 ([z]f adotta la barra) l'ha fatto: campi, chiavi, bordo, larghezza massima e soglia della
barra d'uso passano al motore; le due chiavi restano in `winPrevText`/`winPrevKey` per profili,
`schede.txt` e riavvio (`docs/z-f/ARCHITETTURA.md`, "Barra laterale").

### [z]t: le strade non prese (Zyruel, 10/12/2026, prompt 063)

Il design di [z]t è in `docs/z-t/DESIGN.md`; qui le opzioni che Zyruel non ha scelto, e le idee
rimaste fuori.

- **Albero padre-figli** al posto dell'elenco piatto con i gruppi, o tutti e due (l'albero come
  vista in una fase dopo): un componente nuovo nella tabella generica (rientri, rami da aprire e
  chiudere). "Chiudi l'albero" usa comunque padre e figli.
- **Diritti di amministratore** mai (ciò che li chiede non c'è) o sempre (la richiesta di Windows a
  ogni avvio, contro "si apre subito").
- **Chiudere un processo** con il doppio gesto subito forzato (primo Canc segna la riga, il secondo
  termina), o forzato subito con l'avviso (un tasto sbagliato perde il lavoro).
- **Contro l'elenco che salta:** riordinare al massimo ogni 3–5 secondi, o una pausa a comando.
- **Le parti di [z]t** come schede in alto, come il task manager di Windows, o una tabella sola dei
  processi con servizi e avvio come colonne e filtri.
- **Apri percorso** in [z]f anche quando non è il predefinito, se lo si trova, o sempre in Esplora
  file.
- **Rimaste fuori, per dopo:** la velocità dell'aggiornamento regolabile (oggi un secondo); i byte
  di rete per processo con i diritti, via ETW (senza diritti non si può, `docs/z-t/ARCHITETTURA.md`);
  il file di dump di un processo; cercare il nome del processo in rete.

### La barra laterale di [z]t: le strade non prese (11/12/2026, prompt 074)

Il 074 voleva la barra laterale generica di `core/`, che non c'era (`locale/piani/motore.md`).
Zyruel ha scelto di dividerlo in 093 (motore), 094 ([z]f) e 095 ([z]t). Le altre strade:

- **Una barra propria in `app/z-t/`**, senza toccare il motore: una sessione sola, ma il disegno
  della riga e della barra d'uso starebbe in due posti (principio 4 di `CLAUDE.md`) e l'estrazione
  resterebbe da fare, con in più il porting di [z]t.
- **Estrarla su `dev-zt`**, con le modifiche a `core/` e a [z]f fatte da lì: contro D-023 (il motore
  nasce su `dev-core`), come le "modifiche a `core/` per [z]t fatte direttamente su `dev-zt`" già
  non scelte nel prompt 082 (`locale/idee.md`).

### Il limite di 16 colonne della tabella: le strade non prese (11/12/2026, prompt 074)

[z]t arrivava a 16 colonne con le 11 nuove, e Tipo, la 17ª, restava solo un gruppo (`TABLE_COLS = 16`,
`core/table.h`). Zyruel ha scelto di alzare la costante: `dev-core` la porta a 24 (`e4569ba`, il tetto
vero è 32 perché le maschere sono `uint32_t`) e in `dev-zt` Tipo è una colonna con il suo filtro
(`aa8fa88`). Il 24, proposto dalla sessione, Zyruel l'ha confermato il 12/12/2026. Le altre strade:

- **Rinunciare alla colonna e al filtro per Tipo**, tenendo il gruppo: nessuna modifica al motore, ma
  il DESIGN §4 (filtro su Utente, Tipo, Priorità) andava corretto.
- **Alzare la costante dentro il 093** (il motore della barra laterale): una sola sessione sul
  motore, ma la colonna Tipo sarebbe arrivata dopo il 093.

### Il grafico del motore e Prestazioni di [z]t: le strade non prese (12/12/2026, prompt 077)

Zyruel ha scelto area con linea, scale fisse per le percentuali e tonde sul massimo per i byte al
secondo, due serie sovrapposte, tooltip dell'istante, righe leggere, crescita da destra, il
componente anche nel dettaglio, tutti i grafici insieme (DESIGN comune §7, "Grafico degli ultimi
secondi"; il prompt 101, "Design deciso"). Le altre strade:

- **Forma:** barre come `detGraph` (nessuna primitiva nuova, ma con 32 processori le barre
  diventano di 1–2 px); area a gradini, solo `rect` (aspetto più tecnico).
- **Scala:** tutte sul massimo, come `detGraph` (3% di CPU sembra un picco); le stesse scale dei
  totali della barra laterale (la rete a 12 KB/s su 1 Gb/s è una linea piatta).
- **Due serie:** due grafici separati (il doppio del posto); a specchio sopra e sotto lo zero (un
  colore solo, meno familiare).
- **Mouse:** niente (il valore attuale e il massimo stanno già sopra); solo il tooltip, senza la
  linea verticale.
- **Griglia:** a quadretti con le verticali ogni 10 s, come Windows (più rumore); nessuna riga (non
  si stima la metà).
- **Prima di 60 campioni:** zero a sinistra (inventa valori); i campioni che si allargano (la scala
  del tempo cambia per un minuto).
- **Dettaglio di [z]t:** tenere le barre (due modi di disegnare un grafico nella stessa app).
- **La pagina:** un grafico grande scelto dai totali, come Windows (un clic per ogni risorsa); tutti
  in colonna a tutta larghezza (strisce su un monitor largo).
- **CPU per processore:** sempre visibile (con 32 processori metà pagina); al posto del totale con
  un interruttore (non si vedono insieme).
- **Sotto ogni grafico:** niente (tutto nel tooltip); tutti i valori di Windows (velocità base,
  socket, cache: letture in più che non si guardano).
- **Clic su un totale:** Prestazioni dall'alto, senza portare al grafico (i quattro totali farebbero
  la stessa cosa).

### Il launcher come [z]l, la prima app della suite (Zyruel, 10/12/2026)

Zyruel, dopo il prompt 057: e se il launcher fosse un programma a parte, [z]l, con un'opzione per
seguire i preferiti di [z]f o per averne di suoi? E, già che c'è, isolare i componenti grafici per
usarli negli altri progetti di quella che può diventare una suite (il filo della sezione sopra).

- **Deciso (Zyruel, 10/12):** per ora il launcher resta com'è, `z-f.exe --icona` (prompt 055–057).
  Il resto si riprende più avanti, quando Zyruel torna sull'argomento.
- **Cosa c'è già (verificato il 10/12):** il menu dell'icona è un processo che parte a ogni clic e
  legge `preferiti.txt` da capo (`launcher.cpp`, `sideStartFast`): segue già i preferiti di [z]f,
  anche con [z]f spento. `gfx.cpp` e `text.cpp` non usano `A` (0 righe); `launcher.cpp` (500 righe)
  ne usa 11 campi (`hwnd` 11 volte, `dirty` 5, `menu` 4, `viewWnd` 3, `scale` 3, e `themeLight`,
  `sideFastDone`, `rowH`, `menuWin`, `inst`, `favs` una volta). Dice quanto poco serve a un
  processo come [z]l, ma non basta a dire che il motore sia già separabile: `render.cpp` (326
  righe con `A.`) e `menu.cpp` (126) restano legati a [z]f.
- **Cosa farebbe un [z]l (Proposta):**
  - *stessi preferiti*: un secondo exe dalla stessa unity build, con un altro punto d'ingresso; circa
    1,7 MB, perché il codice è quello. Vantaggi (Deduzione): nome suo in Task Manager e in "App di
    avvio" di Windows; l'aggiornamento di [z]f non tocca l'exe che l'icona tiene bloccato (oggi
    `updRestartAll` non gestisce l'icona, proposta aperta dal 056). Costi: due file alla stessa
    versione, file e firma in più a ogni rilascio, `preferiti.txt` letto male da un [z]l rimasto
    indietro se il formato cambia;
  - *lista indipendente*: serve un modo di modificarla (aggiungere, togliere, riordinare), cioè una
    parte di interfaccia nuova, e due liste di preferiti vanno contro "una cosa in un posto solo".
    Ha senso solo per chi vuole il launcher senza il file explorer, un prodotto diverso; con
    l'opzione "segue [z]f o lista sua" i modi da provare e documentare diventano due.
- **Isolare i componenti grafici (Proposta, nello stesso ordine della sezione sopra):** [z]l è il
  candidato naturale per essere la seconda app: è già un processo a parte e usa solo il menu, i
  preferiti e un pezzo del tema. Il lavoro è dividere `A` in stato dell'interfaccia (`scale`, `theme`,
  `dirty`, `animActive`, `hwnd`) e stato dell'app, e portare in `core/` le primitive di `render.cpp`
  (`drawPanel`, `panelEnter`, `drawPanelItem`, `drawPanelScroll`, `drawSpinner`), la parte generica
  di `menu.cpp` e `theme.h`. Prima però serve decidere se [z]l è un exe suo; altrimenti lo
  spostamento non ha un punto d'arrivo.
- **Da decidere con Zyruel, quando torna:** [z]l come exe a sé o `--icona` dentro `z-f.exe`;
  stessi preferiti o anche una lista sua.
- **Il comando per riaprire l'icona dopo "Chiudi"** (Zyruel, 10/12/2026): rimandato a qui, perché se
  l'icona diventa un exe suo il comando cambia posto. Strade già pesate e non scelte:
  - una voce "Mostra l'icona" nel menu del tasto destro e in "Vai a", che fa solo `iconStart()` senza
    toccare il registro (era la consigliata da Claude);
  - un pulsante sotto l'interruttore nelle opzioni, visibile solo con l'opzione accesa e l'icona
    assente;
  - solo il comando di Win+R scritto nella spiegazione dell'opzione.
  Intanto si riavvia con `z-f.exe --icona`, spegnendo e riaccendendo l'opzione, o al prossimo accesso.
