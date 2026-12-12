# [z]f — novità

Cosa cambia in ogni versione, dalla più recente. Dalla 1.0 le versioni seguono il Semantic
Versioning: `1.0.0-beta.N` sono le beta, `1.0.0-rc.N` le candidate al rilascio, `1.0.0` la prima
stabile; poi `1.0.1` per le correzioni, `1.1.0` per le funzioni nuove. Fino alla 0.28 le versioni
erano `0.N`. Ogni rilascio, dalla 1.0.0-beta.2, ha un tag `v<versione>` (dalla versione dopo il
rilascio ponte, il primo dopo la 1.0.0-beta.13, `z-f-v<versione>`) e una
[Release su GitHub](https://github.com/Zyruel/-z-/releases) con l'exe. Le prove a mano che
restano sono in `prove\da-verificare.md`; i dettagli tecnici in
[`ARCHITETTURA.md`](docs/z-f/ARCHITETTURA.md).

Dalla 1.0.0-beta.11 ogni versione è divisa in tre parti, le stesse delle note della Release:
**Novità** (funzioni che prima non c'erano), **Ottimizzazioni** (ciò che c'era e ora funziona
meglio o in modo diverso) e **Correzioni** (errori sistemati). Una parte senza voci si toglie.

## 1.0.0-beta.14 (in corso)

### Novità

- **"Vai a" esegue file e comandi:** scrivendo un file (`C:\strumenti\a.exe -v`, anche tra virgolette
  o con gli spazi, un documento) o un comando (`notepad`, `cmd /k dir`, un programma di Windows) in
  cima all'elenco compare la riga "Esegui:", già attiva: Invio la lancia, come Esegui di Windows,
  con la cartella aperta come cartella di lavoro. I nomi senza percorso si cercano prima nella
  cartella aperta, poi nel PATH e tra i programmi registrati. Una cartella resta una navigazione; ↓
  passa alle cartelle trovate. Sotto "Esegui:" non c'è più la riga che ripeteva il comando con
  l'icona di una cartella.
- **Il launcher, l'icona e il menu dei preferiti** (si accende con l'opzione "Icona di [z]f
  all'avvio di Windows", in Avvio e aggiornamenti, spenta di predefinito: accesa avvia subito l'icona e la
  tiene a ogni accesso a Windows, spenta la toglie; a mano si avvia con `z-f.exe --icona`): un'icona di
  [z]f nell'area di notifica, tenuta da un
  processo a parte che non apre finestre e non usa Direct3D (1,7 MB di memoria privata, pronta in
  circa 22 ms). Se all'accesso a Windows l'area di notifica non è ancora pronta, l'icona riprova ogni
  3 secondi. Un clic, col sinistro o col destro, apre una finestra senza cornice col menu dei
  preferiti, un separatore e Nuova finestra, Opzioni… e Chiudi (che toglie l'icona). Con [z]f acceso
  la apre il processo che c'è; con [z]f spento parte un processo solo per il menu (WARP, primo frame
  in circa 42 ms, 20 MB di memoria privata) e finisce con lui; si apre anche con `--menu=x,y`. Una
  cartella si apre in [z]f, un file con la sua app, un errore compare come avviso nella finestra di
  [z]f; Esc, un clic fuori o un'altra finestra lo chiudono.

### Ottimizzazioni

- **L'icona di [z]f è "[f]":** nella finestra, nella barra delle applicazioni e vicino
  all'orologio. Prima era "[z]", la sigla della suite; ora ogni app ha la sua lettera fra le
  parentesi quadre, nello stesso blu del tema. Il file pesa 7,4 KB (prima 8,7).
- **La conferma sul posto uguale per preferiti e profili:** "Togli?" accanto al cestino di un
  preferito si clicca come il cestino, come già "Elimina?" nella tendina dei profili. La conferma si
  toglie allo stesso modo nei due posti: uscendo dalla voce o dalla finestra, con Esc o con un
  altro tasto (anche Maiusc da solo), con un clic altrove; un tasto tenuto premuto o il secondo clic
  di un doppio clic non la toccano. Canc con "Togli?" acceso toglie solo la domanda, senza mandare
  nel Cestino i file selezionati. Con la rotellina sulla tendina dei profili la domanda non resta
  su una voce che non si vede più.
- **Scheda trascinata, guide visibili:** appena si trascina una scheda compare al centro di ogni
  riquadro una croce di guide (sinistra, destra, sopra, sotto e "sposta qui"); quella sotto il mouse
  si colora e al rilascio la cartella si affianca da quel lato, o passa in quel riquadro. Mancano le
  guide che non si possono usare (un riquadro già al minimo, l'unica scheda del riquadro). Prima la
  divisione si vedeva solo avvicinandosi ai bordi, senza sapere dove rilasciare; ora fuori dalle
  guide non succede niente.
- **Aggiornamenti dal repository della suite:** [z]f ora vive in `Zyruel/-z-`, con le altre app
  di [z], e cerca gli aggiornamenti lì, riconoscendo le sue Release (tag `z-f-v…`, e ancora `v…`)
  e ignorando quelle delle altre app. Chi aggiorna a questa versione continua a ricevere gli
  aggiornamenti da solo; una copia più vecchia non vedrà le versioni successive e andrà scaricata a
  mano.
- **Esc sulla barra di scorrimento:** trascinando il cursore della barra di scorrimento della lista
  (o dell'anteprima di una cartella), Esc lo lascia e la lista torna dov'era prima della pressione,
  come per il bordo di una colonna o il rettangolo di selezione.

### Correzioni

- **Aggiornamenti fermi dopo aver chiuso una finestra:** chiusa la finestra che aveva chiesto il
  controllo prima della risposta, nelle opzioni delle altre l'anello girava senza fine, i clic
  sull'icona non facevano niente e il controllo di ogni giorno non ripartiva fino al riavvio di
  [z]f. Ora la risposta arriva lo stesso, e si può controllare di nuovo da qualunque finestra.

## 1.0.0-beta.13 (dicembre 2026)

### Novità

- **Nuovo file:** nel menu col tasto destro, o con Ctrl+Shift+F, crea "Nuovo file.txt", vuoto, e
  parte subito la rinomina; Ctrl+Z lo toglie, finché non ci si scrive, senza passare dal Cestino.
- **Finestre riaperte dopo un crash:** le finestre e le loro schede si salvano mentre si lavora;
  se [z]f si chiude male (un crash, una chiusura forzata) al riavvio tornano tutte, anche con
  "Schede riaperte all'avvio" spento, con un avviso. Con l'opzione accesa ora si riaprono tutte le
  finestre, non solo la prima.
- **Profili con tutte le finestre:** un profilo salva tutte le finestre aperte, ognuna con le sue
  schede, la sua anteprima, la sua posizione e le sue misure. Aprirlo "al posto delle schede"
  rimette le finestre com'erano: quelle che mancano si aprono, quelle in più si chiudono; "in una
  finestra nuova" le apre tutte accanto a quelle che ci sono. I profili di prima (una finestra) si
  aprono come prima.
- **Riquadri affiancati:** "Dividi a destra" (Alt+Shift+→) e "Dividi in basso" (Alt+Shift+↓),
  anche nel menu delle schede, dividono la finestra in riquadri, ognuno con le sue schede, la sua
  riga del percorso, la sua lista e la sua anteprima; si divide quante volte si vuole, finché un
  riquadro resta abbastanza grande. Un clic attiva un riquadro, F6 e Shift+F6 passano da uno
  all'altro, il bordo tra due riquadri si trascina (doppio clic: metà e metà), e un riquadro si
  chiude con la sua ultima scheda. Ogni riquadro vede da solo i cambiamenti della sua cartella e
  di quella mostrata dalla sua anteprima (copiare un file lì lo fa comparire subito), anche dopo
  che la sua unità è stata tolta e rimessa, e in Icone ha le sue miniature, anche se non è quello
  attivo. Un avviso (una cartella cancellata o spostata da fuori) compare nella barra del riquadro
  che riguarda. Un riquadro in più costa circa 1 MB di
  memoria e 0,3 MB sulla scheda video.
- **Riquadri nei profili e nelle finestre riaperte:** un profilo salva anche la divisione di ogni
  finestra in riquadri, con le loro misure e, per ogni riquadro, schede, cartelle e anteprima;
  aprirlo ricrea la disposizione, anche "in una finestra nuova". Lo stesso per le schede riaperte
  all'avvio, dopo un aggiornamento e dopo un crash. Una finestra salvata più piccola dei suoi
  riquadri si allarga quanto serve. I profili e le schede di prima (senza riquadri) si aprono come
  prima, un riquadro solo.
- **Trascinare tra i riquadri e le schede:** i file si trascinano da un riquadro all'altro, anche
  sulla loro anteprima, sul percorso e sulle loro schede (che si aprono, fermi mezzo secondo), con
  le regole di sempre: stessa unità sposta, altra unità copia, e Ctrl+Z annulla. Le schede si
  trascinano: cambiano posto nella fila (una linea dice dove), passano alla fila di un altro
  riquadro e, portate sul bordo di un riquadro, lo dividono da quel lato; lasciate fuori dalla
  finestra si aprono in una finestra nuova, sulla loro cartella; Esc annulla.
- **Schede allineate nel primo riquadro:** la prima scheda del riquadro in alto a sinistra
  comincia dove comincia il suo riquadro, come quelle degli altri, e non più dopo ⚙ e i profili.
  ⚙, profili e il pulsante della barra laterale (▯, spostato qui dalla riga del percorso) stanno ora
  insieme in alto a sinistra, sopra la barra laterale: con la barra stretta il nome del profilo si
  accorcia (resta l'icona), con la barra nascosta le schede cominciano dopo il blocco; ▯ non si
  sposta quando si mostra o si nasconde la barra. Con la barra laterale aperta la finestra non si
  stringe più sotto 490 px invece di 420 (la barra si restringe fino a 150 e il riquadro ha almeno
  340), perché la fila di schede abbia sempre posto; mostrare la barra in una finestra più stretta
  la allarga.

### Ottimizzazioni

- **Più riquadri, meno riletture:** attivare un riquadro su "Questo PC" o dentro uno zip non
  rilegge più niente, e due riquadri che cambiano a giro non si fanno aspettare a vicenda. La
  disconnessione di un'unità di rete aspetta al più 5 secondi in tutto, non per riquadro.

- **Nuova cartella e Nuovo file anche nel menu di un file:** valgono per la cartella mostrata, e
  non serve più cercare uno spazio vuoto nella lista.

- **Nuova finestra nello stesso programma:** Ctrl+N (e un profilo aperto in una finestra nuova)
  non avvia più un altro [z]f: la finestra nasce dentro quello già aperto, con il suo contenuto in
  circa 10 ms invece di un avvio intero, e costa circa 11 MB di memoria e 15 della scheda video
  invece di 75 e 27: tutte le finestre disegnano con la stessa scheda video già pronta. Ogni
  finestra resta indipendente: un menu di Windows aperto in una non ferma le altre. Se una finestra
  nuova non riesce a partire, un avviso lo dice in quella da cui la si è chiesta.

- **Cartelle aperte da fuori nello stesso programma:** con più finestre, una cartella aperta con un
  doppio clic o da un altro programma diventa una scheda della finestra usata per ultima; con
  l'opzione "Una finestra per ogni cartella aperta da fuori" la finestra nuova nasce dentro il
  [z]f già aperto invece di avviarne un altro. Anche chiusa la prima finestra, le cartelle
  continuano ad arrivare a quelle rimaste.

- **"Aggiorna" riapre tutte le finestre insieme:** si chiudono tutte e ripartono in un [z]f solo,
  ognuna al suo posto e con le sue schede.

- **Le impostazioni valgono subito in tutte le finestre:** tema, testo, colonne, estensioni e le
  altre opzioni cambiate in una finestra arrivano anche alle altre aperte; barra laterale e
  anteprima (aperte, misure, posizione) restano di ogni finestra. Un profilo salvato o eliminato in
  una finestra si vede subito anche nelle altre.

- **Le voci che tolgono qualcosa stanno da sole nei menu:** "Sposta nel Cestino", "Togli dai
  preferiti", "Disconnetti" ed "Elimina percorso di rete" sono in un gruppo loro, separato dalle
  altre voci e in fondo alle azioni di [z]f (prima di Proprietà e Altre opzioni…), così non si
  prendono per sbaglio al posto di "Rinomina" o "Sposta giù".

- **Indietro e Avanti ritrovano la voce:** tornando in una cartella con Alt+← o Alt+→ il cursore
  è sulla voce su cui era lasciandola, non sulla prima, da qualunque salto si torni.

- **Miniature con due finestre in Icone:** scorrendo, ogni finestra si riprende le sue richieste
  in coda in meno di metà del tempo di prima, e i thread delle miniature aspettano meno.

- **Per chi compila con zig:** `build_zig.bat` mostra gli avvisi (`-Wall -Wextra`), scrive anche
  in un file a scelta, con o senza `ZF_DEV`, e con `verifica` controlla le due varianti senza
  scrivere l'exe.

### Correzioni

- **Ogni finestra riaperta torna com'era:** un profilo e le finestre riaperte (all'avvio, dopo un
  aggiornamento o un crash) salvano anche la barra laterale di ogni finestra (aperta, larghezza,
  Preferiti e Unità aperti) e la vista delle cartelle nell'anteprima: prima ogni finestra riaperta
  prendeva quelle dell'ultima che le aveva cambiate. Profili e schede di prima, senza queste
  impostazioni, si aprono come prima.
- **Sessione salvata meglio:** con una finestra chiusa che aspetta la fine di una copia, quella che
  si riapre dopo è l'ultima che si vedeva, non quella nascosta. Dopo un aggiornamento o un crash le
  altre finestre sono già nel file mentre aspettano di aprirsi; se una finestra nuova non parte, o
  `schede.txt` non si apre all'avvio per un attimo, la sessione di prima non si perde; un
  installer che chiede di chiudere le app senza chiuderle non nasconde un crash successivo.

- **Scheda trascinata fuori dalla finestra:** la finestra nuova nasce dove si è lasciato il mouse
  anche con la barra delle applicazioni in alto o a sinistra; Esc con la scheda solo premuta non
  svuota più selezione o filtro; con "Vai a" aperto non c'è bersaglio per la scheda né per i file.
  Con la scheda in mano, anche solo premuta, la tastiera, la rotellina di lato, il doppio clic
  centrale e i tasti laterali non agiscono sotto (volume e musica funzionano); se la divisione non
  può riuscire la scheda non lascia il suo posto; negli angoli di un riquadro vince il lato più
  vicino; il tasto destro su un bordo (tra due riquadri, della barra laterale o dell'anteprima) non
  apre menu né attiva un riquadro; il tooltip di una scheda dice che si trascina.

- **GPU persa:** con la GPU persa il ciclo dei messaggi non gira a vuoto; una finestra che resta sul
  suo WARP riprova la GPU ogni 5 s; i ripristini di fila hanno una pausa.

- **Memoria della GPU dopo la chiusura della prima finestra:** se la prima finestra si chiudeva
  mentre la GPU stava ancora partendo, con altre finestre aperte, il device preparato per lei
  restava fino alla fine del programma (circa 26 MB di memoria video). Ora si libera.

- **Miniature vuote nell'anteprima di una cartella:** con la lista in Icone piccole a finestra
  ingrandita e l'anteprima stretta, le miniature dell'anteprima restavano vuote, perché la lista
  occupava tutti i posti. Ora l'anteprima ha i suoi (16 MB di memoria video in più a 100%, 49 a
  175%, solo mentre è in Icone), e quelli della lista seguono solo la sua misura: al 20% sono migliaia.

- **Cartella rinominata su un'unità di rete collegata:** una cartella su `Z:` (o su un'unità
  creata con `subst`) rinominata o spostata da fuori faceva passare la lista al percorso
  `\\server\…`, e una rinomina che cambiava solo le maiuscole diceva "Cartella spostata in". Ora
  la lista resta su `Z:\…`.
- **Giunzione aperta come cartella e rinominata da fuori:** la lista passava alla cartella a cui
  la giunzione porta; ora segue il nome nuovo.

- **Annulla dopo una nuova cartella rinominata più tardi:** Ctrl+Z annullava insieme la creazione
  e la rinomina, e una cartella riempita intanto finiva tutta nel Cestino. Ora creazione e
  rinomina sono una voce sola solo se la rinomina è quella che parte da sola subito dopo.
- **Nuova cartella due volte di fila** prima che la lista si rileggesse: la seconda dava "esiste
  già un elemento con questo nome"; ora prende il numero dopo, "Nuova cartella (2)".
- **Cartella aperta rinominata cambiando solo le maiuscole** ("Foto" → "foto"): titolo e percorso
  restavano col nome di prima; ora lo seguono, senza avviso.
- **F5 riconta anche le sottocartelle:** dopo un file messo in una sottocartella, F5 non ricontava
  la sua dimensione nella colonna Dimensione prima di un minuto; ora la riconta subito, e intanto
  resta quella di prima, anche nell'ordine.
- **Avvisi più chiari:** un errore creando un file o una cartella, o rinominando, dice quale
  elemento e dove; annullare o ripetere la creazione di una cartella o di un file dice in quale
  cartella; un annullamento con una parte nel Cestino e il resto eliminato per sempre lo dice,
  invece di "di nuovo in"; il secondo clic su "[z]f al posto di Explorer" mentre il registro si sta ancora
  modificando lo dice, invece di non fare niente.
- **"[z]f al posto di Explorer" con più finestre:** l'interruttore cambiato in una finestra si
  aggiorna anche nelle opzioni aperte nelle altre.
- **Profili:** aprendo la tendina mentre un'altra finestra salvava un profilo, l'elenco poteva
  tornare quello di prima.
- **Preferito non raggiungibile:** col mouse sopra, il cestino spingeva a sinistra il glifo rosso e
  un clic rapido sul glifo toglieva il preferito invece di aprire il suo menu. Ora il glifo resta
  fermo e il cestino compare alla sua sinistra; e se il glifo, o l'anello di un file che si apre in
  rete, arriva col mouse già sopra, si mette lui a sinistra del cestino, che non salta.
- **Pannello F12:** hover, manina, clic e rotellina non arrivano più a ciò che il pannello copre;
  con l'anteprima in basso il pannello scende fino in fondo e mostra molte più righe.
- **Colonne di Dettagli:** allargando una colonna lo spazio lo cede Destinazione, come detto, e il
  nome non si stringe finché Destinazione può cedere.
- **Menu lunghi in una finestra bassa:** il menu di un file (che ha i separatori) non scorreva e
  le ultime voci, Proprietà e Altre opzioni…, non si raggiungevano; ora scorre, senza una linea
  come prima riga e con la barra di scorrimento lunga sempre uguale.
- **Rinomina di una voce più alta della lista** (Icone grandi con la lista bassa): la casella
  finiva sotto le barre in fondo; ora la lista scorre fino al nome, e ci resta anche ridimensionando
  la finestra.
- **Più finestre:** chiudendone una si libera anche la sua icona; un riavvio per l'aggiornamento
  non si segna più se la finestra non si riavvia; una finestra che parte su un WARP suo riprova la
  GPU come le altre; dopo una GPU persa il WARP di una finestra si crea su un thread, senza fermare
  l'interfaccia; le icone arrivate insieme occupano il contesto Direct3D una volta sola.
- **Questo PC in più riquadri:** una chiavetta che arriva o va via compare subito in tutti i
  riquadri su Questo PC, non solo nell'attivo.

## 1.0.0-beta.12 (dicembre 2026)

### Novità

- **Unità in Questo PC** (issue #13): i nomi sono quelli di Windows ("Windows (C:)",
  "Condivisione (G:)") invece della sola lettera, e le unità e i percorsi di rete mostrano dove
  portano (`\\server\condivisione`) nella colonna Destinazione, che si clicca per aprirli.

### Ottimizzazioni

- **Ricarica di una cartella grande con molte voci selezionate:** ritrovare la selezione dopo F5,
  o dopo file aggiunti o tolti da fuori, costava fino a 28 ms con 30.000 voci selezionate, e la
  finestra restava ferma intanto; ora tutta la ricarica la ferma circa 2 ms.
- **Una lettura sola dopo Nuova cartella, rinomina, Annulla e copia "nome (2)":** in una cartella
  locale si rileggeva la cartella due volte per mettere il cursore sulla voce; ora basta la
  rilettura che segue il cambiamento. Lo stesso riaprendo la cartella con una voce che aspetta la
  rinomina.
- **Una lettura in meno cambiando cartella subito dopo un cambiamento:** se la cartella che si
  lasciava era appena cambiata (un file creato o copiato da fuori), quella in cui si arrivava si
  rileggeva una seconda volta poco dopo l'apertura. Lo stesso passando a un'altra scheda.
- **Dissolvenze leggere dove un fondo compariva di colpo:** la voce attiva dei menu e di "Vai a",
  i glifi salva ed elimina della tendina dei profili, il fondo del cestino dei preferiti e del
  glifo "unità scollegata" nella barra laterale entrano in dissolvenza, come l'hover della lista.

### Correzioni

- **Aggiornamento in tempo reale, appena aperta una cartella:** un file o una cartella creati,
  rinominati o eliminati mentre la cartella si apriva (o subito dopo, prima che [z]f cominciasse a
  osservarla: in rete anche secondi) ora compaiono; prima restavano fuori fino al cambiamento
  successivo.
- **Cartella aperta spostata due volte:** [z]f segue anche il secondo spostamento, durante
  l'apertura di un'altra cartella e no; prima restava sul percorso del primo, che non c'era più.
  Se intanto si stava aprendo proprio la cartella spostata o una cartella dentro di lei, la lista
  va al percorso nuovo.
- **Rinomina che cambia solo le maiuscole durante una riapertura** (in rete): il nome nuovo
  compare; prima restava quello vecchio fino al cambiamento successivo.
- **Pannello F12:** il mouse sopra il pannello non mostra più il tooltip della voce che sta
  sotto, disegnato sopra i valori da leggere.
- **Caselle di testo col mouse** (issue #14): in "Vai a", nel nome di un profilo nuovo, nella
  ricerca delle opzioni e nella rinomina il clic mette il cursore dove si clicca, trascinando si
  seleziona e il doppio clic seleziona una parola; prima ci si spostava solo con le frecce.
- **Profili, conferma dell'eliminazione:** il secondo clic su "Elimina?" conferma anche se arriva
  subito dopo il primo, purché non sia il secondo clic di un doppio clic (che conta ancora come
  uno solo, come il cestino dei preferiti). Prima un secondo clic rapido ma in un altro punto si
  perdeva, e un doppio clic sul cestino scivolato appena fuori apriva il profilo al posto delle
  schede (o, sull'ultimo profilo, la casella del nome di "Crea profilo…").
- **Profili in una finestra nuova:** un profilo appena salvato o aggiornato, aperto subito "in una
  finestra nuova", si apre com'è stato salvato appena è scritto in `profili.txt`; prima la
  finestra nuova poteva trovare la versione di prima o dire "non trovato". Se il file non si
  scrive, un avviso lo dice. Vale anche per due profili di fila: ognuno nella sua finestra.
- **Nuova finestra che non parte:** se Windows non riesce ad avviarla ("Nuova finestra", un profilo
  in una finestra nuova, Esplora file da uno zip), un avviso lo dice col codice; prima non
  succedeva niente.
- **Registro dei rallentamenti:** il menu della finestra aperto con Alt+Spazio non compare più come
  "messaggio lento" lungo quanto resta aperto.
- **Percorsi di rete verso una cartella su un'unità con lettera** (`C:\…`): non hanno più il glifo
  "non raggiungibile (codice 144)" quando si aprono; in Questo PC hanno il loro nome, il loro
  tooltip e la loro anteprima, non quelli di C:; e non danno più il loro nome al primo segmento
  del percorso delle cartelle su C: (prima: "Questo PC › nome del percorso › Users").
- **"Ricollega…" e preferiti-file:** con "Ricollega…" su un'unità o un percorso di rete, un file
  della stessa condivisione cliccato e ancora in attesa della rete si apre quando torna, invece di
  rimettere il glifo; e un file cliccato durante "Ricollega…" sul suo preferito si apre una volta
  sola anche se si apre prima che "Ricollega…" finisca (prima due).
- **File e cartelle trascinati sui preferiti:** se qualcosa non si aggiunge, l'avviso dice quale
  elemento e perché ("Impossibile aggiungere ai preferiti note.txt: percorso non trovato (codice 2)
  (e altri 2)"), anche quando gli altri si
  aggiungono; prima diceva sempre "i file non si trovano sul disco", e solo se non si aggiungeva
  niente.
- **Preferiti-file:** un file diventato cartella, cliccato mentre si va in un'altra cartella, lo
  dice con un avviso invece di non fare niente; l'anello di attesa compare dopo il suo tempo e fa
  il suo giro per ogni file cliccato, non solo per l'ultimo; un clic sul file durante "Ricollega…"
  lo apre anche se il primo controllo del file era partito prima che la rete tornasse.
- **Copia nella stessa cartella ("nome (2)"):** il cursore non va sulla copia se intanto si è
  cambiata la selezione, anche quando le voci selezionate tornano allo stesso numero di prima.
- **Nuova cartella, poi clic sul preferito della stessa cartella:** la cartella nuova resta da
  rinominare (e l'avviso di una copia nascosta resta), invece di perdersi.
- **Cartella che non si apre:** se si clicca un'altra cartella che poi non si apre (un preferito
  di rete spento), i cambiamenti arrivati intanto nella cartella in cui si resta si vedono subito;
  prima si perdevano fino al cambiamento dopo, e una Nuova cartella appena creata poteva aprire la
  rinomina molto più tardi.
- **Avvisi arrivati mentre una cartella si apre** (un preferito-file diventato cartella, l'esito
  di una copia): restano quando la cartella arriva; prima sparivano subito, senza che si vedessero.
- **Copia "nome (2)" incollata nell'anteprima di una cartella e nascosta dal suo filtro:** l'avviso
  dice dov'è ("Copie create, la prima è …, nascosta dal filtro"); prima diceva solo "2 elementi
  copiati in …". Più in generale un incolla o un rilascio nell'anteprima di una cartella non dice
  più "N elementi copiati in …": l'esito si vede lì.
- **Cartella aperta rinominata o spostata da fuori mentre se ne apre un'altra:** "caricamento…" non
  resta più per sempre; se l'altra non si apre, la lista segue la cartella al nome nuovo (anche
  cambiando scheda nel frattempo), e se si apre Indietro porta al nome nuovo. Eliminata nello
  stesso momento, non sostituisce più la cartella chiesta con quella sopra.
- **"Ricollega…" mentre una cartella di rete si sta ancora aprendo:** riuscito, apre la cartella
  invece di dire solo "ricollegata".
- **Clic sulla destinazione di un collegamento** mentre la cartella cambia da fuori (Download che
  riceve un file tra pressione e rilascio): apre la cartella, prima non succedeva niente.
- **Anteprima di un XML stretta:** un elemento chiuso con un tag lungo taglia con "…" anche il tag
  che chiude, che prima usciva dal bordo, e del tag che apre resta l'inizio invece del solo "…>".
- **File temporanei:** un `.tmp` lasciato nella cartella delle impostazioni da una finestra chiusa
  a metà salvataggio si toglie al salvataggio dopo di quel file.
- **Selezione col rettangolo:** col tasto premuto e il mouse fermo, cambiando cartella due volte
  con Alt+↑ la terza non viene più presa per quella su cui si era premuto (lo stesso per il clic
  sulla destinazione di un collegamento); e un rettangolo partito
  dallo spazio vuoto si chiude, invece di partire da sotto la lista, se Ctrl+rotellina passa a
  Elenco (o da Elenco a Dettagli e Icone).
- **Schede chiuse col mouse:** con la finestra di un'altra app sopra la barra delle schede (una
  sempre in primo piano), il mouse lì non tiene più ferme le larghezze delle schede.

## 1.0.0-beta.11 (dicembre 2026)

### Novità

- **Profili:** le schede di una finestra e la sua anteprima (aperta, a destra o in basso, con le
  sue misure) si salvano con un nome e si riaprono con un clic. Il pulsante dopo ⚙ (o
  Ctrl+Shift+P) apre la tendina: i profili, con la spunta su quello in uso, e "Crea profilo…",
  che diventa una casella per il nome. Sulla voce sotto il mouse, salva aggiorna il profilo con le
  schede di adesso ed elimina lo toglie (al secondo clic). Un profilo si apre al posto delle
  schede della finestra o, con l'opzione "Un profilo si apre", in una finestra nuova. I profili
  stanno in `profili.txt`, nella cartella delle impostazioni, e si possono modificare a mano; due
  finestre che salvano profili non si cancellano a vicenda.
  In una finestra stretta, o con molte schede, il nome sul pulsante si accorcia fino a sparire.
- **File tra i preferiti:** "Aggiungi ai preferiti" c'è anche nel menu di un file, e i file
  trascinati sui preferiti si aggiungono come le cartelle. Il preferito ha l'icona del file; un
  clic lo apre con la sua app, il clic centrale (o Ctrl+clic) apre in una nuova scheda la cartella
  che lo contiene, con il file selezionato, e nel suo menu "Apri percorso file" fa lo stesso nella
  scheda attuale. Si sposta e si toglie come una cartella. Uno zip si apre come una cartella, come
  nella lista. I preferiti di prima restano com'erano. Un preferito-file che non c'è più lo dice un
  avviso; uno su una rete spenta ha l'icona rossa come le cartelle. Un preferito nascosto (file o
  cartella) ha l'icona attenuata, come nella lista. Se dopo il clic il file non si apre subito (una
  rete appena caduta può tenerlo fermo 20–45 s), accanto alla voce gira l'anello finché si apre o
  arriva l'icona rossa; un file che si apre subito non lo mostra.
- **Copia nella stessa cartella:** copiando e incollando un file o una cartella dove già si trova
  (o trascinandolo lì con Ctrl) non compare più la finestra di Windows "la cartella di
  destinazione e quella di origine coincidono": la copia si chiama "relazione (2).docx", poi
  "relazione (3).docx", e un nome che finisce già con " (2)" passa a " (3)", come in Windows. Il
  cursore va sulla copia (se intanto non si è selezionato altro); se un filtro la nasconde lo dice
  un avviso, anche quando intanto si è selezionato altro e il cursore resta dov'è. Ctrl+Z la
  toglie. Da un'altra cartella su un nome che c'è già resta la domanda di Windows (sostituire,
  saltare o tenerli tutti e due).

### Ottimizzazioni

- **Chiudere più schede di fila:** chiudendo una scheda col mouse sulla barra, le altre restano
  larghe com'erano finché il mouse non esce dalla barra, così la × della scheda dopo arriva sotto
  il mouse e si chiudono più schede senza spostarlo. Clic rapidi chiudono più schede ma non
  l'ultima: la finestra si chiude solo con un clic non in fretta.
- **Backspace non risale più alla cartella superiore:** toglie solo l'ultima lettera del filtro
  per nome, e senza filtro non fa niente. Per la cartella superiore resta Alt+↑.

### Correzioni

- Con un menu aperto, il clic centrale chiude solo il menu: prima chiudeva anche la scheda sotto,
  o apriva in una nuova scheda la cartella sotto.
- Shift, Ctrl e Alt premuti da soli non chiudono più il menu: tenendo Shift al clic su "Sposta nel
  Cestino" il file va davvero nel Cestino, invece di chiudere il menu e cambiare la selezione.
- Il tooltip sparisce quando un'altra app passa davanti (Alt+Tab), anche se il mouse resta sopra
  [z]f (i tooltip compaiono solo a finestra attiva), e quando una ricarica porta un'altra voce
  sotto il mouse fermo: prima restava col nome della voce di prima, o vuoto. Se sotto il mouse
  resta la stessa voce, il tooltip resta e si aggiorna (un file che si scarica).
- Una cartella che cambia mentre si tira il rettangolo di selezione (Download durante uno
  scaricamento) non lo chiude più: il rettangolo continua, con la selezione di prima del clic, e
  parte ancora dalla voce dove era partito anche se sopra arrivano o spariscono file.
- Il pannello F12 resta sempre nella finestra: con molte righe, o in una finestra bassa, le righe
  vanno in più colonne affiancate invece di uscire in alto.
- Nell'anteprima di un JSON o di un XML, un nodo chiuso con una chiave lunga in un pannello
  stretto taglia la chiave con "…", così "{ … N voci }" si vede e si clicca per riaprirlo.

## 1.0.0-beta.10 (novembre 2026)

- **Tema chiaro:** nelle opzioni, sezione Aspetto, "Tema" sceglie tra **Come Windows**
  (predefinito: chiaro o scuro come le app di Windows, e cambia da solo quando lo si cambia in
  Windows), **Scuro** (quello di sempre) e **Chiaro**. Cambia subito tutta la finestra, cornice
  compresa, e il menu completo di Windows col tasto destro.
- **Unità e percorsi di rete che non si aprono, subito visibili:** nella barra laterale, al posto
  dello spazio libero, un'unità o un percorso di rete che non si apre (server spento, credenziali
  rifiutate) ha un'icona rossa di unità scollegata; la hanno anche i preferiti lì sopra e quelli su
  una lettera che non c'è più (una chiavetta tolta). Il tooltip dice il perché; un clic ci riprova.
  Aprendo una di queste voci non compare più l'avviso rosso in fondo: lo dice già la voce.
  - L'icona si clicca: un menu propone **Ricollega…** (se servono nome utente e password li chiede
    Windows, e lì si possono anche cambiare) o di togliere la voce (dai preferiti, disconnettere
    l'unità, eliminare il percorso di rete, che va nel Cestino e torna con Ctrl+Z). "Ricollega…" c'è
    anche nel menu col tasto destro. Nei preferiti sotto il mouse si vedono sia il cestino sia
    l'icona.
  - Ricollegata la voce, l'icona sparisce subito e la voce si apre, ma solo se intanto non si è
    andati in un'altra cartella: in quel caso lo dice un avviso ("Unità G: ricollegata") e si resta
    dove si è.
  - Aprendo una cartella su una condivisione tornata raggiungibile, l'icona sparisce anche dai
    preferiti sulla stessa condivisione.
- **Pannello F12:** mostra anche la memoria del processo (privata e working set, col picco), gli
  oggetti GDI e USER in uso, col picco, il tempo dell'impaginazione del Markdown e quante volte
  l'atlante dei glifi si è riempito; e i tempi del cambio di tema, di "Ricollega…" (dal clic
  all'esito) e della copia del testo dell'anteprima.
- **Selezionare e copiare il testo nell'anteprima:** trascinando col mouse si selezionano i
  caratteri (oltre il bordo alto o basso il testo scorre), il doppio clic prende la parola, il
  triplo clic la riga, Shift+clic allunga la selezione. Con la tastiera nell'anteprima (dopo un
  clic nel testo) Ctrl+C copia la selezione esattamente com'è nel file, tabulazioni e a capo
  compresi, anche da un file dentro uno zip; Ctrl+A seleziona tutto il testo letto, Esc toglie la
  selezione e poi ridà la tastiera alla lista. Un clic nella lista e Ctrl+C copia di nuovo i file.
  Col tasto destro sul testo un piccolo menu: Copia e Seleziona tutto.
  Il testo si apre anche un po' più in fretta: una copia in meno.
- **JSON formattato nell'anteprima:** i file `.json` e `.jsonc` hanno i colori della sintassi
  (chiavi, stringhe, numeri, true/false/null; commenti e punteggiatura più tenui), nel tema scuro
  e nel chiaro. Gli oggetti e gli array su più righe hanno a sinistra un quadratino: un clic sul
  − li chiude in una riga, `"scripts": { … 4 voci },`, un clic sul + (o su "… 4 voci") li riapre.
  Un file non valido o troppo grande si colora fin dove si capisce. Si spegne nelle opzioni,
  "Anteprima formattata".
- **XML formattato nell'anteprima:** anche i file XML hanno i colori della sintassi (tag,
  attributi, valori, entità come `&amp;`; commenti e segni più tenui) e gli elementi su più righe
  si chiudono e si riaprono col quadratino: `<PropertyGroup> … 2 voci </PropertyGroup>`. Vale per
  `.xml`, `.xaml`, `.svg`, `.config`, `.manifest`, i progetti di Visual Studio (`.csproj`,
  `.vcxproj`, `.vbproj`, `.fsproj`, `.props`, `.targets`, `.filters`) e `.resx`, `.nuspec`,
  `.natvis`, `.xsd`, `.xsl`, `.xslt`, `.plist`, `.xlf`. Come per il JSON, un file sbagliato o
  troppo grande si colora fin dove si capisce, e l'interruttore è lo stesso.
- **Markdown letto nell'anteprima:** i file `.md` e `.markdown` si vedono come un documento e non
  come testo coi segni: titoli più grandi, grassetto, corsivo, barrato, link nel colore d'accento,
  elenchi coi pallini e i numeri, citazioni con la barra a sinistra, codice su un fondo suo, linee;
  le righe di un paragrafo vanno a capo alla larghezza del pannello. Le tabelle hanno la griglia
  come su GitHub (bordi intorno alle celle, righe alterne, intestazione in grassetto, colonne
  allineate a sinistra, al centro o a destra come dice il file); se il pannello è stretto le
  colonne si stringono e il testo va a capo dentro le celle, e quando neanche così ci sta la
  tabella scorre di lato senza spezzare le parole: con la rotellina orizzontale, con
  Shift+rotellina o con la barra che compare sotto la tabella col mouse sopra; un'ombra al bordo
  dice che di lato c'è altro, e selezionando oltre il bordo la tabella scorre. Copiando da una
  tabella, tra le celle c'è una tabulazione: incollata in un foglio di calcolo, ogni cella va
  nella sua. L'intestazione
  YAML resta come nel file. Scorre con la rotellina. Il testo si seleziona come quello semplice
  (trascinando, doppio clic sulla parola, triplo clic sul paragrafo, Shift+clic, Ctrl+A) e Ctrl+C
  copia il testo che si vede, senza i segni: le righe di un paragrafo unite, un a capo tra i
  blocchi, come da un browser. L'interruttore è lo stesso, "Anteprima formattata", e ora la sua
  descrizione nomina anche il Markdown.
- **Meno memoria con l'anteprima di una cartella o di un Markdown:** circa 8 MB in meno di memoria
  condivisa della scheda video (da 16,4 a 8 MB) e di memoria del processo.
- **Correzioni:**
  - Shift+F10 apre il menu e il primo Esc lo chiude. Prima Windows entrava anche in una modalità
    menu invisibile: il primo Esc chiudeva solo quella, e il menu completo di Windows poteva
    restare a schermo senza più chiudersi. F10 da solo non fa più niente;
  - Alt premuto e rilasciato da solo non fa più niente. Prima Windows entrava nella stessa modalità
    menu invisibile, e i tasti dopo (una lettera per il filtro) non arrivavano a [z]f fino a Esc. Il
    menu della finestra (Sposta, Riduci a icona…) resta con Alt+Spazio;
  - il menu aperto col tasto Menu comincia sempre dalla prima voce. Prima poteva avere evidenziata
    la voce su cui era il mouse in un menu usato prima (anche un altro, come quello delle schede),
    e Invio eseguiva quella;
  - se la rete cade con una cartella di rete aperta, la lista resta com'è e la voce di rete nella
    barra laterale prende l'icona rossa; F5 riprova. Prima [z]f diceva "La cartella è stata
    eliminata o spostata", passava alla cartella sopra e la toglieva dai suggerimenti di "Vai a";
  - `build_zig.bat` compila di nuovo: alle intestazioni di zig mancava un'interfaccia di WIC usata
    dall'anteprima delle immagini.

## 1.0.0-beta.9 (novembre 2026)

- **Colonne a scelta:** col tasto destro sull'intestazione si scelgono le colonne da mostrare tra
  Destinazione, Tipo, Data modifica, Data creazione, Dimensione e Attributi (Nome c'è sempre); la
  scelta vale per tutte le cartelle. Colonne nuove:
  - **Tipo:** l'estensione in maiuscolo ("JPG"), "Cartella" per le cartelle; si ordina per
    estensione, poi per nome. In Questo PC è il tipo di unità, come prima (lì le colonne sono solo
    Nome e Tipo: Dimensione era vuota);
  - **Data creazione** e **Attributi** (R H S A C E), dalla lettura della cartella: nessun costo in
    più per aprirla.
  Con la finestra stretta cedono prima le colonne meno usate; in Elenco e Icone l'intestazione
  ordina per le stesse colonne.
- **Estensioni nascoste**, con l'opzione "Estensioni dei file nei nomi" (sezione File): i nomi dei
  file nella lista finiscono prima dell'ultimo punto; tooltip, anteprima e rinomina mostrano il nome
  intero.
- **Filtro per colonna:** con il mouse sull'intestazione di Tipo, Data modifica, Data creazione,
  Dimensione o Attributi compare un imbuto accanto al titolo; il clic apre l'elenco dei valori
  presenti, ognuno col numero di voci, da spuntare (il menu resta aperto mentre si sceglie):
  - **Tipo:** le estensioni, più Cartelle e Senza estensione;
  - **date:** Oggi, Ieri, Questa settimana, Settimana scorsa, Questo mese, Mese scorso,
    Quest'anno, poi gli anni (e Data futura);
  - **Dimensione:** fasce da Vuoti a Oltre 4 GB; le cartelle vanno nella fascia del loro totale,
    se la dimensione delle cartelle è accesa;
  - **Attributi:** uno per attributo.
  Una colonna filtrata ha titolo e imbuto in azzurro; i filtri di più colonne valgono insieme e con
  quello per nome. Restano con le ricariche e l'ordinamento, si tolgono cambiando cartella; Esc
  toglie prima il filtro per nome, poi quelli delle colonne.
- **Gruppi:** "Raggruppa per…", in fondo al menu delle colonne (tasto destro sull'intestazione, in
  ogni vista), divide le voci per Tipo, Data modifica, Data creazione o Dimensione, con gli stessi
  valori e le stesse parole del filtro ("Oggi", "JPG", "Fino a 1 MB"); in Questo PC per tipo di
  unità. Il raggruppamento si ricorda per cartella, come la vista.
  - Ogni gruppo ha un'intestazione col nome e il numero di voci: in Dettagli e Icone sopra le sue
    voci, in Elenco in cima alle sue colonne.
  - I gruppi seguono l'ordine del menu del filtro (le date dal più recente), rovesciato se la lista
    è ordinata per la stessa colonna al contrario; dentro un gruppo vale l'ordinamento della lista.
  - Un clic sull'intestazione chiude o apre il gruppo: le voci di un gruppo chiuso escono dalla
    vista come col filtro (niente selezione, Ctrl+A, contatori). I gruppi chiusi restano con le
    ricariche e il cambio di vista, e si riaprono cambiando cartella.
  - Le frecce passano da un gruppo all'altro saltando le intestazioni e i gruppi chiusi.

- **Barre in fondo allineate:** con l'anteprima in basso, la barretta, i contatori e il controllo
  della vista della barra di stato stanno sopra quelli della banda dell'anteprima, e nelle due
  barre il nome della vista finisce dove finiscono le colonne. Prima il controllo della vista
  dell'anteprima era largo come "Informazioni" anche per una cartella: tutto quello che lo
  precede era spostato, e a destra restava spazio vuoto.
- **L'hover segue la lista:** scorrendo con la rotellina, filtrando o quando la cartella si
  ricarica, il fondo sotto il mouse passa alla voce (o all'intestazione di gruppo) che ora è lì,
  senza aspettare che il mouse si muova.
- **Opzioni:** le righe Dimensione del testo, Barra laterale, Anteprima e Posizione dell'anteprima
  dicono nel tooltip la loro scorciatoia. Le etichette arrivano fino al loro controllo (prima si
  fermavano molto prima, a una misura fissa) e, se non ci stanno, il tooltip le mostra intere.
- **Tooltip:** un titolo lungo (il nome di un file) va a capo tra le parole, non a metà di una.
- **Alt+Shift+P con l'anteprima chiusa** dice dove si aprirà ("Anteprima spostata in basso: si aprirà lì").
- **F5 nella lista** riaccende anche l'osservatore dell'anteprima di una cartella, se si era perso.
- **Filtro e gruppi per Dimensione** in una cartella enorme si aggiornano coi totali delle
  cartelle ogni 250 ms invece di 50: meno lavoro per l'interfaccia mentre il conto va avanti.
- **Testi delle scorciatoie:** cominciano tutti con un verbo ("Passa a quella scheda dopo un
  momento", "Cambia l'ordine dei preferiti").
- **Correzioni:**
  - "Sposta nel Cestino" del menu va sempre nel Cestino: con Shift ancora premuto al clic
    eliminava definitivamente, come Shift+Canc;
  - un doppio clic fuori dalle opzioni o da un menu le chiude e basta: il secondo clic apriva il
    file che c'era sotto;
  - con le opzioni aperte, Shift o le scorciatoie con Alt non riportano più il pannello in cima;
  - il tasto destro con le opzioni o "Vai a" aperti non passa più la tastiera alla lista nascosta
    sotto;
  - passando ad altra finestra (Alt+Tab) mentre si trascina la barra di scorrimento, la lista non
    segue più il mouse senza tasto premuto;
  - trascinando file sopra l'anteprima, quando questa passa a un'altra cartella la destinazione si
    aggiorna subito, non al movimento successivo del mouse;
  - la colonna Destinazione mostra anche i collegamenti creati quando la destinazione non era
    raggiungibile (per esempio verso un'unità di rete non collegata): prima restavano vuoti;
  - un file mostrato da un altro programma ("Apri percorso file") in una cartella già aperta in
    [z]f si vede subito selezionato: prima la finestra si aggiornava solo al primo movimento del
    mouse.

## 1.0.0-beta.8 (novembre 2026)

- **Pannello delle opzioni più leggibile:**
  - scrivendo, la ricerca mostra solo le scorciatoie trovate, in cima al pannello e con le
    lettere trovate evidenziate (prima i risultati restavano in fondo, fuori vista);
  - una barra di scorrimento dice che il pannello continua sotto;
  - le spiegazioni vanno a capo invece di essere tagliate; una scorciatoia troppo lunga per la
    riga ha il testo intero nel tooltip;
  - il passaggio del mouse si vede, su tutta la riga che si clicca; i selettori (dimensione del
    testo, caratteri, posizione dell'anteprima) hanno un fondo da casella;
  - spiegazioni, titoli delle sezioni e versione in un grigio più leggibile; "[z]f al posto di
    Explorer" attivo a metà (con un altro eseguibile, o senza gli zip) lo dice in azzurro;
  - sezioni nuove: "Aspetto" (testo, carattere, animazioni) e "Finestra" (barra laterale e
    anteprima); la barra dei tempi in fondo, in "Diagnostica", dopo le scorciatoie;
  - le opzioni si chiamano con il nome di ciò che accendono: "[z]f al posto di Explorer" (era
    "Usa [z]f…"), "Annullamento anche dopo il riavvio" (era "Annulla dopo il riavvio"), "Schede
    riaperte all'avvio" (era "Riapri le schede…"), "Versioni beta" (era "Ricevi anche le beta");
  - le descrizioni delle scorciatoie cominciano tutte con un verbo ("Va indietro", "Apre le
    proprietà", "Mostra le sottocartelle di quel segmento").
- **"Sposta nel Cestino"** nel menu al posto di "Elimina": lo stesso nome della scorciatoia
  (Canc · Shift+Canc, "Sposta nel Cestino · elimina definitivamente").
- Le note dei tooltip e dell'anteprima ("Clic centrale: nuova scheda", "Accesso negato") sono
  nello stesso grigio delle etichette, più leggibile; così anche "Cartella vuota", "Nessun
  risultato per il filtro", le note di "Vai a", il titolo "Preferiti", lo spazio libero delle
  unità, "Ctrl+D aggiunge", il piede di F12 e la barra dei tempi.
- **Date e dimensioni di una voce selezionata** in un grigio più chiaro, che si legge sul blu
  della selezione (anche la scorciatoia della voce attiva di un menu e la cartella della voce
  attiva di "Vai a").
- **Il nome di un'unità non perde la lettera:** nella barra laterale stretta "Disco locale (C:)"
  diventa "Disco l… (C:)" invece di "Disco local…".
- **Il suggerimento del filtro** ha il punto delle migliaia e il singolare
  per un elemento ("Filtra 1 elemento…", "Filtra 12.345 elementi…"); in una cartella vuota non
  c'è; nell'anteprima di una cartella letta in parte ha il "+" ("Filtra 5.000+ elementi…"), come i
  contatori, che ora hanno anche loro il punto delle migliaia, come il numero delle voci
  selezionate ("12.345 selezionati").
- **Alt+Shift+P** sposta l'anteprima da destra in basso e viceversa; il menu ˅ e il suo tooltip
  mostrano la scorciatoia.
- **Correzioni nell'anteprima di una cartella:**
  - Ctrl+rotellina sopra l'anteprima di un testo o di un'immagine non cambia più la vista della
    lista;
  - il tasto Aggiorna della tastiera, con la tastiera nell'anteprima, rilegge l'anteprima come F5
    (prima rileggeva la lista);
  - una vista scelta dal menu dell'anteprima vale anche se intanto l'anteprima mostra un'altra
    cartella (prima diceva "L'anteprima non mostra più quella cartella");
  - durante una rinomina nella lista non compaiono più i tooltip delle voci dell'anteprima;
  - una vera cartella con un nome come "Backup.zip" si aggiorna da sola anche nell'anteprima;
  - se la cartella cambia mentre si trascina la sua barra di scorrimento, il mouse torna libero.
- **Una cartella che si aggiorna da sola tiene la selezione com'è**, nella lista e
  nell'anteprima, con lo stesso codice: senza nessuna voce selezionata (tolte con Ctrl+clic) non
  seleziona più da sé quella del cursore; se le voci selezionate spariscono, si seleziona quella
  che ne prende il posto, come prima.
- **Messaggi dell'anteprima più precisi:** con l'anteprima in basso e la finestra troppo bassa
  dice "troppo bassa" (non "troppo stretta"); Tab con l'anteprima nascosta per mancanza di spazio
  dice perché, invece di "L'anteprima è chiusa"; il testo incollato nell'anteprima, che non si
  accetta, è segnalato in rosso come un rifiuto; il tooltip del filtro dell'anteprima mostra le
  scorciatoie per darle la tastiera (Tab · clic nel pannello).

## 1.0.0-beta.7 (novembre 2026)

- **L'anteprima di una cartella è una seconda lista.** Non si scende nelle sue sottocartelle, ma
  sulle voci si agisce come nella lista: selezione (clic, Ctrl, Shift, rettangolo), tooltip, menu
  col tasto destro, Copia, Taglia, Incolla, Elimina, Rinomina, Proprietà, trascinamento verso
  fuori e rilascio sopra (su una sottocartella o nella cartella mostrata).
- **La vista dell'anteprima si sceglie:** il controllo in fondo a destra del pannello, prima
  inerte, apre il menu delle viste (Icone grandi, medie, piccole, Elenco, Dettagli, con le
  miniature; nello stesso ordine anche il menu della lista, con Dettagli accanto al controllo);
  anche Ctrl+rotellina sopra il pannello. Una vista per il pannello, uguale per tutte le
  cartelle, che si ricorda.
- **Scorciatoie delle viste nell'ordine del menu, dal basso:** Ctrl+Shift+2 Dettagli, 3 Elenco,
  4 Icone piccole, 5 medie, 6 grandi (prima erano al contrario, 2 Icone grandi … 6 Dettagli).
- **Doppio clic nell'anteprima:** un file si apre; una cartella si apre in una nuova scheda in
  background, come col clic centrale. Nell'anteprima non si scende e la lista resta dov'è.
- **Tab** passa la tastiera tra la lista e l'anteprima (anche un clic nel pannello; Esc la
  riporta alla lista). Il cursore si vede solo dove c'è la tastiera.
- **Filtro nell'anteprima:** in basso a sinistra del pannello, come nella barra di stato della
  lista. Con la tastiera nell'anteprima si scrive lì, e filtra solo le sue voci.
- L'anteprima di una cartella si aggiorna da sola quando la cartella cambia (sulle unità locali).
- **L'anteprima a destra o in basso:** dal nuovo ˅ accanto a ◨ (un piccolo menu con le due
  posizioni) o nelle opzioni ("Posizione dell'anteprima"); ◨ continua ad aprirla e chiuderla dove
  sta, e diventa ⬓ quando è in basso. In basso sta sotto la barra di stato della
  lista, larga quanto la lista, con la sua altezza (il bordo si trascina in verticale, doppio
  clic per quella predefinita); una cartella lì mostra anche la colonna Data. Ognuna delle due
  posizioni ricorda la sua misura.

## 1.0.0-beta.6 (novembre 2026)

- **L'anteprima ha la sua barra in fondo**, fatta come la barra di stato della lista e alla stessa
  altezza: a destra il tipo di contenuto (Dettagli per una cartella, Testo, Immagine,
  Informazioni) e prima i dati, cioè i contatori di cartelle e file con le icone, oppure codifica,
  righe e dimensione di un testo, o misure, dimensione e formato di un'immagine. Il totale di una
  cartella non c'è più nell'anteprima (resta nella colonna Dimensione e nel tooltip), e
  l'anteprima non lo fa più contare.
- **Anteprima a tutta altezza:** come la barra laterale, arriva fino in fondo alla finestra. La
  barra di stato (filtro, contatori, vista) e la barra dei tempi stanno sotto la lista, tra i due
  pannelli, perché parlano della lista; la riga d'informazione dell'anteprima è alla stessa altezza
  della barra di stato. Con la lista stretta il filtro si accorcia invece di finire sotto i
  contatori.
- **Niente più menu ≡:** il pulsante in alto a sinistra è ora ⚙ e apre direttamente le opzioni.
  Le voci del menu stavano già altrove: nuova scheda con "+" e Ctrl+T, "Vai a…" con Ctrl+P o un
  clic sul percorso, anteprima con ◨ e Alt+P, vista nella barra di stato, annulla e ripeti con
  Ctrl+Z e Ctrl+Y o dal menu dello sfondo (dove ora c'è anche "Ripeti", quando serve), "Usa [z]f
  al posto di Explorer" e versione nelle opzioni. Una versione nuova si annuncia con il pallino su
  ⚙, e in fondo alle opzioni "Aggiorna a [z]f …" si clicca per intero. Il tasto destro sullo
  spazio vuoto della barra del titolo apre ora il menu di sistema di Windows.
- **La versione in fondo alle opzioni porta alla sua Release** su GitHub, con le novità e i
  download; data e compilatore della build non ci sono più. Un clic sull'icona accanto controlla
  gli aggiornamenti, e l'anello di punti resta almeno un giro, così si vede anche quando GitHub
  risponde in un attimo. Anche la build di prova controlla, ma solo con quel clic, e non scarica.
- **Nuova finestra con Ctrl+N** (come in Explorer), e nel menu delle schede accanto a "Nuova
  scheda". Prima era solo nel menu ≡.
- **▯ accanto a ←:** il pulsante della barra laterale è sceso dalla barra del titolo alla riga del
  percorso, all'altro capo rispetto a ◨. I due pulsanti dei pannelli sono sulla stessa riga, ognuno
  sopra il pannello che apre. Il doppio clic su ▯, ☆ e ◨ non annulla più il primo clic.
- **Zoom della lista con Ctrl+rotellina:** non cambia più il testo di tutta la finestra, ma solo
  la lista, passando per le viste: Dettagli (0%), **Elenco** (10%, nuova: icona e nome in colonne
  che scorrono in orizzontale, quante ne servono per l'altezza della finestra) e Icone da 20% a
  100%, con nove misure di miniature invece di tre. Lo zoom si ricorda per cartella, come prima la
  griglia; le cartelle che erano in griglia si aprono in Icone piccole, medie o grandi, con la
  misura che aveva la griglia. Il testo si ingrandisce
  ancora con Ctrl +/−.
- **Il cursore resta in vista** quando la lista cambia misura (anteprima aperta o chiusa,
  finestra ridimensionata, barra laterale allargata), se prima si vedeva: in Elenco la sua
  colonna non finisce più fuori vista a destra.
- **La vista è nella barra di stato**, a destra dei contatori di cartelle e file, dopo una
  barretta: icona e nome della vista; un clic apre il menu delle viste (Dettagli, Elenco, Icone
  piccole, medie e grandi), la rotellina lì sopra cambia lo zoom. Il pulsante ▦ della barra del
  percorso non c'è più. Nuova scorciatoia Ctrl+Shift+5 per Elenco; Ctrl+Shift+6 resta Dettagli.
- **Aggiungi percorso di rete…** nel menu di Questo PC (barra laterale e sfondo della lista),
  accanto a "Connetti unità di rete…": apre la procedura di Windows, come Explorer, e quando la si
  chiude il percorso nuovo compare sotto Questo PC. Prima per crearne uno serviva Explorer.
- **Zip al posto di Explorer:** con "Usa [z]f al posto di Explorer" anche il doppio clic su uno
  zip fuori da [z]f (desktop, Download, il browser che apre un file scaricato) lo apre in [z]f
  come una cartella, invece che in Esplora file. Chi aveva già attivato l'opzione vede
  "Attivo senza gli zip": un clic sull'interruttore li aggiunge. Se gli zip sono associati a un
  altro programma (7-Zip, WinRAR) restano a quello.
- **Aprire una cartella subito dopo aver chiuso [z]f:** la finestra compariva dopo quasi 5
  secondi (doppio clic sul desktop, Win+E, una cartella aperta da un altro programma). Ora compare
  subito, e con "Riapri le schede" ritrova quelle appena chiuse.
- **Meno memoria nelle cartelle enormi:** in WinSxS (30.734 cartelle) una finestra occupava 126 MB
  e ora da 98 a 101; nella cartella utente resta sui 76. La lista non tiene più spazio vuoto
  riservato durante la lettura, e il conto delle dimensioni delle cartelle non tiene più in
  memoria un percorso completo per ogni cartella. Inoltre la sua memoria non cresce più con ogni
  cartella grande visitata finché la finestra resta aperta.
- **Anteprima di uno zip dentro uno zip:** diceva "Cartella vuota"; ora mostra icona, tipo,
  dimensione e data, come per gli altri file dentro uno zip.
- **Icona grande nell'anteprima all'avvio:** con l'anteprima già aperta, a volte il primo file
  senza anteprima restava senza l'icona grande (e così una miniatura della griglia). Ora c'è
  sempre.
- **Icona più nitida a 175% e 225%:** l'icona di [z]f ha ora anche le misure di questi schermi,
  invece di essere ridotta da Windows con i bordi sfumati. Il file dell'icona pesa 8,7 KB invece
  di 45,7, e l'exe è più piccolo di 37 KB.
- **File solo online (OneDrive e simili) appena scaricati:** un programma, un collegamento o
  un'icona restavano con l'icona generica, e una foto senza miniatura, fino al riavvio di [z]f.
  Ora l'icona vera e la miniatura arrivano da sole appena il file si scarica.
- Il codice torna senza avvisi anche con `/W4`.

## 1.0.0-beta.5 (novembre 2026)

- **Gesti del touchpad:** "Spostamento indietro" e "Spostamento avanti" (Impostazioni →
  Bluetooth e dispositivi → Touchpad) vanno indietro e avanti, come i tasti Indietro, Avanti e
  Aggiorna delle tastiere che li hanno. Prima [z]f li ignorava.
- **"Vai a" dal percorso:** il clic sullo spazio vuoto del percorso, Ctrl+L e F4 aprono "Vai a"
  con il percorso della cartella aperta già scritto e selezionato: si vedono subito le sue
  sottocartelle, si continua a scrivere il percorso con i suggerimenti, o si scrive sopra per
  cercare tra tutte le cartelle. Prende il posto della casella di testo nel percorso.
- **Una finestra per ogni cartella aperta da fuori** (opzione, in Integrazione con Windows): il
  doppio clic sul desktop, Win+E e gli altri programmi aprono una finestra nuova invece di una
  scheda nella finestra principale. Ogni finestra occupa da 40 a 70 MB (secondo la scheda video), una scheda meno di 1 MB.
- **Colonna Destinazione mai più larga di Nome:** con la finestra non a tutto schermo Nome restava
  al suo minimo e lo spazio in più andava tutto a Destinazione; ora le due colonne crescono e
  calano insieme. Allargando Data o Dimensione, lo spazio lo cede Destinazione.
- **L'anteprima tiene la sua larghezza:** con la finestra stretta si adattano le colonne; prima
  l'anteprima si prendeva lo spazio lasciato da ogni colonna stretta col mouse, e una colonna non
  si riusciva ad allargare.
- **Collegamenti su un'unità di rete:** la colonna Destinazione mostrava il percorso senza
  l'unità ("cartella\programma.exe" invece di "V:\cartella\programma.exe"), e aprire il percorso
  diceva "Percorso non trovato". Ora c'è l'unità, come nelle proprietà di Windows.

## 1.0.0-beta.4 (novembre 2026)

- **[z]f ha un'icona:** "[z]" nel blu di [z]f su un quadrato scuro, nella barra delle
  applicazioni, in Alt+Tab e sul file dell'exe; nitida anche a 16 px.
- Dopo "Aggiorna" la copia della versione precedente si toglie subito e compare "Aggiornato a
  [z]f …" (prima la versione nuova provava a toglierla mentre la vecchia stava ancora uscendo).
- Griglia: in uno zip con molte immagini, tornando su quelle già viste le miniature si rifanno
  dallo zip, senza passare dalla shell (che lì è lenta).
- Griglia e anteprima di Questo PC: i percorsi di rete hanno l'icona di cartella senza chiedere
  niente alla rete, e le icone delle unità di rete e ottiche si chiedono a parte. Un NAS spento
  non ferma più le icone e le miniature delle altre cartelle, e non cambia l'icona delle cartelle.
  Ora anche nell'elenco, nella barra laterale e nei menu: le icone delle unità di rete e ottiche
  (e di .exe e collegamenti che stanno lì) non fanno più aspettare quelle dei file locali.
- Griglia: in una cartella vera che si chiama come uno zip ("foto.zip"), .exe e collegamenti
  hanno la loro icona invece di quella generica.
- Tooltip e anteprima non scaricano più le immagini solo online di OneDrive (e servizi simili) per
  scriverne la risoluzione: un file solo online resta nel cloud finché non lo si apre.
- Con il disco lento all'avvio (antivirus, PC appena acceso), cambiare la dimensione del testo,
  la barra laterale, una larghezza, aggiungere un preferito o passare alla griglia nei primi
  istanti non cancella più impostazioni, preferiti e viste salvati: il cambiamento si aggiunge a
  quelli letti.
- Dialoghi Apri e Salva: tornando al dialogo due volte di fila con cartelle diverse, il dialogo
  entra nell'ultima e il nome proposto resta. Prima i due salti potevano intrecciarsi, e nel caso
  peggiore il dialogo Salva poteva salvare il file con il nome proposto. Una cartella su una
  condivisione che non risponde non fa più aspettare il salto verso la cartella nuova, e un salto
  che arriverebbe dopo 3 secondi non si fa più: intanto si lavora già nel dialogo.
- Barra laterale: un'unità di rete verso un server spento non trattiene più nome e spazio delle
  altre unità, né il nome di un preferito appena aggiunto. Le unità locali arrivano subito; quelle
  di rete e ottiche e i percorsi di rete dopo, una alla volta, e intanto mostrano il nome generico
  o quello di prima. Un DVD si rilegge solo quando lo si inserisce, non a ogni ritorno su [z]f.
  Un DVD tolto o un server spento non lasciano più nella barra lo spazio libero di prima.
- Copia percorso (Ctrl+Shift+C) e Copia/Taglia nelle caselle di testo: se gli appunti sono
  occupati da un altro programma (Desktop remoto, un gestore degli appunti) [z]f riprova per un
  secondo e, se non ci riesce, lo dice e dice chi li tiene, invece di scrivere "Percorso copiato"
  senza averlo copiato; un Taglia non riuscito rimette il testo dov'era. [z]f non si ferma più se
  il programma che possedeva gli appunti è bloccato. Se nel frattempo è riuscita una copia più
  recente, il tentativo vecchio non dà più l'errore.
- Proprietà (Alt+Invio, anche di una voce sola, della cartella aperta, delle unità e dei percorsi
  di rete nella barra laterale) e "Apri con…" non fermano più [z]f: Windows li prepara sullo
  stesso thread del menu completo, e intanto [z]f continua a rispondere. Prima una cartella su
  una condivisione lenta o spenta bloccava la finestra finché la rete rispondeva, e con "Apri
  con…" aperto [z]f non si ridisegnava. Se Windows non trova l'elemento (un NAS spento, una
  cartella sparita) un avviso dice cosa e perché, invece di non far comparire niente.
- Zip dentro uno zip: se durante l'estrazione si va in un'altra cartella o scheda, [z]f resta lì
  invece di portare di forza nello zip estratto (anche se intanto si chiude una scheda prima di
  quella). Il trascinamento da uno zip compare nei tempi di
  F12 come gli altri.
- Opzioni, Scorciatoie: l'elenco ha anche i gesti col mouse che mancavano (rettangolo di
  selezione con Ctrl e Shift, Ctrl+Shift+clic, clic sotto le righe, bordi delle colonne, sezioni
  della barra laterale, riordino dei preferiti) e nessuna descrizione finisce più in "…". Il
  README ha lo stesso elenco, con le stesse parole.

## 1.0.0-beta.3 (novembre 2026)

- **Aggiornamento automatico:** una volta al giorno [z]f guarda su GitHub se c'è una versione
  nuova, la scarica, ne controlla impronta e firma e la mette al posto di quella in uso; parte al
  prossimo avvio. Accanto alla versione, nel menu ≡ e nelle opzioni, un'icona dice lo stato
  (controllo in corso, aggiornato, versione nuova); con una versione pronta ≡ ha un pallino e
  "Aggiorna" riavvia subito tutte le finestre di [z]f, con le loro schede. Opzioni
  "Aggiornamenti automatici" e "Ricevi anche le beta".
- **Riapri le schede all'avvio** (opzione): la finestra principale si riapre con le schede che
  aveva alla chiusura, anche quando Windows si spegne con [z]f aperto.

## 1.0.0-beta.2 (novembre 2026)

Prima versione pubblica: il codice è su GitHub con licenza MIT e la cronologia del repository
riparte da qui. Per chi usa [z]f è uguale alla 1.0.0-beta.1.

## 1.0.0-beta.1 (novembre 2026)

Prima beta della 1.0. I percorsi di rete di Windows (quelli creati con "Aggiungi un percorso di
rete", per esempio una condivisione del NAS senza lettera) compaiono sotto Questo PC dopo le
unità, come in Explorer: barra laterale, Questo PC nella lista, menu "›" del percorso e "Vai a".
Da questa versione il lavoro di ogni giorno sta nel branch `dev` e `main` contiene solo le
versioni rilasciate.

## 0.28

Cambia la parte bassa della finestra: la barra laterale arriva in fondo e si allarga trascinandone
il bordo, come l'anteprima (doppio clic: larghezza predefinita); il filtro sta a sinistra nella
barra di stato, allineato alla lista, i contatori di cartelle e file vanno a destra nella barra di
stato e i tempi misurati hanno una barra loro, solo con l'opzione "Barra dei tempi". I preferiti
stanno rientrati sotto il loro titolo, si riordinano trascinandoli e si tolgono col cestino che
compare sotto il mouse (due clic: il primo chiede conferma sul posto, senza dialoghi). Sotto
"Questo PC" ci sono le unità, come nell'albero di Explorer (sezioni "Barra laterale a tutta
altezza…" e "Unità sotto Questo PC…" di `prove\da-verificare.md`).

## 0.27

Porta la destinazione dei collegamenti: nelle cartelle con dei .lnk una colonna
"Destinazione" mostra in grigio dove porta ognuno, e un clic ci va con la voce selezionata ("Apri
percorso file"), il clic centrale in una nuova scheda. Il formato lo legge un lettore nostro,
senza la shell: sui 177 collegamenti del PC uguale a Windows e 9 volte più veloce di IShellLink
(`docs/z-f/ARCHITETTURA.md`, "Collegamenti").

## 0.26

Gli zip si aprono come cartelle dentro [z]f, con un
lettore e un inflate nostri, senza la shell (70.000 voci in 17 ms; aprire, copiare, trascinare e
anteprima estraggono su un thread), e Incolla funziona anche con file copiati da dentro uno zip in
Esplora file, da un telefono o da un allegato (`docs/z-f/ARCHITETTURA.md`, "Zip" e "Appunti e
rinomina").

## 0.25

Chiude il controllo del codice: Shift+Canc e Proprietà di molte voci passano dal thread del menu
della shell (20.000 file: 1,6 s in meno di attesa dell'interfaccia, 8 s su una condivisione), i
tasti che eseguono un comando vengono dalla tabella delle scorciatoie (con esattamente i
modificatori scritti: Ctrl+Shift+W non chiude più la scheda), gli ultimi numeri sparsi sono in
`theme.h` (`docs/z-f/ARCHITETTURA.md`, "Menu e comandi della shell").

## 0.24

Fa partire subito il trascinamento di migliaia di voci (20.000 file: 10,8 ms invece di 550, con
l'icona del primo elemento come immagine) e toglie l'attesa a fine operazione su migliaia di voci.

## 0.23

Toglie l'ultima attesa lunga del thread dell'interfaccia: il menu completo della shell (200–450 ms
per caricare le estensioni) si costruisce e si mostra su un thread suo, mentre l'interfaccia
continua a disegnare.

## 0.22 (novembre 2026)

Il controllo di tutto il codice rispetto ai principi: 26 bug corretti (tra cui la rinomina dopo
"Nuova cartella", che poteva toccare la voce sbagliata), il thread dell'interfaccia che non tocca
più il disco né aspetta altri processi nei casi trovati (salvataggi, watcher, registro, appunti,
"Usa [z]f al posto di Explorer"), icone su due thread, niente duplicati, colori, misure, tempi e
soglie tutti da `theme.h`, scorciatoie dei tooltip da `kShortcuts`, zero avvisi anche con `/W4`
(sezioni da "Correzioni del controllo del codice" a "Chiusura del controllo del codice" di
`prove\da-verificare.md`).

## 0.21

La dimensione totale delle cartelle (tooltip, colonna Dimensione, anteprima) e il salto dei
dialoghi Apri e Salva degli altri programmi nella cartella aperta in [z]f.

## 0.20

"Questo PC" nella barra laterale, connetti e disconnetti
unità di rete, i nomi delle unità di rete come in Explorer e l'opzione per avere il menu completo
di Windows col tasto destro.

## 0.19

La vista a griglia con miniature (Ctrl+Shift+2/3/4) e annulla e ripeti (Ctrl+Z, Ctrl+Y).

## 0.18

"Vai a", il rettangolo di selezione, le colonne ridimensionabili e il pannello di anteprima.

## Fino alla 0.17

Le fondamenta, descritte in [`ARCHITETTURA.md`](docs/z-f/ARCHITETTURA.md). Fino alla 0.15 il programma si
chiamava zx.
