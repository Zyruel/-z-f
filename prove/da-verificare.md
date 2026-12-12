# Prove da fare a mano

Solo le prove che restano: quella fatta si toglie (`docs/README.md`), e cosa è stato provato, da
chi e come resta nella storia di git di questo file. Una prova fatta solo in parte resta come voce
aperta, con tra parentesi la parte già provata. Le sezioni vanno dalla più nuova, in cima, alla più
vecchia, senza numero: `## Titolo (z-f-dev, mese anno)`, e un rimando le cita per titolo. Una
prova che Claude non può fare (un giudizio a occhio, 175%, un tasto tenuto, un'altra app, una rete
o un server veri) non sta qui: va in `prove/solo-zyruel.md`, con la marca `(Zyruel)` o `(lavoro)`
all'inizio, nella sezione con lo stesso titolo. Qui restano le prove che Claude può fare con lo
schermo (`/prove-schermo`) o con gli script. Le voci vecchie si segnano quando una sessione di prove
le incontra. Le idee per dopo sono in `docs/z-f/idee.md`, le piccole cose da sistemare in
`docs/z-f/da-sistemare.md`; le versioni vecchie sono in `build\` (`z-f-0.N.exe`).

## Correzioni del controllo del rilascio 1.0.0-beta.14 (z-f-dev, dicembre 2026)

Provato il 12/12 da Claude senza schermo: build di rilascio e di prova senza avvisi;
`prove\vai-a-esegue-prova.cpp` con 0 casi sbagliati.

- [ ] Opzioni della build di rilascio (`build\z-f.exe`): in "Avvio e aggiornamenti" non c'è la riga
  "Icona di [z]f all'avvio di Windows"; in quella di prova c'è.
- [ ] "Vai a", un file `cmd.bat` (o un exe qualunque rinominato `cmd.exe`) accanto a `z-f-dev.exe` in
  `build\`: scrivendo `cmd` la riga "Esegui:" dice quello di Windows (`C:\Windows\system32\cmd.exe`).
- [ ] "Vai a" in Questo PC, `notepad`: il tooltip della riga "Esegui:" ha "Cartella di lavoro" con il
  profilo dell'utente.

## L'icona "[f]" di [z]f (prompt 104, z-f-dev, dicembre 2026)

Provato il 12/12 da Claude senza schermo: `build.bat z-f dev` senza avvisi; della finestra di prova
(100%) ho chiesto con `WM_GETICON` le due icone che ha ricevuto e le ho disegnate: 16 e 32 px sono
"[f]", e a 32 px la "f" si distingue dalla "T" (stacco di 4 px fra gancio e traversa). Da vedere
con lo schermo, a 175% (28 e 56 px, le misure che i messaggi non mostrano):
- [ ] l'icona nella barra delle applicazioni e in Alt+Tab è "[f]" e la "f" si legge;
- [ ] l'icona vicino all'orologio (`z-f.exe --icona`, stessa risorsa) è "[f]" a 175%;
- [ ] il file `z-f.exe` in Esplora risorse e in [z]f ha l'icona "[f]" (la copia sul Desktop dopo la
      prossima build di rilascio).

## [z]f adotta la barra laterale del motore (prompt 094, z-f-dev, dicembre 2026)

Provato il 12/12 da Claude senza schermo (messaggi alla finestra e `PrintWindow`, scala 100%),
confrontando i pixel con la build di prima, stessi dati: barra all'avvio (larghezza da
`impostazioni.txt`), rotellina, "Preferiti" e il ramo di Questo PC chiusi e riaperti, bordo
trascinato e doppio clic, voce corrente con la pillola, unità che la contiene, barre d'uso,
riordino di un preferito, ▯ nasconde e riapre, barra nascosta e larghezza da `schede.txt`: nella
barra tutto uguale; in `impostazioni.txt` le due chiavi della barra una volta sola. Da provare con
il mouse vero (i messaggi non tengono l'hover, `/prova` §4.2):
- [ ] l'hover di una voce e del titolo "Preferiti" entra ed esce in dissolvenza come prima;
- [ ] cestino di un preferito in dissolvenza con l'hover, primo clic "Togli?", secondo clic che
      toglie; il glifo "non raggiungibile" e il suo fondo sotto il mouse;
- [ ] il cursore ↔ sul bordo della barra e il bordo acceso mentre si trascina; Esc durante il
      trascinamento che torna alla larghezza di prima;
- [ ] Ctrl+B nasconde e riapre la barra; a 175% le misure come prima.

## [z]f con `TABLE_COLS` a 24 (`dev-core` unito in `dev-zf`, z-f-dev, dicembre 2026)

Provato l'11/12 da Claude senza schermo (messaggi alla finestra e `PrintWindow`, scala 100%,
cartella di `prove\colonne-prova.py`): menu delle colonne (sei voci e "Raggruppa per…"), colonna
nascosta e rimostrata con `colonne=` riscritto, imbuto di Tipo con i valori e i conteggi (somma
123 = 3 cartelle + 12 senza estensione + 7 tipi da 12 + JPG 24), filtro JPG e ZIP (36 righe) e
"Tutti", ordine per Tipo, gruppi per Tipo, F12 senza righe fuori posto, registro senza voci nuove. Il confronto di
`tabella-misura.cpp` con il commit di prima dà "verifica: uguali (163 righe)". Da provare con lo
schermo:
- [ ] col mouse vero: l'imbuto compare passando sul titolo di Tipo (con i messaggi l'hover non
      resta: `hoverFollowList` rilegge il mouse vero a ogni frame, quindi l'imbuto si è cliccato
      con movimento e clic mandati di seguito).

## [z]f adotta la conferma sul posto e l'avviso degli appunti del motore (prompt 091, z-f-dev, dicembre 2026)

Provato l'11/12 da Claude senza schermo (messaggi alla finestra e `PrintWindow`, finestra spostata
via dal mouse): cestino di un preferito (primo clic, doppio clic, ↓ ripetuto, Maiusc, Esc, clic su
"Togli?", nello spazio tra "Togli?" e il cestino, altrove, secondo clic sul cestino) e tendina dei
profili (primo clic sul glifo, doppio clic, ↓ ripetuto, Maiusc, Esc e Invio che tolgono solo la
domanda, uscita dalla voce, Canc, Canc ripetuto, Canc di nuovo, clic su "Elimina?"): tutto come
atteso. Da provare con lo schermo:
- [ ] col mouse vero: "Togli?" sparisce uscendo dalla voce e dalla finestra, resta muovendosi
      sulla voce; sopra "Togli?" la manina, il fondo del cestino e il tooltip del cestino;
- [ ] Canc con "Togli?" acceso e file selezionati nella lista: sparisce solo la domanda, anche con
      Canc ripetuto (`rep`), e i file restano; un Canc nuovo dopo li manda nel Cestino; con il menu
      del tasto destro aperto sopra la domanda Canc chiude anche il menu; con una rinomina rimasta
      aperta (nome con ":") Canc cancella nella casella;
- [ ] tendina dei profili aperta: col mouse fuori dalla finestra e dentro due volte, "Elimina?"
      sparisce anche alla seconda uscita;
- [ ] un preferito non raggiungibile con il glifo arrivato dopo il cestino (alla sua sinistra):
      cestino cliccato, poi un clic sul glifo (a sinistra di "Togli?") apre il menu del glifo;
- [ ] tendina dei profili con più profili di quanti ne stanno (finestra bassa): "Elimina?" su una
      voce, poi la rotellina: la domanda sparisce con l'altra voce sotto il mouse;
- [ ] "Copia percorso" e Ctrl+C in una casella: avviso "Percorso copiato" / "Testo copiato";
      con gli appunti occupati (`prove\appunti-prova.cpp occupa 3`) l'avviso dice da chi, e un
      Taglia nella casella rimette il testo.

## Il motore: il grafico degli ultimi secondi (prompt 100, motore-minimo, dicembre 2026)

Nel programma minimo (`build.bat motore`), prima che [z]t (101) lo adotti. Provato il 12/12 con i
messaggi alla finestra, a scala 100%: `build.bat motore avvio` zero avvisi (MSVC e zig, frame 0,05
ms); a schermo i due grafici nei due temi (`--chiaro`), la crescita da destra (40 campioni su 60),
la seconda serie arancio, la scala del disco tonda ("su 5 MB/s"), un campione nuovo al secondo.
Da provare con il mouse vero (con i messaggi l'hover non resta):
- [ ] sul grafico la linea verticale di 1 px in C_DIM sul campione sotto il mouse, che salta da un
      campione all'altro; fuori dal grafico sparisce;
- [ ] fermo, il tooltip: il nome del grafico, una riga per serie ("Lettura", "Scrittura") con il
      valore, e "12 s fa" ("adesso" sull'ultimo); spostandosi tra i campioni cambia subito; col mouse
      fermo, al campione nuovo il valore cambia (il grafico si sposta sotto il mouse); fermo sulla
      parte ancora vuota del "Processore", quando i campioni ci arrivano compaiono linea e tooltip.

## Il motore: la barra laterale (prompt 093, motore-minimo, dicembre 2026)

Nel programma minimo (`build.bat motore`), prima che [z]f (094) e [z]t (095) la adottino. Provato il
12/12 con i messaggi alla finestra (`prove/finestra-prova.py`, che ora accetta anche
`z-motore-minimo`): `build.bat motore avvio` zero avvisi (MSVC e zig); a schermo le tre sezioni, la
corrente col fondo e la pillola, la pillola attenuata su C:, le barre d'uso (D: oltre il 90% in
rosso), il nome lungo che tiene " (D:)", la nota della sezione vuota; il bordo trascinato (si ferma
al 35%, acceso mentre si trascina), Esc che lo riporta a prima, il doppio clic che rimette 210 px; il
clic su "Unità" che chiude e riapre; la rotellina con la finestra bassa, che si ferma in fondo e dà
l'hover alla voce arrivata sotto il mouse. Da provare con mouse e tastiera veri:
- [ ] l'hover di una voce entra in dissolvenza e sfuma uscendo; il titolo di una sezione e la sua
      freccia si schiariscono sotto il mouse;
- [ ] il cursore ↔ sul bordo della barra (fascia di 4 px per lato), anche mentre si trascina fuori
      dalla finestra; il bordo trascinato oltre il 35% della finestra si ferma, sotto 150 px anche;
- [ ] Ctrl+B nasconde la barra (la tabella va a sinistra, la barra in fondo si allarga) e la riapre
      alla larghezza di prima;
- [ ] clic su una voce: diventa la corrente (fondo e pillola) e l'avviso lo dice; a 175% le misure
      sono quelle di [z]f (voci alte una riga, titoli di 1,25 righe).

## Il motore: conferma sul posto, a capo del testo, avviso degli appunti, icona grande (prompt 090, motore-minimo, dicembre 2026)

Nel programma minimo (`build.bat motore`), prima che [z]f e [z]t li adottino. Provato l'11/12:
`build.bat motore avvio` zero avvisi (MSVC e zig); `--prova-avvio` scrive "icona grande … 2" (pronta);
a schermo, senza input: icona grande del pannello e percorso a capo dopo il `\`. Da provare con mouse
e tastiera (la riga prima va selezionata con un clic):
- [ ] Canc: la riga mostra "Elimina?" in rosso e il nome si accorcia; un secondo Canc dà l'avviso
      "Riga 00N eliminata", la riga resta;
- [ ] "Elimina?" sulla riga: un clic sulla domanda conferma; un clic sul nome o su un'altra riga,
      Esc, un'altra lettera (anche Maiusc da solo), un clic sul titolo (ordine) o il mouse che esce
      dalla riga o dalla finestra la tolgono;
- [ ] Canc tenuto premuto: arma e basta, non conferma; il doppio clic sulla riga armata non conferma;
- [ ] la rotellina che porta un'altra riga sotto il mouse fermo toglie la domanda;
- [ ] voce "Elimina la riga" del menu: arma la riga del cursore (il mouse non è su quella riga: al
      primo movimento la domanda sparisce, come uscire dalla riga; si conferma con Canc senza muovere
      il mouse); "Copia il nome della riga" e Ctrl+C: avviso "Nome copiato", e Ctrl+V in un altro
      programma lo incolla;
- [ ] a 125% e a 175% (Zyruel): l'icona grande è nitida (40 e 56 px dai 48 della shell; a 100%, 32 px,
      vista nitida) e la fascia in cima all'atlante non rovina le icone della riga (aprire un menu
      con icone).

## [z]f sul motore del 086: avvio, barra, F12, larghezze, tooltip (prompt 088, z-f-dev, dicembre 2026)

Provato il 10/12: `--prova-avvio` come prima (`prove/avvio-confronto.sh`, 5 giri: contenuto 45,1 →
44,1 ms, primo fuoco 7,9 → 7,8, icone 64,8 → 65,6; "primo fuoco" 1 nel registro) e
`prove/confronto.sh prove/tabella-misura.cpp` dal commit prima dell'unione: verifica uguale su 163
righe. Da provare con lo schermo, in z-f-dev:
- [ ] barra di scorrimento della lista, in Dettagli (verticale) e in Elenco (orizzontale): il
      cursore preso segue il mouse; un clic sulla traccia lo porta lì e lo si trascina senza
      rilasciare; Esc durante il trascinamento torna a prima; un clic a destra delle voci, fuori
      dalla barra, non seleziona niente; rilasciato fuori dalla finestra non segue più il mouse;
- [ ] la stessa barra nell'anteprima di una cartella, con Esc;
- [ ] tooltip in Dettagli: titolo di una colonna "Ordina per…" con "Tasto destro: colonne da
      mostrare e raggruppamento"; sull'imbuto il filtro della colonna, con "Togli il filtro" e
      la scorciatoia che li toglie tutti, se filtra; sul bordo niente; in Elenco e Icone sulle etichette "Ordina per…";
- [ ] tooltip del campo del filtro, nella lista ("Scrivi in qualsiasi punto…") e nell'anteprima di
      una cartella (con "Tastiera qui"); con l'anteprima chiusa, o con "caricamento…" (una
      sottocartella lenta), sul punto dove stava il suo campo nessun tooltip e il clic non lo prende;
- [ ] col cursore della barra preso, tasto destro sulla barra (non su una voce) o tasto Menu: il
      menu si apre; rilasciato il
      sinistro, la lista non segue più il mouse e il primo Esc chiude il menu;
- [ ] F12 due volte: i "peggiore", anche quelli di [z]f (percorso, rettangolo, miniature),
      ripartono da zero; sopra il pannello niente hover e niente clic sotto;
- [ ] una larghezza di colonna trascinata resta dopo la riapertura e arriva a un'altra finestra;
- [ ] un collegamento a z-f-dev con "Esegui: ridotta a icona" lo apre ridotto a icona (deduzione
      del prompt: oggi lo stesso valore di prima).

## Il motore per la seconda app: avvio, barra, F12, larghezze, tooltip (prompt 086, motore-minimo, dicembre 2026)

Nel programma minimo (`build\motore-minimo.exe`, compilato come dice la sua intestazione), prima
che [z]f e [z]t lo adottino (088, 089). Provato il 10/12: `--prova-avvio` parte, misura 60 frame e
chiude da solo. Da provare con lo schermo:
- [ ] all'avvio la tabella ha già le 300 righe nel primo frame, e la finestra è in primo piano;
      F12, "attivazione (dopo il primo frame)" ha un tempo;
- [ ] barra di scorrimento: preso il cursore segue il mouse; un clic sulla traccia lo porta sotto
      il mouse e lo si trascina senza rilasciare; Esc durante il trascinamento torna a prima;
      rilasciato fuori dalla finestra, il cursore non segue più il mouse;
- [ ] il bordo della colonna Numero si trascina (cursore ↔), Esc torna a prima;
- [ ] tooltip: fermo sul titolo Nome "Ordina per nome"; su quello ordinato anche il verso, che si
      rovescia dopo un clic; sul bordo tra le colonne niente; sul campo del filtro "Filtro", con il
      filtro scritto "Filtro: …"; passando subito dal titolo al pannello il secondo compare quasi
      subito; con un'altra finestra davanti (il mouse resta sopra) nessun tooltip;
- [ ] F12 due volte: i "peggiore" ripartono da zero.

## La tabella in core/: righe, selezione, cursore, gruppi, barra del filtro (prompt 080, z-f-dev, dicembre 2026)

Provati il 10/12 dalla sessione. Senza schermo, `tabella-misura.exe verifica` dà le stesse 163
impronte con il codice di prima e con quello nuovo (`prove/confronto.sh`): la geometria delle
linee e dei gruppi, le voci di ogni posizione, `lineStep` e `pageStep`, `ensureVisible`, la
selezione con Maiusc e Ctrl, in 4 zoom × 4 casi di gruppi. Con lo schermo, ma con i messaggi alla
finestra invece di tastiera e mouse veri, le catture di una build del 079 (4079088) e di quella
nuova sono uguali pixel per pixel. Le prove fatte, nella cartella di `prove\colonne-prova.py`:
- Dettagli, Elenco e Icone, senza gruppi e raggruppate per Tipo e per Data;
- frecce, PagSu/PagGiù, Home/Fine, il filtro scritto e tolto con Esc, il rettangolo;
- in Dettagli e in Elenco, il clic che chiude e riapre un gruppo;
- la barra trascinata in fondo con un gruppo chiuso.

Il frame con `--prova-avvio` resta uguale. Restano, con lo schermo:

- [ ] Maiusc+frecce e Ctrl+frecce (con Spazio) con la tastiera vera, in Dettagli ed Elenco con i
  gruppi: con i messaggi non si possono provare, perché `onKey` legge `GetKeyState`;
- [ ] i frame con `prove/avvio-confronto.sh` (Dettagli, Elenco e Icone 50, con e senza gruppi per
  Tipo), con la build del commit prima del 080 (4079088): misurati uguali prima della correzione
  `lines()` del controllo, non dopo (dopo, le catture sono uguali pixel per pixel);
- [ ] Ctrl+Tab tra una scheda in Dettagli e una in Elenco scorsa lontano dal cursore, nei due versi:
  la lista resta dov'è (il caso corretto dal controllo, con `lines()`);
- [ ] il cursore che scivola da una voce all'altra (l'animazione, non solo dove si ferma), e la
  rinomina in Icone di un nome lungo che si vede dal fondo (`appRowShowEnd`).

## La tabella in core/: colonne, larghezze, intestazione, menu (prompt 079, z-f-dev, dicembre 2026)

Provati il 10/12 dalle sessioni, senza schermo: `tabella-misura.exe verifica` dà le stesse 144
impronte con il codice di prima e con quello nuovo (geometria delle colonne in 4 casi × 2 scale,
bordi e colonna sotto ogni x, titoli e parti dell'intestazione, imbuto, larghezze impostate e
trascinate con Esc, adattamento di ogni colonna, i tre menu con i clic del filtro); le misure sono
in `docs/z-f/ARCHITETTURA.md`, "Colonne". Il disegno dell'intestazione non lo copre (senza GPU).
Restano, con lo schermo, in una cartella di `prove\colonne-prova.py`:

- [ ] le misure del passo 1 del prompt, con F12, confrontate con una build del commit prima del 079
  (6d915ae): il frame in Dettagli mentre si scorre, il trascinamento di un bordo, "menu del filtro di una
  colonna: apertura, con i conteggi" (Tipo e Data);
- [ ] l'intestazione di Dettagli: titoli, freccia dell'ordinamento sulla colonna giusta (Dimensione
  allineata a destra), l'imbuto che compare sotto il mouse senza spostare il titolo, il suo fondo in
  dissolvenza, pieno col menu aperto; una colonna filtrata con titolo e imbuto in accento; in un
  riquadro non attivo solo l'imbuto delle colonne filtrate;
- [ ] i bordi: la linea sotto il mouse, il colore del trascinamento, Esc che rimette la larghezza;
  Destinazione che cede lo spazio allargando un'altra colonna; i bordi della barra laterale e
  dell'anteprima, a destra e in basso;
- [ ] il doppio clic su un bordo di ogni colonna: la colonna si adatta al testo più largo (anche al
  titolo con la freccia);
- [ ] il menu delle colonne (tasto destro sull'intestazione): spunte, Tipo spuntato e spento in
  Questo PC, "Raggruppa per…" che non c'è nell'anteprima di una cartella; "Raggruppa per…" da
  tastiera con la prima voce attiva e la spunta sulla scelta;
- [ ] il menu del filtro: aperto sotto l'imbuto, "Tutti", i valori con i numeri, la spunta che
  resta e la lista che cambia subito; Elenco e Icone con l'imbuto accanto all'etichetta filtrata.

## La tabella in core/: ordine, filtro, valori, gruppi (prompt 069, z-f-dev, dicembre 2026)

Provati il 10/12 dalla sessione, senza schermo: `tabella-misura.exe verifica` dà le stesse 106
impronte con il codice di prima e con quello nuovo (ordine in tutte le colonne e nei due versi,
filtro per nome, filtri di ogni colonna da soli e insieme, valori con i conteggi, testo del filtro,
gruppi aperti e chiusi, Questo PC); le misure sono in `docs/z-f/ARCHITETTURA.md`, "La tabella".
Non coperti dal programma i totali delle cartelle (il thread della dimensione non parte). Restano,
con lo schermo, in una cartella di `prove\colonne-prova.py`:

- [ ] il frame in Dettagli su WinSxS (F12, "frame: preparazione"), mentre si scorre, con e senza
  gruppi per Data creazione: come prima (Dettagli 0,23 ms con i gruppi);
- [ ] il menu del filtro di Tipo, Data, Dimensione e Attributi: valori e numeri come prima, la
  spunta che resta, "Tutti"; il tooltip dell'imbuto con i valori scelti in ordine ("JPG · PNG");
- [ ] Dimensione con la dimensione delle cartelle accesa: filtro e gruppi per Dimensione mentre si
  contano le cartelle, che passano da "Cartelle" alla loro fascia;
- [ ] gruppi per Tipo, Data e Dimensione, chiusi e riaperti col clic sull'intestazione; ordinando
  per Data dal più vecchio, il primo gruppo è il più vecchio;
- [ ] ordinare per Destinazione in una cartella con collegamenti, e Tipo in Questo PC;
- [ ] la copia di un file nascosta dal filtro: l'avviso "…, nascosta dal filtro" (`tableTestPass`).

## Stato della finestra, impostazioni da un'altra finestra e aggiornamento nel motore (prompt 084, z-f-dev, dicembre 2026)

Provati il 10/12 dalla sessione, senza tastiera: `finestre-prova.py aggiornamento` (fallita prima
della correzione, passata dopo) e `riavvio uno`; avvio e frame come la build di prima
(`avvio-confronto.sh`, 10 giri); `build\motore-minimo.exe` si apre con pannello e icona della shell
e si chiude per PID. `impostazioni` e `tre` si sono fermate: la finestra di prova non veniva
davanti. Restano, con la finestra davanti:

- [ ] `finestre-prova.py impostazioni`: Ctrl+più e Ctrl+0 arrivano all'altra finestra (ora li
  riceve il motore, `settingsFromOther`, e [z]f rifà layout e voce in vista con `appSettingsOther`);
  Ctrl+B e Alt+P no;
- [ ] una colonna tolta dal menu delle colonne in una finestra, con lo stesso menu aperto
  nell'altra: nell'altra il menu si chiude e la colonna sparisce (`appSettingsOther`, `colHidden`);
- [ ] `finestre-prova.py tre` e `giri`: tre finestre chiuse in ordini diversi, il processo finisce;
  la memoria dopo i giri come prima (lo stato si libera ora con `coreStateFree`);
- [ ] una finestra spostata su un monitor con un'altra scala: icone della lista e righe alla misura
  nuova (`iconSetScaled` nel motore, prima di `appDpiChanged`).

## Impostazioni, aggiornamento, icone e scorciatoie nel motore (prompt 081, z-f-dev, dicembre 2026)

Provati il 10/12 dalla sessione, senza tastiera: avvio e frame come la build di prima
(`avvio-confronto.sh`, 8 e 10 giri); `impostazioni.txt` riscritto dalle due build dagli stessi dati
con gli stessi valori (solo `barra_tempi` in un'altra riga); `aggiornamenti-casi.py` (12030 come da
`da-sistemare.md`); il riavvio con una finestra (riga di comando con `--riavvio`, `--finestra`,
`--principale`, stesso posto); icone della lista dopo il passaggio alla GPU e dopo `ZF_GPU_PERSA`;
`build\motore-minimo.exe` con pannello, menu, avviso e F12. Restano, col mouse vero e la finestra
davanti:

- [ ] `finestre-prova.py riavvio` e `riavvio icona` (due finestre, una ridotta a icona): si è
  fermata perché col PC fermo da ore la finestra non va davanti;
- [ ] i profili letti da un `profili.txt` di prima (nei dati di z-f-dev non c'era: una copia di
  quello vero in `%APPDATA%\z-f-dev`, con `dati-dev.sh salva` prima), aperti dalla tendina;
- [ ] Ctrl+= e Ctrl+− in [z]f: il testo cambia, l'avviso "Testo N px" e la voce in vista
  (`fontSizeStep` del motore, `appFontSize` di [z]f);
- [ ] il tooltip di [z]f su un file, che aspetta le informazioni dal thread (`appTipWait`), e quello
  di un preferito, che non le aspetta;
- [ ] `build\motore-minimo.exe`: il tooltip sul pannello col mouse fermo; Ctrl+M apre il menu con la
  prima voce accesa; Alt+Tab chiude tooltip e menu.

## Frame, messaggi, F12, cornice, GPU e finestre nel motore (prompt 078, z-f-dev, dicembre 2026)

Provati il 10/12 dalla sessione, con la build di prima (`build\prima078\z-f-dev.exe`) e la nuova,
senza tastiera: avvio e frame come prima (`avvio-confronto.sh`, 10 giri); due finestre nello stesso
processo (cartelle consegnate con `finestre_separate`), GPU persa con `ZF_GPU_PERSA` (una perdita,
due ripristini, tutte e due ridisegnano); F12 con le stesse righe nello stesso ordine; misura,
ingrandita e ripristinata con pixel uguali (salvo i minuti dell'ora); `WM_NCHITTEST` su una griglia
della finestra con gli stessi esiti; – □ × con i messaggi non client (riduce, ingrandisce,
ripristina, chiude e il processo finisce). Restano, col mouse vero e la finestra davanti:

- [ ] passando su □ compare il layout di Windows 11 per affiancare la finestra; sceglierne uno;
- [ ] tasto destro sulla barra del titolo (fuori dalle schede): il menu di sistema, e le sue voci
  (Sposta, Ridimensiona, Riduci a icona, Ingrandisci, Chiudi);
- [ ] – □ × si accendono e si spengono sfumando sotto il mouse, × in rosso;
- [ ] ridimensionare dal bordo e dall'angolo, e spostare dalla barra del titolo: la lista segue,
  nessun "messaggio lento" nel registro;
- [ ] Ctrl+N due volte, poi `finestre-prova.py tre` e `impostazioni`, `persa` con le finestre davanti;
- [ ] il doppio clic sulla barra del titolo ingrandisce e ripristina; su una scheda no.

## Disegno, menu, tooltip e avvisi nel motore (prompt 068, z-f-dev, dicembre 2026)

Provati il 10/12 dalla sessione, con la build di prima e la nuova, senza la finestra davanti (davanti
c'era una finestra di sistema di Windows: tasti e clic mandati come messaggi alla finestra di prova,
catture con `PrintWindow`): pixel uguali nella lista, nel menu della lista aperto col tasto Menu e con
la voce attiva spostata da tastiera, nell'avviso "Un nome non può contenere…", nella tendina dei
profili (aperta, voce attiva, casella del nome, profilo creato con i glifi sulla voce attiva) e nel
menu del launcher (processo solo per il menu); "menu contestuale: apertura" in F12 0,015 ms con tutte
e due. Avvio e frame come prima (`avvio-confronto.sh`, 10 giri).

Col mouse vero (Claude, 10/12, z-f-dev a 100%, `SendInput` a piccoli passi e catture nel processo),
passati: il tooltip su file, cartella, unità, scheda e ⚙, tra 400 e 600 ms dall'arrivo, subito
passando alla voce vicina, chiuso da un tasto e dalla rotellina, assente con un menu aperto; il menu
col tasto destro, la voce sotto il mouse accesa, il clic che la esegue ("Nuova cartella"), la
rotellina sul menu della lista in una finestra alta 300 px (scorre fino in fondo, la lista dietro
resta ferma). Dopo un clic sulla voce, col mouse fermo, il tooltip ricompare entro 100 ms, come
nella build di prima del 068: in `docs/z-f/da-sistemare.md`, "Da decidere".

## Lo stato dell'interfaccia in UiState (prompt 067, z-f-dev, dicembre 2026)

Provati il 10/12 senza tastiera: avvio e frame come prima (`avvio-confronto.sh`, 10 giri), il menu
del launcher nel processo solo per il menu e dentro un [z]f acceso (secondo thread dello stesso
processo, anche sul secondo schermo), disegnato. `finestre-prova.py tre` e `impostazioni` si sono
fermate con tutte e due le build, la nuova e quella di prima ("davanti non c'è una finestra della
prova"): il PC era fermo da ore e una finestra nuova non andava in primo piano. Due schermi a scale
diverse: `solo-zyruel.md`, stessa sezione.

- [ ] **Più finestre nello stesso processo:** `python -I -X utf8 prove\finestre-prova.py tre` e
      `impostazioni` (tasti veri: a PC libero).
- [ ] **Il tema in più finestre:** cambiato in una (opzioni), arriva all'altra e tutte e due
      ridisegnano cornice e fondo col tema nuovo, come prima.

## Rettangolo e Ctrl+rotellina nella lista (z-f-dev, dicembre 2026)

Dalla voce di `da-sistemare.md` tolta il 10/12: lista e anteprima di una cartella passano dalla
stessa `mqAxisLost` (`listmouse.cpp`), che chiude il rettangolo solo quando la vista cambia asse.
Verificato sul codice, non a schermo:

- [ ] **Nella lista, in Icone, un rettangolo partito dallo spazio vuoto continua dopo
      Ctrl+rotellina** se lo zoom resta in Icone (come nell'anteprima del 3/12), e si chiude solo
      passando a Elenco (`prove\rotella.py` col tasto premuto, in una cartella di `cartella.sh`).

## Il lavoro sui thread, gli altri moduli (prompt 062, z-f-dev, dicembre 2026)

Le prove a schermo del 062 sono state fatte il 10/12; quelle che vogliono Zyruel o una rete sono in
`solo-zyruel.md`. Dopo il controllo è cambiata la rilettura della tendina dei profili (`PF.reads`
da `workGen`), non riprovata perché davanti c'era una richiesta di Windows:

- [ ] **La tendina dei profili si rilegge** dopo un `profili.txt` cambiato da fuori, e due profili
      creati in due finestre con il file bloccato si scrivono tutti e due:
      `python -X utf8 prove\finestre-prova.py profili` (tasti veri: a PC libero).

## Il lavoro sui thread (prompt 061, z-f-dev, dicembre 2026)

Provati da Claude il 10/12 senza lo strumento dello schermo (tasti veri e catture di
`finestre-prova.py`, in una cartella di `cartella.sh`): nuova cartella e rinomina, F2, Copia percorso
(appunti letti), Ctrl+V nella lista e nella casella di "Vai a", "Vai a" su una cartella non aperta e
su un comando (verifica e lancio di `cmd /c`), copia e incolla con Ctrl+Z, la tendina dei profili
riletta dopo un `profili.txt` cambiato da fuori, il menu "›" (clic mandato alla finestra). Il
tooltip di una voce provato da Zyruel il 10/12. Restano:

- [ ] **Apri terminale qui**, **doppio clic su un file** (si apre con la sua app) e **Cartella
      delle impostazioni** nelle opzioni (si apre in una scheda): partono come prima.

## Correzioni della revisione del rilascio 1.0.0-beta.13 (z-f-dev, dicembre 2026)

Compilate senza avvisi con MSVC e zig il 9/12; non provate a schermo (pubblicata senza, scelta di
Zyruel). Con due riquadri, in una cartella di prova:

- [ ] **Scheda premuta senza muoverla, poi Ctrl+W o Alt+Shift+→:** non succede niente; Esc la lascia.
- [ ] **Tasto destro sul bordo tra due riquadri** (1–4 px a destra della linea), **della barra
      laterale e dell'anteprima di un riquadro non attivo**, anche con un menu aperto: nessun menu,
      nessun riquadro attivato, nessuna riga selezionata.
- [ ] **Tasti del volume con una scheda in mano:** il volume cambia.

## Impostazioni della finestra nel profilo (prompt 052, z-f-dev, dicembre 2026)

Provato da Claude senza schermo: due finestre riaperte da `schede.txt` (barra nascosta e anteprima
in elenco / barra a 330, Preferiti e Unità chiusi, anteprima in Dettagli) si riscrivono ognuna con
le sue; un file senza le chiavi nuove segue `impostazioni.txt`. Da vedere a occhio:

- [ ] Due finestre, una con la barra laterale nascosta e l'anteprima in elenco, l'altra con la barra
      larga e Preferiti chiusi: "Salva profilo", cambia tutto, apri il profilo (anche "in una finestra
      nuova"): ognuna torna com'era.
- [ ] Chiudi [z]f dall'ultima finestra e riaprilo con "Schede riaperte all'avvio": lo stesso.

## Finestre, GPU e icone (prompt 051, z-f-dev, dicembre 2026)

Provati con `prove\finestre-prova.py`: `giri 20` (handle del processo 659 dopo la seconda finestra
chiusa, 661 dopo 20 giri: stabili; non sono gli oggetti USER in particolare) e `persa` (due
finestre: ripristino di tutte e due, "GPU ripristinata" 3,6 e 36,5 ms; il "messaggio lento" 36 ms
è `WM_APP_GPU`, il ripristino già misurato in ARCHITETTURA). Non provati:

- [ ] **Gli oggetti USER del processo** (Gestione attività, colonna Oggetti USER) con 20 finestre
      aperte e chiuse: non crescono (le icone si liberano in `winIconRelease`).
- [ ] **WARP suo su un thread:** il caso (device nuovo che va ma non per questa finestra) non si
      riproduce con `ZF_GPU_PERSA`; letto nel codice, non provato. Nessuna misura di quanto
      bloccava prima.
- [ ] **Una chiavetta inserita con due riquadri su Questo PC:** compare in tutti e due senza F5.
- [ ] **Aggiornamento con più finestre, una nascosta** (closePending): il riavvio riapre le
      finestre come prima.

## Osservatori con più riquadri (prompt 050, z-f-dev, dicembre 2026)

Non provate a schermo (sessione senza controllo dello schermo): compilato senza avvisi con MSVC.
Provato con uno script: su NTFS la rinomina di una cartella sopra quella osservata è negata finché
gli handle sono aperti (punto 3 del prompt: niente da cambiare). Con due riquadri:

- [ ] **Questo PC in un riquadro, clic ripetuti tra i due riquadri:** nessuna rilettura di
      "Questo PC" nel registro (watchRetry esce subito, anche in uno zip).
- [ ] **Modifiche a giro in due cartelle (due riquadri):** la rilettura di ognuno arriva entro
      ~`WATCH_BATCH` dalla sua prima notifica, non dopo il doppio (timer 3 e 17 condivisi).
- [ ] **Disconnessione di un'unità di rete aperta in due riquadri** (Zyruel, rete vera): la
      disconnessione aspetta al più 5 s in tutto.

## Scheda trascinata: guide visibili (prompt 048, z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC. Provato da Claude il 9/12 (z-f-dev, 100%, finestra 2544 × 1000, PC
fermo; messaggi del mouse mandati alla finestra, Esc vero, catture dei pixel; script nello
scratchpad della sessione, non salvato): con 2 riquadri la croce compare in ogni riquadro appena
oltre la soglia, "sposta qui" solo in quello di destinazione; la guida sotto il mouse si colora
(sinistra, destra, sopra, sotto, qui), tornando fuori dalle guide si spegne; Esc le toglie; rilascio
sulla guida destra: terzo riquadro tra i due, con la scheda; su "sposta qui": la scheda in fondo alla
fila dell'altro riquadro, attiva; fuori dalle guide non succede niente. Con 3 riquadri affiancati
(il terzo e il secondo sotto 2 × `PANE_MIN_W`): il riquadro stretto ha solo sopra, sotto e "sposta
qui"; il riquadro della scheda unica non ha guide; "sposta qui" verso il secondo chiude il terzo.
Registro pulito. Da provare:

- [ ] **4 riquadri e riquadro basso:** con un riquadro in basso sotto `2 × PANE_MIN_H` le guide sopra
      e sotto mancano; con 4 riquadri tutte le croci stanno nel corpo.
- [ ] **Tema chiaro:** pixel della guida scelta e del testo (`prove\cattura.ps1 -colori`, non lo
      screenshot dello strumento).
- [ ] **Finestra molto bassa:** se la croce non ci sta nel corpo non compare e la fila di schede
      resta una destinazione.
- [ ] **Con F12 aperto:** una guida coperta dal pannello F12 non compare (e non è una destinazione).

## Scheda trascinata: correzioni del rilascio 1.0.0-beta.13 (prompt 049, z-f-dev, dicembre 2026)

Non provate a schermo (sessione senza controllo dello schermo): compilato senza avvisi con MSVC.
In una cartella di prova con file finti, con due riquadri:

- [ ] **Scheda in mano e rotellina di lato:** nessuna tabella del Markdown scorre sotto.
- [ ] **Scheda in mano e doppio clic centrale / tasto laterale:** nessuna scheda si chiude e la
      cartella non cambia.
- [ ] **Scheda in mano e tasti (anche lettere, tasti Indietro/Avanti del browser o gesto del touchpad):** nessun pannello si apre; Esc annulla.
- [ ] **Tooltip di una scheda** mostra "Trascina: riordina, altro riquadro, dividi, finestra nuova";
      le opzioni (Schede) hanno la riga "Trascina una scheda".
- [ ] **Tasto destro sul bordo tra due riquadri:** nessun menu.
- [ ] **F6 con un riquadro solo:** l'avviso nomina Alt+Shift+→ e Alt+Shift+↓.
- [ ] **Misura:** registro pulito dopo i gesti (nessuna riga "scheda trascinata: …lento"); rilascio
      in uno slot, in una divisione e fuori dalla finestra sotto `LOG_MSG`.

## Schede del primo riquadro (prompt 047, z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC. Provato da Claude il 9/12 (PC fermo, finestre vere di z-f-dev,
pixel catturati, tasti veri; clic con `WM_LBUTTONDOWN` alla finestra): la prima scheda di ogni
riquadro in alto comincia a 4 px dal bordo del suo riquadro con 2 e con 3 riquadri, barra laterale
a 252 e a 150 px (anche con un nome di profilo lungo: si accorcia a "Pro…", ▯ resta dentro la
barra); con la barra nascosta le schede cominciano dopo il blocco; finestra stretta con 13 schede e
nome lungo; ▯ nella barra del titolo mostra e nasconde la barra, anche con il secondo riquadro
attivo (prima scheda a 256 → 118 → 256). Provato anche (messaggi del mouse mandati alla finestra,
senza mouse vero): la linea d'inserimento di una scheda trascinata nel primo riquadro cade tra la
scheda 1 e la 2 (x 475–476 con la barra visibile, 337–338 nascosta, sempre sul confine) e davanti
alla prima (255–256); una scheda lasciata davanti alla prima diventa la prima e attiva; il fondo di
▯ si evidenzia sotto il mouse; il tasto destro su ▯ non apre menu. Registro pulito. Da provare:

- il tooltip di ▯ ("Nascondi/Mostra la barra laterale"), anche quando il riquadro attivo è un
  altro: coi messaggi mandati alla finestra non compare, serve il mouse vero;
- il tasto destro sullo spazio tra il blocco e la prima scheda: menu di sistema e trascinamento
  della finestra (HTCAPTION: non si prova coi messaggi alla finestra);
- ← → ↑ della riga del percorso, ora senza ▯, cominciano al bordo della finestra sopra la barra;
- la larghezza minima con la barra laterale aperta (ora `SIDE_MIN` + `PANE_MIN_W`: provata con
  `SetWindowPos` a 100%, da 300, 800 e 1200 px la finestra si ferma sempre a 490 px di area interna,
  e a barra nascosta a 404; con la barra nascosta e poi Ctrl+B la finestra si allarga a 490). Da
  provare: stringendo col mouse, e un giudizio di Zyruel se il nuovo minimo va bene;
- una finestra agganciata a metà schermo su uno schermo stretto o a scala alta (1366 px a 150%, o
  1920 px oltre il 196%): il minimo con la barra aperta (490 px logici) non ci sta, e Ctrl+B con la
  barra nascosta la allarga e perde l'aggancio. Un limite voluto: da dire a Zyruel se pesa;
- una finestra salvata prima di questa modifica più stretta di 490 px con la barra aperta, riaperta:
  nessuno la allarga all'avvio (`panesFit` parte solo da ▯/Ctrl+B e dai riquadri); da provare;
- il passaggio tra due monitor con scala diversa (150% → 100%): la finestra non si allarga più del
  dovuto (`g_dpiTo`, `WM_DPICHANGED`); non provato, un solo monitor.

## Riquadri nei profili e nelle finestre riaperte (z-f-dev, dicembre 2026)

Prompt 044. Compilato senza avvisi con MSVC e zig. Provato da Claude il 9/12 (PC fermo, finestre
vere di z-f-dev, `prove\riquadri-prova.py`, tutte passate): `vecchi` (file senza riquadri: un
riquadro, profilo vecchio con l'anteprima a destra), `crash` (3 riquadri, processo ucciso per PID:
stesso testo alla riapertura), `profilo` (salva con "Crea profilo…", chiude un riquadro, riapre: tornano
i 3 uguali), `stretta` (4 riquadri nel posto di 600 × 400: la finestra si allarga ai minimi),
`cattive` (file scritti male: un riquadro con le schede di tutti, niente crash), `riavvio`, `nuova`
(profilo con 2 finestre "in una finestra nuova", anteprime dei blocchi giuste), `aggiungi` (cartella
data all'avvio dopo le schede salvate), `chiusa` (`riapri_schede`). Misure: testo di sessione con 3
riquadri 0,02–0,03 ms; "riquadri: riaperti" 0,21 ms. Da provare:

- un profilo con 4 o 5 riquadri affiancati riaperto su uno schermo più piccolo (un monitor con
  l'area di lavoro sotto la somma dei minimi, o la scala a 175%): la finestra si ferma all'area di
  lavoro e non esce dallo schermo (`panesFit` la sposta indietro se serve; `WM_GETMINMAXINFO`
  non chiede di più), le divisioni si stringono in proporzione (`paneSplitLen`), nessuna si perde
  e riaprendo su uno schermo grande tornano le misure salvate. Deduzione dal codice, non provata
  su uno schermo vero: qui l'area di lavoro è di 2560 px;
- `--profilo=<nome>` da riga di comando e l'opzione `profili_apertura=schede` con un profilo a più
  finestre e più riquadri;
- Alt+P e l'anteprima aperta in riquadri stretti dopo la riapertura (aperta in uno, chiusa negli
  altri: ognuno come salvato);
- schede in attesa di un riquadro non attivo: si leggono quando lo si attiva e il titolo della
  finestra resta quello del riquadro attivo;
- scelte "Proposta di Claude" sulla riapertura dei profili (DESIGN §7, "Finestre riaperte"; lo
  stato in `locale/scelte-design.md`) da confermare da Zyruel.

## Sessione, GPU e prove delle finestre: correzioni da da-sistemare (z-f-dev, dicembre 2026)

Dalle voci di `docs/z-f/da-sistemare.md` del 9/12. Compilato senza avvisi con MSVC e zig. Provati da
Claude il 9/12 senza lo strumento dello schermo (PC fermo, tutte passate): `finestre-prova.py`
`esterno`, `esterno separate`, `riavvio`, `riavvio icona`, `persa`; `avvio-confronto.sh --subito`
(la stessa build contro sé stessa, 2 giri: differenze entro 3,5 ms); `cartella.sh --apri --misura
2300 1250` (finestra 2300 × 1250). Le prove nuove avevano due errori loro, corretti (conto delle
finestre dopo la chiusura; `tasklist` in `-X utf8`). Provato da Claude con lo schermo (z-f-dev
MSVC, 100%, `riapri_schede=1`, `finestre_separate=1`, una cartella di 3000 file): chiudere l'unica
finestra durante un'operazione sui file (Cestino di 3000 voci): il processo vive finché finisce e
il file resta con quella finestra; copia o Cestino in A, chiudere A e poi B: il file resta con B
(al riavvio torna B); il file ha le due finestre subito dopo l'avvio della seconda. Una cartella
consegnata da fuori mentre A è nascosta apriva una finestra nuova e lasciava il file "pulito" e con
la finestra già chiusa: corretto (`sessionUpdateLocked` dice se la voce è nuova; `sessionOnTimer`
rimette il file "aperto=" e toglie le finestre distrutte) e provato da Claude il 9/12 con
`finestre-prova.py nascosta` (Cestino di 6000 file in A, A e B chiuse, cartella da fuori: file con
`aperto=` e la sola finestra nuova; alla chiusura, senza `aperto=` e una finestra). Provato da
Claude il 9/12 (PC fermo da 90 minuti, senza schermo), con prove nuove di `finestre-prova.py`:
`crash` (processo con due finestre ucciso per PID: il file resta con `aperto=` e le due finestre;
il processo nuovo le riapre, il file diventa `riaperto=`); `bloccato` (`schede.txt` tenuto 70 ms
all'avvio, 3 volte su 3: il registro dice "riletto", le due finestre tornano); `nascosta scheda`
(`sessionReshown`: senza `finestre_separate`, la principale nascosta torna visibile con la
cartella da fuori, file con `aperto=` e una finestra). Un blocco oltre i 100 ms perde la sessione:
`docs/z-f/da-sistemare.md`, "Da decidere". Da provare:

- schede.txt: con due copie in corso in due finestre, chiuse una dopo l'altra, torna l'ultima
  chiusa anche se finisce dopo (provato a schermo con una copia sola e il Cestino; non con due
  copie);
- GPU: `finestre-prova.py persa` passata il 9/12; con la GPU persa a Windows 7/8 la CPU non gira a vuoto,
  nemmeno con uno scorrimento in corso (Deduzione); la finestra rimasta sul suo WARP (`A.ownWarp`,
  timer 4, `GPU_REGAIN`) e i tentativi di `GPU_RETRY_SLOW` non si possono provocare con
  `ZF_GPU_PERSA`, che simula solo la perdita: Deduzione dal codice, non provati (anche il tetto
  `GPU_REGAIN_TRIES` e il tentativo che resta nel registro);

## Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata (z-f-dev, dicembre 2026)

Dal prompt 043 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC il 9/12. Provato da Claude
il 9/12 con lo schermo (z-f-dev MSVC, 100%, `prove/cartella.sh tab043 30`, due riquadri con
Alt+Shift+→): file trascinati dal riquadro di sinistra al destro, con avviso e hover sul riquadro non
attivo (lista, percorso, scheda), spostamento e Ctrl+Z; scheda trascinata su un'altra fila (diventa
attiva lì); sul bordo destro e sul bordo inferiore di un riquadro (area mostrata, scheda sola nel
riquadro nuovo, attivo); l'unica scheda di un riquadro sul bordo di un altro (il suo riquadro si
chiude); fuori dalla finestra (finestra nuova sulla cartella della scheda, dove si è rilasciato, il
riquadro di partenza chiuso). Provato da Claude anche il 9/12 sera (stesso modo, finestra
2300 × 1250): l'avviso "Spostato in …" non compare quando la cartella di destinazione è mostrata
nell'altro riquadro e compare altrimenti; la scheda sul lato sinistro, sul bordo alto e in un angolo
(vince il lato: l'area mostra la metà sinistra); l'unica scheda sul bordo del suo stesso riquadro:
niente area e niente succede; con "Vai a" aperto il clic sulla scheda chiude Vai a e non la sposta
(il guard `gotoIsOpen` non si raggiunge col mouse). Provato da Claude il 9/12 mattina con lo schermo
(z-f-dev MSVC, 100%, finestra 2000 × 1000): trascinando un file, la lista del riquadro non attivo
scorre vicino al bordo in basso e a quello in alto; scheda nella sua fila con titoli diversi
(linea d'inserimento, la scheda attiva resta attiva e il suo indicatore la segue); scheda sul lato
superiore di un altro riquadro con due schede nel riquadro di partenza (nasce un riquadro sopra, la
partenza tiene la scheda che resta); in Icone, la scheda su un lato di un altro riquadro: le
miniature compaiono nel riquadro nuovo. Registro pulito. Da provare:

- l'hover del riquadro non attivo si spegne lasciando il riquadro (nello zoom non si vedeva nemmeno
  l'hover sul riquadro non attivo: è tenue, serve un confronto di pixel con `cattura.ps1`);
- scheda "Questo PC" staccata: la finestra nuova è su Questo PC (provato da Claude il 9/12, dopo la
  correzione); con la barra delle applicazioni in alto o a sinistra, o su un secondo schermo, la
  finestra nuova nasce dove si è lasciato il mouse (corretto il 9/12 togliendo lo scarto tra
  area di lavoro e schermo principale, `tabDragCommit`; non provato con la barra spostata); tasto
  destro, centrale e rotellina con la scheda in mano non fanno niente;
- l'unica scheda dell'unico riquadro trascinata fuori dalla finestra: cursore di divieto, non
  succede niente; staccata fuori da una finestra massimizzata o su un altro schermo;

## Riquadri, fase 3: dividere, disegnare e attivare (z-f-dev, dicembre 2026)

Dal prompt 041 (NOVITA 1.0.0-beta.13, "Riquadri affiancati"). Compilato senza avvisi con MSVC
l'8/12. Provato da Claude l'8/12 con lo schermo (z-f-dev MSVC, 100%): divisione a destra e in
basso fino a 4 riquadri, ognuno naviga da solo (doppio clic, barra laterale sul riquadro attivo);
clic che attiva; F6; Ctrl+W e × sull'ultima scheda chiudono il riquadro e il vicino prende lo
spazio; bordi verticale e orizzontale trascinati e doppio clic (metà e metà); la finestra si
trascina dalla fila di schede del riquadro in alto a destra; finestra stretta: avviso "troppo
stretto" e la finestra non si stringe sotto i minimi; rotellina su un riquadro non attivo; frame
con 4 riquadri (mediana 0,18 ms, ARCHITETTURA "Riquadri"). Provato da Claude il 9/12 con lo
schermo (z-f-dev MSVC, 100%, `prove/cartella.sh`, 3 e 4 riquadri): Shift+F6 torna al riquadro
precedente e dal primo salta all'ultimo; "Vai a" (Ctrl+P) si apre sul riquadro attivo e la cartella
scelta si apre lì; Nuova cartella e Incolla (copiato da un altro riquadro) agiscono sul riquadro
attivo e non sugli altri; tasto destro su una voce di un riquadro non attivo lo attiva e apre il
menu della voce; clic centrale su una cartella di un riquadro non attivo lo attiva e apre la
scheda in sottofondo; anteprima in basso in un riquadro diviso in basso: lista, barra di stato,
anteprima e sua barra dentro il riquadro; ingrandire e ripristinare con 4 riquadri: bordi come
prima; cartella lenta (`ZF_LETTURA_LENTA=4000`) aperta in un riquadro non attivo: "caricamento…"
nella sua barra e la lista arriva lì, il riquadro attivo non cambia (la rotella di punti non
l'ho guardata da vicino). Le miniature in Icone in un riquadro non attivo non sono più l'icona
della shell: dal prompt 042 compaiono in tutti i riquadri (visto il 9/12). Niente resta aperto
in questa sezione.

## Profili con tutte le finestre (z-f-dev, dicembre 2026)

Dal prompt 037 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig l'8/12. Provato da
Claude l'8/12 con lo schermo (z-f-dev MSVC): un profilo con tre finestre salvato e riaperto uguale
(posti, schede, voci, anteprime); un profilo di prima (una finestra) aperto con tre finestre ne
lascia una; tre finestre su tre aperte; "In una finestra nuova"; `--profilo=` con tre finestre; la
finestra da cui si apre il profilo resta davanti. Dopo l'apertura a catena: un profilo di quattro
finestre su una sola aperta, al posto delle schede e con `--profilo=`, tutte al loro posto e in
ordine, la prima davanti. Provato da Claude il 9/12 con lo schermo (z-f-dev MSVC, 100%, quattro
finestre in griglia 2 × 2 su cartelle diverse, profilo "Quattro"): "In una finestra nuova": le
quattro nuove si aprono davanti, nell'ordine del profilo (la finestra che l'ha salvato, poi le
altre dall'alto in basso), con le quattro di prima sotto; riaperto al posto delle schede con otto
finestre ne restano quattro; una finestra ingrandita e una ridotta a icona salvate nel profilo:
riaperto, la prima torna ingrandita, restringendola va a 1270 × 700 come salvato, la ridotta resta
ridotta; una finestra che aspetta la fine di una copia (6000 file, chiusa subito dopo Incolla):
non entra nel profilo salvato intanto (3 finestre su 4) e aprendo il profilo non riceve una parte
(ne nasce una nuova, quella nascosta resta com'è e si chiude a fine copia); il profilo aperto al
posto delle schede su tre finestre con una ingrandita, due volte: nessun frame lento nel registro
(solo "attesa vsync lunga"). Resta:

- [ ] Una finestra ridotta a icona che è quella da cui si apre il profilo: non resta ridotta (non
  provato: l'opener era sempre una finestra normale).

## Processo unico, fase 5: un device per tutte le finestre (z-f-dev, dicembre 2026)

Dal prompt 036 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig l'8/12. Provato da
Claude l'8/12 senza lo schermo (`finestre-prova.py scorri`, due giri alternati con la build di
prima; i numeri in ARCHITETTURA, "Avvio, finestra e rendering"): tre finestre partono e chiudono
col processo, due scorrono insieme con frame a 0,09 ms; avvio ibrido, `--gpu=warp` e `--gpu=hw`
con una finestra; GPU persa simulata (`ZF_GPU_PERSA`) con una e con due finestre, ripristinata in
tutte; Ctrl+N a 145 ms dall'avvio ibrido; tempi d'avvio uguali alla build di prima entro il rumore.
Win+Ctrl+Shift+B mandato con lo strumento dello schermo e due finestre aperte: nel registro niente
"GPU persa", le finestre continuano a disegnare sullo stesso device. Restano:

- [ ] "messaggio lento 0x0020" (`WM_SETCURSOR`, 54 ms) visto una volta l'8/12, 105 ms dopo l'avvio
  di una finestra di prova mentre il PC era in uso; il primo in tutto il registro. Il gestore di
  [z]f fa solo un confronto di coordinate: Deduzione, il tempo è di Windows al primo passaggio del
  mouse (come 0x0006). Se ricompare a PC fermo, è da capire.

## Processo unico, fase 4: finestre riaperte dopo un crash (z-f-dev, dicembre 2026)

Dal prompt 035 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig il 5/12. Provato da
Claude il 5/12 con soli processi e file (z-f-dev con `finestre_separate` per la seconda finestra,
dati salvati e rimessi con `dati-dev.sh`): con due finestre `schede.txt` ha `aperto=<pid>` e due
blocchi; `taskkill /F` e un avvio senza cartella riaprono le due finestre nello stesso processo,
ognuna sulla sua cartella e la seconda al suo posto, con `riaperto=<pid>` per 10 s e poi
`aperto=`; un altro `taskkill /F` in quei 10 s e l'avvio dopo apre una finestra sola; con
`aperto=` di un processo vivo non si riapre niente; chiusa una finestra esce dal file, chiusa
l'ultima il file resta senza segno e un avvio normale (opzione spenta) apre una finestra sola.
Provato da Claude il 9/12 con lo schermo (z-f-dev MSVC, 100%, `riapri_schede=1`, processo ucciso
con `taskkill /F` e avviato di nuovo, schermo catturato ogni 0,3 s da uno script): dopo un crash
con due finestre l'avviso "[z]f non si era chiuso bene…" compare in rosso nella barra di stato
della prima finestra, resta dopo l'arrivo della prima cartella e sparisce dopo circa 4 s; un
secondo crash entro 10 s dalla riapertura: il processo nuovo apre una sola finestra e l'avviso
rosso comincia con "[z]f s…" (è "si era chiuso di nuovo…", la frase è troncata dalla barra stretta
con l'anteprima aperta: non letta per intero); un profilo salvato con le due finestre ("Doppia"):
dopo il crash il suo nome è sul pulsante dei profili di tutte e due; due finestre (la seconda
ingrandita) chiuse a una a una con la ×, in tutti e due gli ordini, al riavvio torna solo l'ultima
chiusa, con la sua cartella e senza avviso. Restano:

- [ ] Dopo un riavvio di Windows con le due finestre aperte (`WM_ENDSESSION`) tornano tutte e due,
  senza l'avviso (serve il PC di Zyruel o un riavvio: non provato).
- [ ] Il testo intero dell'avviso del secondo crash: con la finestra stretta si legge solo
  "[z]f s…" (il tooltip o una finestra larga lo mostrano?).

## Giunzione rinominata, code delle miniature con più finestre (z-f-dev, dicembre 2026)

Da `docs/z-f/da-sistemare.md` (NOVITA 1.0.0-beta.13). Compilate senza avvisi con MSVC e zig il 4/12.
Provato da Claude il 4/12 senza schermo (z-f-dev ridotta a icona, il titolo letto dal processo):
una giunzione aperta e rinominata da fuori segue il nome nuovo (la build di prima andava alla
destinazione); una cartella dentro una giunzione, rinominata, resta sul percorso con la giunzione;
una cartella normale rinominata segue come prima; una giunzione rinominata col nome della sua
destinazione resta nella cartella sopra; con una `subst` (`Q:`) una rinomina di sole maiuscole
resta su `Q:\…`. Le code: misurate a parte
(`prove\coda-miniature-misura.cpp`), stesse richieste nello stesso ordine. Provato da Claude il 9/12
con lo schermo (z-f-dev MSVC, 100%): due finestre affiancate in Icone piccole (40%, non 20%) sulla
stessa cartella di 1500 file (`griglia-prova.py 0.5`), scorse una dopo l'altra con la rotellina: le
miniature arrivano in tutte e due e nessuna resta vuota; il registro non ha frame lenti nuovi
(solo "attesa vsync lunga"). Niente resta aperto in questa sezione.

## Indietro e Avanti con la voce, atlante dell'anteprima, unità collegate (z-f-dev, dicembre 2026)

Da `docs/z-f/da-sistemare.md` (NOVITA 1.0.0-beta.13). Compilate senza avvisi con MSVC e zig il 4/12.
Provato da Claude il 4/12 senza schermo: con una `subst` (`Q:` su una cartella di prova) la
cartella aperta, rinominata da fuori, poi rinominata cambiando solo le maiuscole, poi spostata in
un'altra cartella: il titolo resta sempre su `Q:\…` (prima diventava il percorso su C:). Provate
da Claude a schermo il 4/12 sera, a 100% (2560 × 1440): Indietro e Avanti ritrovano la voce
(Alt+← e Alt+→, dopo Alt+↑, dopo un preferito, l'ultima di 52 voci con la lista che scorre, la
voce eliminata intanto con il cursore sulla prima; Backspace toglie solo dal filtro, la cartella
sopra è Alt+↑); atlanti con `griglia-prova.py`: lista al 20% a finestra ingrandita e anteprima
stretta in Icone grandi, tutte le miniature, F12 80 MB; lista in Dettagli e anteprima in Icone
16 MB; anteprima chiusa 64 MB; lista da Dettagli di nuovo in Icone e da 40 a 20% senza muovere il
mouse, miniature giuste subito; anteprima larga metà finestra al 20% (circa 120 voci), tutte, F12
"370 sulla GPU (80 MB)". Restano:
- [ ] Nuova cartella, subito clic sul preferito della stessa cartella, poi Alt+← prima che la
      cartella compaia: tornati, la rinomina della cartella nuova parte lo stesso. Serve una
      creazione lenta (una cartella su `\\127.0.0.1\c$`, o `ZF_LETTURA_LENTA`): in locale la cartella
      compare prima di Alt+←;

## Sei piccole correzioni: avvisi, maiuscole, F5, profili (z-f-dev, dicembre 2026)

Da `docs/z-f/da-sistemare.md` (NOVITA 1.0.0-beta.13, Correzioni). Provata da Claude il 4/12 senza
schermo, col titolo della finestra (`prove\finestre.ps1`): la cartella aperta rinominata da fuori
"Viaggi" → "viaggi" → "Vacanze" → "VACANZE", il titolo segue ogni volta; registro pulito.
Provate da Claude a schermo il 4/12 sera: gli avvisi delle rinomine (nessuno per le maiuscole,
"Cartella spostata in …\Vacanze"; con `ZF_LETTURA_LENTA` A → A0 → A, in due finestre, l'ultimo
dice il nome finale); F5 che riconta una sottocartella, anche coi gruppi per Dimensione; gli
avvisi di Nuovo file e Nuova cartella in `C:\Windows` e della rinomina di un file tenuto aperto;
annulla e ripeti della creazione da un'altra cartella, anche "nel Cestino perché non era vuota".
Restano:
- [ ] Copia di due file in una cartella, uno più grande del Cestino, poi Ctrl+Z confermando
      l'eliminazione definitiva: "Annullata la copia: 2 elementi eliminati, 1 nel Cestino";
- [ ] con l'ordine per Dimensione (dal più grande) in una cartella con sottocartelle già contate,
      F5: le cartelle restano al loro posto con i totali di prima, che poi si aggiornano (Claude,
      4/12: l'ordine finale è giusto, ma lo stato intermedio dura meno di quanto lo strumento
      riesce a guardare);

## Nuova cartella e Nuovo file nel menu (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 3/12 (DESIGN, "Menu contestuale"). Provate da Claude a schermo
il 4/12 sera: i menu di file, cartella, sfondo, Questo PC e di un'unità; Nuovo file dal menu e con
Ctrl+Shift+F (scorciatoia mostrata), "Nuovo file (2).txt" la seconda volta, "Nuovo file"
selezionato senza ".txt"; Ctrl+Z dopo la rinomina ("Annullata la creazione di alfa.txt"), Ctrl+Y
(ricreato vuoto), scritto da fuori e Ctrl+Z ("è stato modificato dopo"); rinomina aperta,
un'altra app davanti e ritorno, Invio, poi i due Ctrl+Z; Esc, F2, i due Ctrl+Z; nell'anteprima di
una cartella (nasce lì); nello zip le due voci spente; niente di questi file nel Cestino.
Ctrl+Shift+F premuto di nuovo con la rinomina aperta non crea un secondo file (va alla casella):
voluto, deciso da Zyruel il 4/12 (DESIGN, "Menu contestuale"). Restano:
- [ ] misura: tempo da Ctrl+Shift+F alla rinomina aperta (Nuova cartella: circa 60 ms, con una
      copia strumentata), da scrivere in ARCHITETTURA, "Misurato".

## Dissolvenze leggere: menu, "Vai a", glifi (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12 sera (DESIGN §5, "Dissolvenze leggere"). Provati da
Claude il 2/12 a 100%, leggendo i pixel dello schermo ogni ~5 ms mentre il mouse o un tasto veri
cambiavano la voce (uno script dello scratchpad con `SetCursorPos`/`keybd_event` e una `BitBlt`):
la voce del menu entra in ~60 ms e quella lasciata esce in ~200 ms; il fondo di salva nella
tendina dei profili entra in ~70 ms, e da salva a elimina uno esce mentre l'altro entra; il fondo
del cestino di un preferito entra passando dalla voce al cestino; "Togli?" tiene il fondo pieno col
mouse sul nome, Esc lo toglie; in "Vai a", con la voce attiva sulla quarta riga, una lettera
scritta lascia la prima voce accesa subito e nessun fondo sulla quarta; F12: preparazione del
frame 0,20 ms, peggiore 0,34; a riposo 16 ms di CPU in 3 s. Restano:
- [ ] un'altra finestra che cambia i profili a tendina aperta, col mouse su "Crea profilo…": la
      voce resta accesa e nessun fondo su un altro profilo. (Claude, 3/12: i profili si rileggono
      all'apertura della tendina e la rilettura arriva in pochi ms, prima che lo strumento porti il
      mouse su una voce; aperta con Ctrl+Shift+P col mouse fermo dove stava "Crea profilo…" e un
      profilo aggiunto a `profili.txt` da Bash, la voce attiva è la prima, il profilo nuovo compare
      e quello sotto il mouse non ha fondo. Serve una build che ritardi la rilettura.)

## Tooltip sopra F12, una lettura in meno cambiando cartella (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12 sera. Provati a schermo da Claude, a 100%: il tooltip non
compare col mouse sopra F12 su una voce della lista, e uno già aperto si chiude entrando nel
pannello; un file creato da fuori e, 15 ms dopo, il clic (`prove\clic.py`) su un preferito di
un'altra cartella: F12 conta la notifica e nessuna ricarica. Restano:
- [ ] il mouse fermo sopra F12 su una scheda: niente tooltip. (Claude, 3/12: sopra una voce della
      barra laterale coperta da F12 nessun tooltip, fuori sì; F12 sta nella zona della lista e non
      copre le schede neanche con la finestra di 984 × 672: forse non serve.)

## Cartella che non si apre, "Ricollega…" durante l'apertura, tag XML lunghi (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato (Zyruel lontano dal PC, niente schermo):

- [ ] Nuova cartella su una condivisione (`\\localhost\C$`) e clic sul preferito spento
      (`prove/rete-prova.sh crea`) **arrivato prima che la rinomina si apra**: all'errore si resta
      nella cartella e la rinomina della cartella nuova si apre. In locale la rinomina si apre circa
      60 ms dopo Ctrl+Shift+N: a mano e con lo strumento dello schermo il clic arriva dopo, e allora
      conferma la rinomina (DESIGN §7, "Durante una rinomina la tastiera resta alla casella") e si resta sulla cartella
      nuova, selezionata, senza rinomina: è ciò che si è visto il 2/12, corretto. Serve
      Ctrl+Shift+N col clic mandati insieme (`prove\clic.py`). (Passato
      in locale, Claude, 2/12, in una copia strumentata con Nuova cartella e clic mandati per PID:
      all'errore, 36 s dopo, la cartella si rilegge e la rinomina si apre sulla cartella nuova; il
      file creato da Bash durante l'attesa si vede all'errore; il cambio di scheda durante l'attesa.)

## Rettangolo e cartella cambiata, una lettura sola dopo le operazioni (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato (sessione senza schermo):

- [ ] Nuova cartella e subito un clic su un'altra cartella, arrivato prima che la rinomina si apra
      (circa 60 ms in locale: vedi "Cartella che non si apre…"): la rinomina non compare per un
      istante nella lista che si lascia. (Lo screenshot arriva a cambio finito: serve una cattura
      veloce, come `prove\rotella-cattura.ps1`.)

## Finestre nuove, profili in attesa, Alt+Spazio nel registro (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Provato da Claude il 2/12 senza toccare mouse e
tastiera: Alt+Spazio (`WM_SYSCHAR` mandato alla finestra) e tasto destro sulla barra del titolo
(`WM_NCRBUTTONUP`) aprono il menu della finestra (finestra `#32768` visibile), che resta aperto
3 s: la build di prima registrava "messaggio lento 0x0106" di 3009 ms, questa niente in tutti e
due i casi. Non provato:

- [ ] Due profili in attesa di `profili.txt` (solo con una build di prova che ritarda la scrittura,
      per esempio uno `Sleep` di qualche secondo in `profilesMake`: un file bloccato non basta,
      perché dopo circa 80 ms il salvataggio fallisce e da lì ogni apertura dà subito il suo
      avviso): con "Un profilo si apre: In una finestra nuova", salvare A, aprirlo, salvare B,
      aprirlo, entro il ritardo: a scrittura finita si aprono due finestre, ognuna col suo profilo;
      A aperto due volte dà due finestre. Con lo stesso ritardo e il file poi bloccato (il
      salvataggio fallisce): un avviso solo, "Impossibile aprire i profili A e B in finestre
      nuove…", nessuna finestra.

## Issue #13 e #14: unità in Questo PC, caselle col mouse (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato a schermo:

- [ ] Questo PC all'avvio (prima che la barra laterale legga le etichette): le lettere, poi i nomi
      e le destinazioni delle unità di rete (il posto della colonna c'è da subito). (Troppo veloce
      per gli screenshot: serve una cattura veloce.)

## Preferiti-file, avvisi e anello: prompt 018 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Provato a schermo da Claude il 2/12 sera (build di
d247629): trascinati sui preferiti file e cartella, coi file cancellati da Bash col tasto del mouse
ancora premuto, i tre avvisi arrivano in rosso ("resta fuori file-10.txt…", "… (e altri 1)",
"Impossibile aggiungere ai preferiti file-13.txt: … (e altri 1)" con due file spariti su due).
Restano:

- [ ] Due preferiti-file su una rete spenta (`\\192.0.2.1\…`) cliccati a 100 ms l'uno dall'altro:
      all'esito ognuno finisce il suo giro. (Claude, 3/12, coi clic veri di `prove\clic.py` a circa
      120 ms e catture della colonna dei glifi ogni 30 ms: l'anello del primo entra circa 200 ms
      dopo il suo clic, quello del secondo circa 200 ms dopo il suo, e dopo 25 s tutti e due col
      glifo rosso. Il giro finito all'esito chiede catture veloci al momento dell'errore.)

## Profili e barra del titolo: prompt 017 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC e con zig il 2/12. Provato da Claude il 2/12 senza toccare mouse e
tastiera: `z-f-dev --profilo=Prova017` (lettura riprovata ora in `profilesReadRetry`) apre le due
schede del profilo con quella attiva giusta, registro pulito. Non provato a schermo (Zyruel fuori
casa):

- [ ] Barra del titolo con una finestra sempre in primo piano sopra (Gestione attività con "Sempre
      in primo piano"): chiudere due schede con la ×, poi portare il mouse sulla finestra che copre
      la barra: le schede tornano alla loro larghezza; sulla barra libera restano ferme come prima.

## Correzioni prima della 1.0.0-beta.11 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC (`build.bat dev`) il 2/12. Provato a schermo da Claude il 2/12
(z-f-dev con `prove\dev.bat`, cartella di prova con file finti): il tooltip resta e si aggiorna se
una ricarica lascia la stessa voce sotto il mouse, si chiude se ne porta un'altra; un profilo
aggiunto a `profili.txt` da fuori con la casella del nome aperta resta dopo Invio; con il file
bloccato da un altro processo la tendina tiene i profili, e un profilo salvato intanto resta in
memoria e arriva nel file col salvataggio dopo lo sblocco, o da solo col tentativo a tempo
(`PROFILE_RETRY`: sbloccato alle 01:18:09, scritto alle 01:18:12). Restano:

- [ ] Due finestre di [z]f vere che salvano profili diversi una dopo l'altra, senza riaprire la
      tendina: nel file ci sono tutti e due.

## Preferito-file con la rete caduta; avviso della copia nascosta: prompt 015 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC (`build.bat dev`) l'1/12. Provato a schermo da Claude l'1/12 sera
(z-f-dev con `prove\dev.bat`, cartella di prova con file finti, un preferito-file finto su
`\\192.0.2.1\prova`, che non risponde; registro con le sole voci normali):

- [ ] Il primo clic sulla finestra appena avviata (non ancora attiva), con `animazioni=0`, su una
      voce col glifo: non ha aperto niente, il secondo sì; non capito se il primo clic arriva.
      (Claude, 4/12 notte, preferito-file su `\\192.0.2.1`, glifo rosso, un'altra z-f-dev attiva:
      una volta su tre il primo clic sul nome non ha fatto partire l'anello, il secondo sì, nella
      prima finestra appena avviata; le altre due, una appena avviata e una già usata, l'anello è
      partito al primo clic. Un preferito-cartella si apre al primo clic. Da capire quando.)
- [ ] Un preferito-file locale che si apre subito: nessun anello (non provato per non aprire app
      sul PC; dipende da `LOADING_AFTER`, 150 ms).

## Sei correzioni dalle prove dell'1/12 (z-f-dev, dicembre 2026)

Le sei voci sono state tolte da `docs/z-f/da-sistemare.md`; resta lì un punto venuto dal controllo
(F12 con l'anteprima in basso). Punto di partenza del rettangolo dopo una ricarica e rimappatura
per nome in un posto solo: prompt 016, provati da Claude in Dettagli, in Elenco, in Icone (da una
voce) e nell'anteprima di una cartella (Dettagli, in basso), con un file nuovo in cima durante il
trascinamento, e in Dettagli per Dimensione con un totale di cartella arrivato a metà. Prove con
due finestre di `prove\dev.bat` e file finti. Con la build finale (0cb09d3) Claude ha ripetuto il
rettangolo da file-30 in Dettagli con un file nuovo in cima (2/12): l'inizio resta su file-30; la
misura della ricarica in WinSxS è in `docs/z-f/ARCHITETTURA.md` ("Selezione col rettangolo").
Provate da Claude il 2/12 sulla build finale anche: il tooltip dopo Alt+Tab verso una seconda
z-f-dev sopra il mouse (spostata poi senza attivarla: la prima, inattiva col mouse sopra, non lo
rimette); F12 con gruppi per Tipo, filtro "file" e tre .lnk a 984 × 672 (due colonne), 1984 × 1382
(una colonna) e 404 × 664 (si perdono le ultime righe); Ctrl+rotellina con `rotella.py` e finestra
ridimensionata con `SetWindowPos` col tasto del mouse premuto, poi un file nuovo in cima (l'inizio
resta su file-30, anche quando in Elenco passa in un'altra colonna); rettangolo dallo spazio vuoto
in Icone sotto file-20, che con un file nuovo va a capo a sinistra (il punto scende di una riga,
file-20 resta fuori); rinomina aperta su file-20 con un file nuovo in cima (la casella scende con
lei, col testo).

- [ ] "frame lento (CPU)" 25,3 ms al primo frame aprendo WinSxS con `prove\dev.bat` (1/12, 23:56):
      su WARP, prima di qualsiasi ricarica; capire se è normale per 30.000 voci. Il 2/12 WinSxS
      aperta due volte (00:12 e 00:13) senza questa voce. Il 2/12 pomeriggio, aprendo WinSxS (anche
      ridotta a icona) e una cartella di prova da 30.000 file: "messaggio lento 0x8002" 28,7–41,3 ms
      in 4 aperture su 5, cioè `WM_APP_GPU` (il passaggio WARP → GPU, `onGpuReady`, col primo frame
      sulla GPU). Non viene dalla ricarica (`remapByName`, corretta lo stesso giorno).
- [ ] "frame lento (CPU)" 67,1 ms (2/12, 00:22:02) ridimensionando con `SetWindowPos` la finestra
      di prova da 404 × 664 a 984 × 672, con F12 aperto, gruppi per Tipo e filtro: `WM_SIZE` disegna
      subito; da capire cosa costa in quel frame. Il primo ridimensionamento di un'altra finestra
      (00:17:40) ha dato "Present lento" 28,6 ms: forse il primo Present dopo `ResizeBuffers`
      (deduzione).
- [ ] Menu di una colonna → "Raggruppa per…" → Tipo: una volta (2/12) il clic non ha raggruppato;
      rifatto subito dopo, e poi con Data modifica, ha raggruppato al primo clic. Non riprodotto
      (anche Claude, 2/12 sera: due volte di fila, al primo clic; 4/12 notte: tre volte su tre,
      alternando con "Nessun gruppo").

## Profili: prompt 013 (z-f-dev, novembre 2026)

Prove in z-f-dev con `prove\dev.bat`, in una cartella di prova con file finti; un `profili.txt`
scritto a mano in `%APPDATA%\z-f-dev` basta per le prove senza schermo.

- [ ] Le schede inattive di un profilo lette solo quando le si apre: non guardato.

## Anteprima, Markdown e tastiera: prompt 008 (z-f-dev, novembre 2026)

File di prova: `python -I prove\formattata-prova.py <cartella>`; il tokenizer di
`prove\formattata-tokenizer.py` (`--righe`) confronta la build di prima e quella di dopo. I numeri
«n. N» sono quelli delle voci di `docs/z-f/da-sistemare.md` di allora, corrette nel commit f0d6dfb.

Da provare:
- [ ] `md_tabelle_larghe_252k.md`: trascinando la selezione oltre il bordo basso col mouse fermo,
      la barra della tabella che arriva sotto il mouse compare (n. 17, commit f0d6dfb). Il 30/11 la selezione
      scorreva, ma la barra sta sotto la griglia e restava fuori dalla vista;

## Correzioni di da-sistemare prima della 1.0.0-beta.10 (z-f-dev, novembre 2026)

Da provare:
- [ ] compilazione incrociata da Linux col comando di `/prova` (sessione cloud): zero avvisi.

## Markdown letto nell'anteprima (z-f-dev, novembre 2026)

File di prova: `md_tutto.md`, `md_selezione.md` e `md_252k.md` di `prove\formattata-prova.py`.
Misure in `docs/z-f/ARCHITETTURA.md`, "Markdown letto".

- [ ] allargare e stringere il pannello con un `.md` aperto: il testo va a capo di nuovo, niente
      scatti (l'impaginazione è 1,06 ms sul file da 252 KB coi glifi già pronti, 2,4–2,7 la prima
      volta);
- [ ] con il monitor al 100% e con un altro carattere scelto nelle opzioni: titoli e codice
      allineati sulla linea di base;
- [ ] la selezione nel tema chiaro, trascinando oltre il bordo alto e con l'anteprima in basso;

## Voci di rete non raggiungibili nella barra laterale (z-f-dev, novembre 2026)

Preferiti finti per le prove: un server inesistente `\\192.0.2.1\prova` (il glifo arriva dopo
circa 40 s), `Q:\prova` (lettera che non c'è), `\\127.0.0.1\nonesiste` (67 in 2 ms). Da provare:

Il glifo cliccabile:

Correzioni del prompt 009 (30/11). Per "Ricollega…" riuscito senza un server vero serve una copia
strumentata (ricollegamento finto di 4 s, rilettura della barra ritardata di 4 s). Da provare:
- [ ] "Elimina percorso di rete" con il Cestino disattivato su C:: la shell chiede l'eliminazione
      definitiva, poi l'avviso "Percorso di rete eliminato definitivamente" (non provato: andrebbero
      cambiate le impostazioni del Cestino).

## Correzioni della revisione prima della 1.0.0-beta.9 (z-f-dev, novembre 2026)

Revisione e `/controllo` del ramo prima del rilascio (28/11), corretti in più sessioni.

**Filtro e gruppi che dipendono dai totali delle cartelle o dalle date.** Cartella di prova di
`colonne-prova.py`; la mezzanotte si prova senza interfaccia con una copia strumentata che la sposta
a 5 secondi. Da provare a schermo:
- [ ] un filtro "Oggi" o i gruppi per Data modifica lasciati aperti a cavallo della mezzanotte:
      dopo la mezzanotte i file di ieri sono in "Ieri" senza toccare niente; lo stesso dopo una
      sospensione del PC a cavallo della mezzanotte;

**Colonne, menu delle colonne e tooltip.** Da provare:

Con la finestra ingrandita, l'imbuto di Data modifica e di Dimensione spariva portandoci sopra il
mouse: non è [z]f, è la barra dello strumento dello schermo in alto a destra, che copre la finestra
(i movimenti lì non arrivano). Con la finestra più in basso l'imbuto si prende e si clicca.

**Opzioni, trascinamento fermo, Shift del Cestino.** Da provare:

**Collegamenti di rete, dialoghi e "al posto di Explorer" nella build di prova.** Strumenti:
`build\collegamenti-prova.exe --crea` (collegamenti di rete a sola IDList scritti a mano),
`dialoghi-prova ritorno`. Da provare:
- [ ] lo stesso dopo aver chiuso la finestra di z-f.exe usata per ultima: salta la finestra di
      z-f.exe rimasta, se c'è, altrimenti z-f-dev;

## Gruppi (z-f-dev, novembre 2026)

Terza fase delle colonne. Cartella di prova di `prove\colonne-prova.py`; misure su WinSxS in
`ARCHITETTURA.md`. Restano:
- [ ] gruppi per Dimensione con "Dimensione delle cartelle" accesa, in una cartella con
      sottocartelle ancora da contare: le cartelle passano da "Cartelle" alla loro fascia mentre
      arrivano i totali (corretto: prima restavano in "Cartelle" fino a un'altra ricarica);
- [ ] rilascio di file trascinati da un'altra cartella sull'intestazione di un gruppo: vanno nella
      cartella aperta;
- [ ] anteprima di una cartella raggruppata: nell'anteprima niente gruppi;
- [ ] Dettagli con un gruppo chiuso e la barra di scorrimento trascinata fino in fondo: l'ultima
      intestazione si vede intera;
- [ ] clic su un'intestazione in una cartella che si ricarica di continuo (Download durante uno
      scaricamento, o un file scritto in un ciclo da uno script): il gruppo si chiude anche se tra
      pressione e rilascio arriva una ricarica (corretto: prima il clic si perdeva);
- [ ] il menu dei gruppi aperto col mouse da "Raggruppa per…" nel menu dell'intestazione (da
      tastiera provato).

## Filtro per colonna (z-f-dev, novembre 2026)

Seconda fase delle colonne. Cartella di prova: `python -I prove\colonne-prova.py <cartella>`
(estensioni, date in tutti i periodi, fasce di dimensione, attributi); misure in `ARCHITETTURA.md`.
Restano:
- [ ] Dimensione con "Dimensione delle cartelle" accesa in una cartella con sottocartelle ancora
      da contare: "Cartelle" nel menu, poi le cartelle entrano nella loro fascia mentre arrivano i
      totali, senza che la lista scorra;
- [ ] dentro uno zip, il filtro di Dimensione con l'opzione "Dimensione delle cartelle" spenta.

## Colonne a scelta ed estensioni nascoste (z-f-dev, novembre 2026)

Prima fase delle colonne. Restano:
- [ ] trascinare i bordi di Attributi e di Dimensione con Attributi visibile (lo spazio tra i due
  testi resta, Esc rimette la larghezza);
- [ ] riavvio: colonne scelte, larghezze ed estensioni rilette da `impostazioni.txt`.

## Correzioni della revisione prima della 1.0.0-beta.8 (z-f-dev, novembre 2026)

Revisione e controllo del ramo prima del rilascio (27/11). Da provare in z-f-dev, in una cartella
di prova con file finti:
- [ ] anteprima di una cartella con un filtro, F2 su una voce e un nome che il filtro non trova:
  tolto il filtro, a un cambiamento nella cartella il cursore non salta su quella voce;
- [ ] lista e anteprima in Icone alla stessa misura, una cartella di .pdf nell'anteprima, poi ↓ su
  un file: le icone .pdf della lista compaiono senza muovere il mouse;

## Punti minori del controllo della 1.0.0-beta.7 (z-f-dev, novembre 2026)

Correttezza, velocità, testi e pulizia attorno all'anteprima di una cartella (`docs/z-f/da-sistemare.md`,
27/11). Da provare in una cartella di prova con file finti:
- [ ] Tab con l'anteprima aperta ma senza spazio (finestra stretta, o bassa con l'anteprima in
  basso): "La finestra è troppo stretta/bassa per l'anteprima", non "chiusa"; Alt+P nella
  finestra bassa con l'anteprima in basso: "troppo bassa";
- [ ] testo negli appunti, Ctrl+V con la tastiera nell'anteprima: l'avviso è rosso;
- [ ] trascinamento della barra di scorrimento dell'anteprima mentre la cartella cambia voce (il
  cursore della lista si sposta da sé, per esempio per un'eliminazione da fuori): il mouse torna
  libero al rilascio;
- [ ] un file trascinato sopra l'anteprima di una cartella mentre l'anteprima sparisce: nessun
  bordo disegnato sopra la lista;
- [ ] lista e anteprima in Icone alla stessa misura, con file dello stesso tipo: passando
  l'anteprima a Dettagli le icone per tipo della lista arrivano tutte, senza scorrere.

## Pannello delle opzioni dalla revisione di design (z-f-dev, novembre 2026)

Fase 1 della revisione di design del 27/11, provata da Claude solo a 100%:

Fase 2 (testi), provata solo a 100%:

Fase 3 (finestra), provata solo a 100%:
- [ ] "Ctrl+D aggiunge" con i preferiti vuoti: si legge e non si sovrappone a Questo PC (non
      provato: si sarebbero dovuti togliere; con `prove\dev.bat` i dati sono quelli di z-f-dev);

## Correzioni del controllo prima della 1.0.0-beta.7 (z-f-dev, novembre 2026)

Otto correzioni dal `/controllo cambiati` prima del rilascio. Restano:
- [ ] **zip dentro uno zip** nell'anteprima: doppio clic su `interno.zip` mostrato dall'anteprima
  di `archivio.zip`: si estrae e si apre come dalla lista (prima: "Non è una cartella"). Non
  provato: aprirlo avvia il programma degli zip, che sul PC di Zyruel è [z]f;
- [ ] **trascinamento dall'anteprima** di una cartella che cambia (un download in corso): parte;
  prima si annullava a ogni rilettura;

## Correzioni della revisione del codice (z-f-dev, novembre 2026)

Sette correzioni dopo la revisione del ramo: atlante delle miniature, risincronizzazione delle due
liste in Icone, trascinamento dall'anteprima, rilettura dopo un'operazione, contatori col filtro,
avviso di Ctrl+V. Restano:
- [ ] trascinamento premuto nell'anteprima mentre arriva un'altra cartella (si sposta il cursore
  della lista con la tastiera e si preme subito su una voce della vecchia): non deve partire; non
  riprodotto (servono una cartella lenta e il tempo giusto);
- [ ] operazione in una cartella di rete mostrata dall'anteprima: si rilegge da sola (lì non c'è
  l'osservatore).

## Anteprima a destra o in basso (z-f-dev, novembre 2026)

Il pannello di anteprima ha un rettangolo suo (`prevX/Y/W/H`) e la barra di stato della lista
finisce a `footY`. Provato da Claude in z-f-dev, nella cartella di `prove\anteprima-prova.py`, a
175% e finestra piccola; poi il PC è stato preso da Zyruel e il resto è rimasto da fare.
- [ ] corretto ma non riprovato: il menu della vista della **lista** si apriva sotto il
  controllo, sopra l'anteprima (c'era posto); ora si apre sempre sopra;
- [ ] finestra bassa: l'anteprima sparisce (resta aperta) e torna allargandola; aprirla senza
  spazio: avviso "troppo bassa";
- [ ] Elenco nell'anteprima in basso con la barra di scorrimento orizzontale (il bordo non la
  prende);
- [ ] trascinamento di file da e verso l'anteprima in basso; rettangolo nella lista accanto al
  bordo; rinomina nell'anteprima in basso;

## Anteprima di una cartella come seconda lista (z-f-dev, novembre 2026)

La cartella nell'anteprima è una lista vera (`ListPane` scambiato con `App` nei `PaneScope`), con
la sua vista, selezione, menu, trascinamento, tastiera (Tab) e aggiornamento da sola. Cartella di
prova: `prove\anteprima-prova.py`.
- [ ] le correzioni del `/controllo` venute dopo, compilate ma non riprovate a schermo: atlante
  che non si rifà passando da un file a una cartella, rilettura con la selezione al posto della
  voce eliminata, osservatore che riparte, Ctrl+V e Backspace con la tastiera nell'anteprima, menu
  dopo una rilettura;
- [ ] con un testo o un'immagine nell'anteprima, il controllo della vista in fondo a destra resta
  inerte;
- [ ] tastiera nell'anteprima (provati Tab, frecce, Fine, Canc, F2, Ctrl+Shift+N, Esc): PagSu e
  PagGiù, Home, Ctrl+A, Invio, Ctrl+C/X/V, F5, Alt+Invio, tasto Menu; Alt+← e Ctrl+T restano della
  finestra;
- [ ] filtro dell'anteprima (provati clic nel campo, lettere, contatori, Backspace, Esc,
  azzeramento cambiando voce): la ×, il tooltip, il filtro che resta quando la cartella si
  rilegge, e con la finestra stretta il campo che si accorcia e sparisce;

## Versione nelle opzioni come collegamento (z-f-dev, novembre 2026)

Tolti data e compilatore dal piede delle opzioni; la versione apre la sua Release su GitHub;
l'anello del controllo resta almeno un giro. Resta:
- [ ] con una versione nuova pronta (`aggiornamenti-prova.py`), "Aggiorna a [z]f …" nel piede
      delle opzioni, in `C_TEXT`, si clicca per intero insieme alla freccia (niente collegamento).

## Banda in fondo all'anteprima (z-f-dev, novembre 2026)

La riga d'informazione dell'anteprima diventa una banda come la barra di stato: a destra il tipo
di contenuto, prima i dati. Senza il totale della cartella. Restano:
- [ ] una cartella con più di 5000 voci: i numeri col "+";
- [ ] "caricamento…" (cartella lenta, di rete): la banda c'è, vuota;
- [ ] un'unità di Questo PC e una cartella illeggibile: Informazioni, e Dettagli senza contatori;
- [ ] anteprima stretta: i dati di un'immagine finiscono in "…" prima della barretta;

## Anteprima a tutta altezza (z-f-dev, novembre 2026)

L'anteprima arriva in fondo alla finestra come la barra laterale; barra di stato e barra dei
tempi stanno sotto la lista, tra i due pannelli. Il filtro si accorcia se non ci sta. Restano:
- [ ] rotellina sulla parte bassa dell'anteprima, con un testo o una cartella lunghi: scorre;
- [ ] tooltip della barra dei tempi solo sopra la lista;
- [ ] finestra così stretta che il filtro sparisce (meno di `FILTER_MIN` altezze): scrivendo nella
      lista il filtro funziona lo stesso. Claude, 1/12: non raggiunta. Alla larghezza minima, con
      la barra laterale al massimo e il testo a +5 passi, il campo resta ("Filtra 4 elementi…"
      accorciato): forse il caso non capita più;

## ⚙ al posto del menu ≡, ▯ nella riga del percorso (z-f-dev, novembre 2026)

Il menu ≡ non c'è più: il pulsante in alto a sinistra è ⚙ e apre le opzioni. ▯ è sceso nella
riga del percorso, a sinistra di ←, gemello di ◨. "Nuova finestra" ha Ctrl+N ed è nel menu della
scheda; "Ripeti" è nel menu dello sfondo quando c'è. Restano:
- [ ] **versione nuova pronta** (`aggiornamenti-prova.py`): pallino su ⚙, tooltip con "Aggiorna a
      [z]f …"; l'avviso dice "… o subito dalle opzioni" (il piede delle opzioni è nella sezione
      "Versione nelle opzioni come collegamento").

## Zoom della lista e vista nella barra di stato (z-f-dev, novembre 2026)

Ctrl+rotellina passa per Dettagli (0%), Elenco (10%, nuovo) e Icone da 20 a 100%; il controllo
della vista è nella barra di stato, il pulsante ▦ della riga del percorso non c'è più. Cartella
di prova di `griglia-prova.py`. Da provare:
- [ ] Elenco: trascinare file da una colonna e su una cartella in un'altra colonna, con lo
      scorrimento vicino ai bordi sinistro e destro.
- [ ] Lo stesso ridimensionando la finestra (anche in altezza, che in Elenco cambia le voci per
      colonna) e trascinando il bordo della barra laterale, in Dettagli, Elenco e Icone.

## "Aggiungi percorso di rete…" in Questo PC (z-f-dev, novembre 2026)

La voce apre la procedura di Windows con il comando di Explorer (letto da `CommandStore`); alla
chiusura la barra laterale si rilegge. Resta a Zyruel:
- [ ] La voce nel **menu dello sfondo** di Questo PC (lista): stessa procedura.
- [ ] Con **"Apri il percorso di rete quando si sceglie il pulsante Fine"** spuntata (com'è di
      solito): il percorso si apre (in [z]f se è il file manager predefinito) e compare sotto
      Questo PC.

## Zip al posto di Explorer (z-f-dev, novembre 2026)

Il registro di Windows non lo tocca Claude: l'interruttore lo usa Zyruel.

- [ ] **Con l'integrazione attivata prima della 1.0.0-beta.6:** le opzioni dicono "Attivo senza
      gli zip: un clic li aggiunge"; un clic → "attivo", e l'avviso dice "cartelle, unità e zip".
      (Dubbio: se Zyruel ha già cliccato, sul suo PC il caso non c'è più.)
- [ ] Lo stesso con `build\z-f.exe` e le schede vere di Zyruel.

## Memoria delle cartelle enormi (z-f-dev, novembre 2026)

Memoria misurata su WinSxS con `prove\memoria.ps1` (126 → 98–101 MB di privata). La pulizia della
cache è stata provata solo con soglie abbassate apposta.

- [ ] **Colonna Dimensione in una cartella grande, nell'uso normale:** i totali compaiono come
      prima, dall'alto verso il basso, anche cambiando scheda a metà conto e tornando.
- [ ] **Pulizia della cache con le soglie vere:** dopo qualche cartella grande (WinSxS, System32,
      un `node_modules`) e più di un minuto, la colonna della cartella aperta resta piena.
      Ordinare per dimensione mette ancora in ordine le cartelle già contate.

## Destinazione dei collegamenti su un'unità di rete (z-f-dev, novembre 2026)

Un collegamento come lo scrive Windows per `V:\cartella\programma.exe` (LinkInfo con unità e
condivisione, senza percorso locale) dava `cartella\programma.exe`, ora il percorso intero.
Strumento: `build\collegamenti-prova.exe`, che confronta i collegamenti con Windows.

- [ ] `build\collegamenti-prova.exe` su quella cartella: nessun collegamento diverso da Windows.

## "Vai a" dal percorso (z-f-dev, novembre 2026)

Provato da Zyruel su un altro PC. Resta:

- [ ] Ctrl+V di un percorso copiato ci va con Invio; un percorso che non esiste: avviso come prima
  (non provato: avrebbe scritto negli appunti di Zyruel).

## Una finestra per ogni cartella aperta da fuori (z-f-dev, novembre 2026)

Senza schermo l'opzione si simula col messaggio `z-f.finestre-separate`. Restano:

- [ ] Interruttore acceso in una finestra aperta con "Nuova finestra": vale subito anche per la
  principale (aprire una cartella da fuori apre una finestra nuova).
- [ ] Chiusa la principale con le finestre separate ancora aperte, l'avvio successivo apre subito
  (non dopo 3 secondi) e diventa la principale.
- [ ] Con l'opzione spenta tutto come prima: una scheda nella finestra esistente.

## Correzioni del controllo prima della 1.0.0-beta.4 (z-f-dev, novembre 2026)

I punti del controllo delle modifiche di questa versione: spazio delle unità lente azzerato se la
lettura fallisce (`sidebar.cpp`), avviso quando Proprietà o "Apri con…" non trovano l'elemento
(`shell.cpp`), controllo della cartella dei dialoghi fuori dal turno e `FD_WAIT_MAX` dalla
richiesta (`filedlg.cpp`), niente errore degli appunti da un tentativo superato (`input.cpp`),
icona della griglia in una cartella che si chiama come uno zip e coda delle unità appena
connesse (`thumbs.cpp`), id stabile delle schede per lo zip nello zip (`zipout.cpp`, `app.h`),
coda a parte per le icone di rete e ottiche anche in elenco, barra laterale e menu (`icons.cpp`).

Da provare a mano (serve un'unità o una rete che sparisce):
- [ ] schede: doppio clic su uno zip dentro uno zip grande e, durante l'estrazione, chiusura di
      una scheda a sinistra: finita l'estrazione si entra lo stesso nello zip interno.

## Zip: zip nello zip e trascinamento misurato (z-f-dev, novembre 2026)

Correzione del controllo del codice (`zipout.cpp`, `drag.cpp`): uno zip dentro uno zip, finita
l'estrazione, si apriva sempre, anche se intanto l'utente era andato altrove; ora solo se è
l'ultima richiesta e la scheda e la cartella sono quelle di partenza (un file si apre sempre).
L'inizio del trascinamento da uno zip (oggetto dei file e immagine, sul thread UI) ora si misura
come quello di molte voci, con la stessa funzione (`dragObjectFor`).

Da provare a mano:
- [ ] doppio clic su due file di fila dentro uno zip: si aprono tutti e due (scelta voluta).

## Appunti: Copia percorso e Copia/Taglia nelle caselle su un thread (z-f-dev, novembre 2026)

Correzione del controllo del codice (`text.cpp`, `clipSetText`): il testo si scriveva negli
appunti sul thread dell'interfaccia, che poteva aspettare il programma che li possedeva (se
bloccato), e "Percorso copiato" compariva anche quando gli appunti erano occupati e non si era
copiato niente. Ora scrive un thread, che riprova per un secondo; l'avviso arriva con l'esito, e
un fallimento dice chi tiene gli appunti. Un Taglia non riuscito rimette il testo nella casella,
selezionato. Anche Ctrl+V riprova per un secondo se gli appunti sono occupati.

Strumento: `prove\appunti-prova.cpp`.

Da provare a mano:
- [ ] Copia percorso con migliaia di voci selezionate (il testo si prepara ancora sul thread
      dell'interfaccia: con 20.000 voci, quanto dura?).

## Dialoghi Apri/Salva: un salto alla volta (z-f-dev, novembre 2026)

Correzione del controllo del codice (`filedlg.cpp`): tornando a un dialogo due volte di fila con
cartelle diverse partivano due thread sullo stesso dialogo. Il secondo poteva leggere come nome
"vecchio" il percorso messo dal primo, e il suo "Salva" confermare il nome appena rimesso dal
primo: il dialogo Salva avrebbe salvato il file (Apri lo avrebbe aperto). Ora ogni dialogo ha un
thread solo: una cartella arrivata durante un salto aspetta, e vale l'ultima; se il salto in
corso non ha ancora toccato il campo del nome, lo si lascia e si va subito all'ultima. I tempi
del salto sono in `theme.h` (`FD_*`).

Strumento: `dialoghi-prova ritorno` (`prove\dialoghi-prova.cpp`): apre Salva, consegna una cartella
a z-f-dev, torna al dialogo, poi lo stesso con un'altra; scrive le cartelle in cui entra il dialogo
e ogni conferma del nome (bloccata). Con cartelle locali il guasto non si vede nemmeno nella build
di prima: con una cartella lenta (rete) la finestra in cui succede è più larga.

Da provare a mano:
- [ ] F12, "dialoghi: ultimo salto (thread)": circa 200–250 ms dopo un salto (a PC bloccato
      Claude non ha potuto leggerlo).

## Miniature: zip, percorsi e unità di rete (z-f-dev, novembre 2026)

Tre correzioni del controllo del codice (`thumbs.cpp`, `preview.cpp`, `icons.cpp`): le miniature
dentro uno zip si rifanno sempre dallo zip (`thRestart`), i percorsi di rete di Questo PC hanno
l'icona di cartella anche in griglia e nell'anteprima (`iconSource`, `iconDrive`), le icone delle
unità di rete e ottiche in Questo PC vanno sui thread della rete.

Restano a Zyruel (servono una rete vera):
- [ ] **Anteprima (Alt+P) su quel percorso di rete** in Questo PC: icona di cartella, le
      informazioni del percorso di rete, nessuna attesa.
- [ ] **Unità di rete scollegata (Z:)** in Questo PC in griglia: le altre unità hanno subito la
      loro icona; aprendo poi una cartella locale in griglia, le miniature non aspettano Z:.

## Aggiornamento automatico e riapertura delle schede (1.0.0-beta.3, novembre 2026)

Strumento: `prove\aggiornamenti-prova.py` (server locale al posto di GitHub), con una copia dell'exe
in una cartella di prova. Il registro scrive il motivo di ogni errore ("aggiornamento: <motivo>");
un controllo fallito si ripete da solo un'ora dopo.

Restano a Zyruel:
- [ ] **Schede riaperte all'avvio:** accendila, apri tre schede, chiudi [z]f e riaprilo (senza
      cartella, per esempio dal menu Start): tornano le tre schede, con quella attiva di prima.
      Poi riaprilo su una cartella (doppio clic sul desktop): le schede di prima più quella.
- [ ] **Avvio:** `prove\avvio.bat` (a PC libero) con l'opzione accesa: il contenuto deve comparire
      come con l'opzione spenta (64–80 ms).

## Percorsi di rete sotto Questo PC (z-f-dev, novembre 2026)

Provato da Claude con un percorso di rete verso un NAS lentissimo (50–60 s per rispondere).
Restano a Zyruel:

- [ ] **Un percorso di rete nuovo** creato con "Aggiungi un percorso di rete" mentre [z]f è
      aperto: compare tornando su [z]f.

## Barra laterale a tutta altezza, filtro nella barra di stato, barra dei tempi (0.28, novembre 2026)

Chiesto da Zyruel, con uno screenshot: la barra laterale arriva in fondo alla finestra, libera, e
si allarga trascinandone il bordo come l'anteprima; il filtro sta a sinistra nella barra di stato,
allineato alla lista (prima prova: era nell'ultima riga della barra laterale, Zyruel la vuole tutta
libera); i contatori di cartelle e file vanno a destra nella barra di stato; i tempi
misurati hanno una barra loro sopra la barra di stato, solo con l'opzione "Barra dei tempi"
(`barra_tempi`). I bordi di colonne, barra laterale e anteprima ora passano dallo stesso codice
(`colDragStart`/`colDragEnd` in `listmouse.cpp`, `panelEdgeAt` in `app.cpp`); quello vecchio
dell'anteprima è stato tolto. DESIGN, "Barra laterale", "Barra di stato", "Barra dei tempi".

**Da provare:**
- [ ] trascinare il bordo dell'anteprima: si comporta come prima (Esc torna a prima, doppio clic 360);
- [ ] barra laterale con molte voci: scorre fino in fondo alla finestra e l'ultima voce si raggiunge;
- [ ] un avviso lungo (per esempio un errore) con molti selezionati: finisce in "…" prima della selezione;
- [ ] con la barra dei tempi accesa, il pannello F12 sta sopra le due barre, non le copre;
- [ ] trascinare file sulla barra laterale in basso: il rilascio sui preferiti funziona fino all'ultima voce.

**Preferiti rientrati, riordinabili, cestino** (chiesto da Zyruel, stessa sera; `sidebar.cpp`,
`favMouseDown`/`favMouseMove`/`favMouseUp`, `favTrashAt`, `drawFavGap` in comune con il rilascio
da fuori). La conferma del cestino è sul posto e non un dialogo, per il principio 6.
**Da provare:**

## Unità sotto Questo PC nella barra laterale (0.28, novembre 2026)

Chiesto da Zyruel: niente più titolo "Unità"; "Questo PC" è un nodo dell'albero, come in
Explorer, con le unità rientrate sotto (`SIDE_INDENT`) e la freccia ˅/› a destra. La prova la fa
Zyruel.

- [ ] Questo PC chiuso o aperto si ricorda al riavvio;
- [ ] trascinare file su un'unità rientrata: l'indicatore è sulla riga giusta;
- [ ] barra laterale più alta della finestra: lo scorrimento arriva fino all'ultima unità.

## Zip come cartelle (0.26, novembre 2026)

Aprire uno zip apriva Esplora file. Ora uno zip
si apre dentro [z]f, con un lettore nostro (`zip.cpp`, `zipout.cpp`; README, "archivi zip come
cartelle"; DESIGN, sezione 7).

Strumento senza interfaccia: `prove\zip-prova.cpp`. Zip di prova: `prove\prova.zip`, o uno grande
fatto con `Compress-Archive`. Da provare a mano:
- [ ] dentro lo zip: ordinamento, filtro e nascosti attenuati;
- [ ] dentro lo zip: un'immagine nell'anteprima;
- [ ] dentro lo zip, doppio clic su un file: si apre col suo programma;
- [ ] Ctrl+C su file dello zip e Incolla in Esplora file;
- [ ] trascinamento verso Esplora file e verso un'altra scheda di [z]f (copia); rilasciare prima
  della fine di un'estrazione lunga (un file grande): niente trascinamento, niente rilascio sbagliato;
- [ ] dentro lo zip, Ctrl+V con dei file negli appunti (avviso "L'archivio zip è in sola
  lettura") e file trascinati dentro (cursore di divieto);

## Incolla da uno zip (0.26, novembre 2026)

Un file copiato con Explorer da dentro uno zip non si incollava in [z]f.
Negli appunti, in quel caso, non c'è `CF_HDROP` ma solo i formati della shell: "Shell IDList
Array", "FileGroupDescriptorW", "FileContents", "AsyncFlag". [z]f guardava solo `CF_HDROP`.
Lo stesso vale per telefoni e allegati.

Ora:
- "Incolla" (Ctrl+V, il nostro menu, il menu completo della shell) è attivo anche con "Shell IDList
  Array" o "FileGroupDescriptorW" (`clipHasFiles`, `shell.cpp`: `IsClipboardFormatAvailable`, non
  apre gli appunti);
- sul thread di Incolla (`runPaste`), se gli appunti non hanno percorsi, l'oggetto degli appunti va
  all'`IDropTarget` della cartella con l'effetto copia, o sposta dopo Taglia: lo stesso codice del
  rilascio, spostato in `shellDropInto` (`drag.cpp`). Con `CF_HDROP` non cambia niente
  (`IFileOperation`, annullabile). Gli elementi senza percorso non si annullano, come nel
  rilascio da uno zip. Dopo Taglia gli appunti restano.

**Strumento di controllo dello schermo:** ogni clic o tasto mandato da solo svuota gli appunti,
anche un semplice testo. Dentro un `computer_batch` non succede.

Da provare a mano:
- [ ] da uno zip, una cartella con dentro dei file, e più voci insieme;
- [ ] "Incolla" del tasto destro (nostro menu) e del menu completo della shell, anche "Incolla" su
      una cartella (finisce lì dentro: niente avviso, perché quanti elementi non si sa);
- [ ] Taglia dentro uno zip e Incolla in [z]f;
- [ ] trascinare da uno zip in [z]f funziona come prima (anche il rilascio passa da `SyncData`).

## Ultimi punti del controllo del codice (0.25, novembre 2026)

Shift+Canc e Proprietà di più voci sul thread del menu della shell, attivazione della finestra dopo
il primo frame, tasti ricavati dalla tabella delle scorciatoie. Come funzionano e le misure:
`docs/z-f/ARCHITETTURA.md` ("Menu e comandi della shell", "Avvio, finestra e rendering").

Attivazione dopo il primo frame, da provare a mano:

Comandi della shell e tasti, da provare a mano:
- [ ] Shift+Canc su pochi file in una cartella vera: conferma come prima, "Sì" li elimina e la
      lista si aggiorna;
- [ ] Proprietà di più voci da menu (tasto destro → Proprietà) e da Alt+Invio;
- [ ] i tasti presi dalla tabella delle scorciatoie (`kShortcuts`, Opzioni › Scorciatoie) uno per
      uno: Ctrl+P e Ctrl+G, Ctrl+L e F4 (Vai a col percorso), F5, Ctrl+D (aggiunge e toglie dai
      preferiti), Ctrl+Shift+2…6, Ctrl+Y e Ctrl+Shift+Z, Ctrl+C/X/V su file, Ctrl+Shift+C; e che
      Alt+F4 chiuda ancora la finestra (Alt+Spazio: provato il 2/12, sezione "Finestre nuove").

## Inizio di un trascinamento con molte voci (z-f-dev, novembre 2026)

Compilato con MSVC senza avvisi (`/W3` e `/W4`). L'oggetto della shell per la selezione costa
circa 25 µs a voce sul thread dell'interfaccia (20.300 voci: 550 ms prima che il trascinamento
parta). Da 500 voci (`kDragFastItems`, circa 12 ms con l'oggetto della shell) si trascina un
oggetto con i soli percorsi (`CF_HDROP`), lo stesso di Copia e Taglia (`hdropObject` in
`shell.cpp`). Senza immagine Windows disegnava un quadrato bianco: ora è l'icona grande del primo
elemento, per estensione dalla lista delle icone di sistema, con "Sposta in …" sotto. Sotto le 500
voci non cambia niente.

Da provare a mano:
- [ ] 400 file: tutto come prima (immagine della shell con le miniature).

## Chiusura del controllo del codice (z-f-dev, novembre 2026)

Le voci del controllo del codice di novembre, corrette una per una. Da provare a mano:
- [ ] Ctrl+V nella rinomina e in "Vai a" (il testo arriva e "Vai a" cerca);

## Velocità: misure e memoria delle miniature (z-f-dev, novembre 2026)

Quando nessuna scheda è più in griglia si libera anche la RAM delle miniature (fino a 96 MB), non
solo la VRAM; in F12 i tempi nuovi "miniature: creazione dell'atlante (UI)" e "primo caricamento di
WIC"; il primo `Present` sulla GPU ora si chiama "primo Present GPU". Non provati a schermo:
- [ ] **memoria:** in una cartella di foto, Icone grandi (Ctrl+Shift+6), scorri un po', poi
      Elenco (Ctrl+Shift+3): in Gestione attività la memoria di z-f-dev scende; tornando in griglia le
      miniature ricompaiono subito;
- [ ] **F12 in griglia:** le righe "creazione dell'atlante" e "primo caricamento di WIC" hanno
      valori sensati (se la prima immagine la apre la griglia).

## Il thread dell'interfaccia non tocca il disco (z-f-dev, novembre 2026)

Appunti, ingresso di un trascinamento, watcher, registro e cartella delle impostazioni passati su
un thread. Non provati a schermo:
- [ ] **"Annullamento anche dopo il riavvio" con un'operazione enorme** (Ctrl+A e sposta migliaia di file):
      F12 "annulla: registrazione" resta sotto pochi ms;

## Correzioni del controllo del codice (z-f-dev, novembre 2026)

Corretti ma non provati a schermo (servono cose che Claude non può fare, o file veri):
- [ ] **animazioni spente**: anche lo scorrimento con la rotellina salta subito, senza scivolare;
- [ ] **scheda lasciata a metà caricamento** (una cartella di rete lenta): tornandoci, la voce da
      selezionare (la cartella da cui si è saliti, `/select`) è selezionata;
- [ ] **doppio clic sul bordo della colonna Dimensione** con "Dimensione delle cartelle nella
      colonna": la colonna si allarga anche per i totali delle cartelle ("12,3 GB");
- [ ] **avvisi**: dopo "Percorso copiato" (azzurro), un errore di caricamento è rosso;
- [ ] **griglia con migliaia di foto** (oltre 96 MB di miniature): le celle visibili non restano
      vuote; un `.ico` senza miniatura mostra la sua icona;
- [ ] **"Vai a"** dopo aver cambiato cartella in una scheda: le sottocartelle della cartella di
      prima si aggiornano (prima restavano quelle di quando era aperta);
- [ ] **riaprire [z]f mentre si chiude** con un'operazione in corso: torna la stessa finestra.

## Dimensione delle cartelle e salto dei dialoghi (0.21)

Strumento per i dialoghi: `build\dialoghi-prova.exe` (`prove\dialoghi-prova.cpp`).

Restano a te (lo strumento di Claude non lascia cliccare nei dialoghi):
- [ ] con l'opzione dei dialoghi spenta non succede niente (con due finestre di [z]f: sezione
      "Correzioni della revisione prima della 1.0.0-beta.9");
- [ ] colonna Dimensione su un disco lento o una cartella enorme: il PC resta reattivo; dopo una
      copia dentro una sottocartella il suo totale si aggiorna (dubbio: forse solo dopo `DS_FRESH`,
      F5 ora riconta le sottocartelle: sezione "Sei piccole correzioni: avvisi, maiuscole, F5,
      profili").

## Primi commenti (0.20)

Per provare senza una rete: `\\localhost\D$` collegata su Z: con "Connetti". Attenzione: togliere
"Riconnetti all'accesso" nel dialogo cambia anche il predefinito di Windows (`net use` passa a
"non saranno memorizzate"); si rimette con `net use /persistent:yes`.

Restano a te:
- [ ] **Disconnetti con un file aperto** sull'unità (in Notepad): avviso "ci sono file aperti";
- [ ] Ctrl+clic e clic centrale su Questo PC nella barra laterale aprono una scheda;
- [ ] con l'opzione del menu completo della shell accesa (`menu_completo`), anche il tasto Menu
      della tastiera apre il menu della shell; l'opzione resta dopo il riavvio.

## Vista a griglia con miniature (0.19)

Cartella di prova: `python prove\griglia-prova.py <cartella>` (circa 3.000 file finti).

Restano a te:
- [ ] **Trascinamento dalla griglia**: da miniatura o nome di una voce selezionata partono i file;
      da una voce non selezionata il rettangolo. Rilascio su una cartella della griglia (bordo
      attorno alla voce). Claude non l'ha provato per non spostare file veri.
- [ ] **Clic, doppio clic, clic centrale e tasto destro** su una voce della griglia; menu da
      tastiera (tasto Menu) sotto la voce del cursore.

## Annulla e ripeti (0.19)

Restano a te:
- [ ] **Ctrl+Z durante una copia lunga:** "Operazione sui file in corso: si potrà annullare quando finisce".
- [ ] **Ctrl+Z mentre scrivi** (rinomina, percorso, "Vai a", ricerca delle opzioni): non tocca i file.

## Pannello di anteprima (z-f-dev)

Cartella di prova: `python prove\anteprima-prova.py <cartella>`.

Restano a te (Claude non può tenere un tasto premuto mentre trascina, né usare la rete):
- [ ] **Opzioni:** cambiare "Carattere dell'anteprima" (Consolas, Lucida Console, Courier New,
      Segoe UI) cambia subito il testo.

## "Vai a" (z-f-dev)

Provati solo senza schermo: `recenti.txt` e la ricerca su 20.000 nomi (0,3 ms a tasto). Tutto il
resto va visto:

- [ ] **Campo vuoto:** mostra le cartelle recenti (naviga un po' prima: alla prima apertura ci
      sono solo quelle visitate), non quella aperta. Il primo giorno, senza recenti: preferiti e unità.
- [ ] **Ricerca:** "dl" → Download; "doc" → Documenti; le lettere trovate sono in blu, nel nome o
      nel percorso; il percorso è in grigio accanto al nome. Una cartella usata spesso sale.
- [ ] **Sottocartelle:** trova le sottocartelle della cartella aperta, delle altre schede, dei
      preferiti e delle recenti più usate (queste arrivano dal thread un attimo dopo l'apertura:
      la voce attiva non deve saltare).
- [ ] **Percorso scritto:** `C:\` elenca le cartelle di C:; `C:\Us` filtra; Tab sulla voce scende
      (`C:\Users\`); Backspace risale. `%APPDATA%\` funziona. Un percorso che non esiste: Invio
      dà l'errore solito nella barra di stato. Unità di rete lenta: "caricamento…" e niente blocchi.
- [ ] **Tastiera:** ↑ ↓ PagSu PagGiù; Invio apre; Ctrl+Invio apre in una nuova scheda in
      background; Esc svuota, il secondo Esc chiude; Home/Fine/Ctrl+frecce/Ctrl+V nella casella.
- [ ] **Mouse:** la voce sotto il mouse diventa attiva; clic apre; clic centrale o Ctrl+clic in
      una nuova scheda; rotellina scorre; clic fuori chiude senza fare altro; un doppio clic su una
      voce non apre anche il file che nella lista sta sotto.
- [ ] **Tooltip** su una voce: percorso, quante volte è stata aperta e quando, "Tra i preferiti".
- [ ] **F12** con il pannello appena usato: righe "Vai a: apertura", "ricerca a ogni tasto" e
      "sottocartelle (sul thread)" con valori sensati (apertura e ricerca sotto 1 ms).
- [ ] **Log:** dopo le prove `build\z-f-log.txt` non ha voci "vai a: ricerca lenta".

## Rettangolo di selezione e colonne (z-f-dev)

Restano soprattutto le prove con un tasto premuto insieme al mouse, che lo strumento dello schermo
non fa:

- [ ] **Dove parte cosa:** dal nome di una voce non selezionata parte il
      rettangolo (provato da Claude); da icona e nome di una voce già selezionata il trascinamento
      dei file (provato da Claude: parte, e senza destinazione non fa niente). Per trascinare un
      file non selezionato prima lo si clicca. Prova anche un
      trascinamento vero verso un'altra cartella di prova.
- [ ] **Finestra stretta:** stringendo la finestra il nome resta leggibile e le colonne cedono
      nell'ordine di `kColYield` (Destinazione, Attributi, Data creazione, Tipo, Data modifica,
      Dimensione); riallargandola tornano le larghezze scelte.
- [ ] **Tasto destro e doppio clic** fuori dal nome si comportano come prima (menu, apre).

Per le prove di trascinamento conviene una cartella di prova con file finti, non file veri.

## Pannelli e scorciatoie

- [ ] Nel menu di una cartella selezionata, "Aggiungi ai preferiti" **non** mostra Ctrl+D e
      aggiunge quella cartella, non quella aperta.
- [ ] "Apri in nuova scheda" funziona dalla lista e dal menu di un preferito.

## Trascinamento

Restano da provare:

- [ ] **Tasto destro da un'altra app:** clic fuori dal menu o Esc lo chiudono e l'altra app non
      resta bloccata.
- [ ] **Selezione multipla:** selezionare più file, cliccarne uno e trascinare → si trascinano
      tutti; un clic senza trascinare lascia selezionato solo quello.
- [ ] **Scheda:** tenendo il file fermo su una scheda per mezzo secondo, si apre.
- [ ] **Scorrimento:** trascinando vicino al bordo alto o basso della lista, la lista scorre.
- [ ] **F12:** le righe "trascinamento: registrazione (OLE)", "rilascio e operazione (thread)"
      (ora dura tutta l'operazione, finestre di Windows comprese) e "chiamata più lenta (UI)"
      hanno valori sensati.
