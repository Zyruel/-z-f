# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

Due parti: **Da decidere** (la voce aspetta una scelta di Zyruel: "è voluto?", quale delle due
strade) e **Da correggere** (la strada è chiara, o l'ha già scelta Zyruel). La sessione che
aggiunge una voce da decidere la chiede a fine sessione con `/zw:decide`, se Zyruel c'è; decisa,
la voce passa in "Da correggere" con "deciso da Zyruel il …, motivo: …". Una voce si corregge
con `/zw:fix` (CLAUDE.md, "Il lavoro"). Il 2/12/2026 10 voci su
15 aspettavano una decisione e il file sembrava "sempre pieno".

## Da decidere

- [ ] **La misura delle icone della shell si arrotonda al più vicino, non con `px()`**
  (`iconSetScaled`, `core/icons.cpp`; controllo del prompt 084, il 10/12; il codice c'era già in
  [z]f). `lroundf(LIST_ICON * scala)` è un secondo arrotondamento fuori da `px()`, scritto solo nel
  commento di `theme.h`, non in DESIGN §3 tra le eccezioni (c'è solo `ROW_EXTRA`). Alle scale a
  passi del 25% dà gli stessi pixel; a una scala personalizzata no (110%: 18 invece di 17). Le
  strade: `px(ui::LIST_ICON)`, o l'eccezione scritta in DESIGN §3 e nella lista di `/controllo`.

## Da correggere

- [ ] **Il launcher, prima che esca** (`/controllo` del rilascio 1.0.0-beta.14; nella versione
  pubblicata l'opzione è nascosta, `kIconAutoShown`):
  - `iconStart` (`launcher.cpp`) conta i giri da 10 ms invece del tempo: con `Sleep(10)` a passi di
    15,6 ms aspetta circa 4,7 s invece di `ICON_WAIT_MS`; da fare come `forwardToRunning`
    (`GetTickCount64` e un passo in `theme.h`);
  - `menuWinRun` rifà `firstWait` (`core/avvio.cpp`) a mano, con `MENU_FAV_WAIT` uguale a
    `FIRST_WAIT`: usare `firstWait`;
  - i commenti di `launcherPostMsg` e `iconMenu` dicono che con una finestra che non risponde si
    ripiega sul processo di solo menu, ma `PostMessageW` riesce anche verso una finestra ferma: il
    menu compare in ritardo. Correggere i commenti, o `SendMessageTimeout`;
  - l'ombra del menu è quella di Windows (`CS_DROPSHADOW`), DESIGN §7 dice quella di `drawPanel`:
    allineare il DESIGN o il codice (dubbio);
  - `ICON_CALLBACK = WM_APP + 1` fuori da `messaggi.h`; il codice d'icona 4 usato come "è un file"
    in `launcherExec`; il ramo `LCH_FILE` di `launcherAct` che ripete `favOpenRun` (dubbi).
- [ ] **Piccole cose dal controllo del rilascio 1.0.0-beta.14** (c'erano già nella 1.0.0-beta.13,
  spostate nel motore o nell'app; dubbi):
  - numeri fuori da `theme.h`: l'attesa del vsync (100) e i passi dell'animazione (50, 16,7) in
    `core/loop.cpp`, il limite del `.sig` (4096) in `core/update.cpp`, il minimo del punto dello
    spinner (2 px) in `core/draw.cpp`, `n <= 8000` per l'anteprima in `app/z-f/settings.cpp`, la
    schermata e mezza del salto lungo in `core/table-rows.cpp`;
  - `terminalRun` (`shell.cpp`): `ShellExecuteW` di `wt.exe` senza `SEE_MASK_FLAG_NO_UI` (senza
    Windows Terminal può comparire l'errore di Windows), nessun avviso se fallisce anche cmd,
    `CoUninitialize` anche se `CoInitializeEx` è fallito;
  - `pvPump` (`preview.cpp`): se `workStart` non parte, l'anteprima resta su "caricamento…";
  - `watch.cpp` consegna `WM_APP_DIRMOVED` con `PostMessageW` e `free` a mano invece di `workPost`;
  - `confirmAt` del motore non lo usa nessuna app (`favTrashAt`, `profMenuMove` rifanno la zona);
  - `FileRows::less` (`columns.cpp`) legge `tg` di `COL_LINK` senza controllo se `sortReady` non
    è stata chiamata;
  - `lnk.cpp` rifà `expandEnvVars` (che però è in `app.cpp`, incluso dopo: serve spostarla);
  - `iconFor` (`icons.cpp`) costruisce una stringa per voce a ogni frame: misurare in F12 con una
    cartella di `.exe` e `.lnk`;
  - `core/gfx.cpp`: il blob `err` di `D3DCompile` non si rilascia (lo può dare anche con i soli
    avvisi): una perdita una volta per processo, solo dove lo shader si compila all'avvio.
- [ ] **Le chiavi della barra laterale lette e scritte in due posti** (`/controllo` del prompt
  094, probabile): `barra_laterale` e `barra_laterale_larghezza`, con i loro limiti, le scrive e le
  legge il motore (`settingsText`, `settingsApply` in `core/settings.cpp`) e di nuovo [z]f per
  profili, `schede.txt` e riavvio (`winPrevText`, `winPrevKey` in `app/z-f/settings.cpp`). Da fare,
  su `dev-core`: due funzioni del motore (il testo delle due righe, una chiave letta) usate dai due.
  Nello stesso passo, se serve: `SidebarRow::rightText` è una `std::wstring` costruita per ogni
  unità a ogni frame (dubbio: il frame misurato è uguale a prima).

- [ ] **Lo scorrimento della barra laterale non torna nei limiti quando il contenuto si accorcia**
  (`/controllo` del prompt 094, dubbio; c'era già prima): `sidebarScrollClamp` si chiama solo
  chiudendo una sezione (`sideToggleSection`). Con la barra scorsa in fondo, togliere un preferito o
  ingrandire la finestra lascia un vuoto in fondo finché non si gira la rotellina. Da fare:
  `sidebarScrollClamp(sideContentH())` dopo il layout.

- [ ] **Un crash alla chiusura del processo principale** (trovato provando il prompt 094; c'era già
  prima). z-f-dev avviato senza argomenti, con `schede.txt` di prova, e chiuso per PID (`taskkill`
  senza `/F`) scrive `z-f-crash.txt`: eccezione 0xC0000005 a `+ 0x1EA4E` dell'exe, dopo "chiusura:
  file salvati" nel registro. Due volte su tre il 12/12: con la build di `dev-zf` prima del 094
  (commit `9c31301`) e con quella del 094, allo stesso indirizzo. Le finestre aperte con
  `--new-window` (processi non principali) si sono chiuse senza errori in 12 prove. La mappa della
  build (`LINK=/MAP`) mette l'indirizzo in `std::unordered_map<uint64_t, DirSize>::try_emplace`
  (+0x9e), la cache di `dirsize.cpp`: Deduzione, un thread delle dimensioni che scrive nella cache
  mentre l'uscita del processo la distrugge. Da fare: `/zw:fix`, con `uscita-prova.cpp` per le pile.

- [ ] **Il cursore della barra di scorrimento trascinato non è un gesto in corso** (`input.cpp`,
  controllo del prompt 088). Col cursore preso, tasti, scorciatoie e rotellina agiscono ancora
  (con un gesto in corso agisce solo Esc: la voce "Un gesto in corso inibisce tutto…" qui sotto, e
  `/controllo`, Interazione); il tasto destro su una voce, mosso, trascina i file. Dal 088 Esc torna allo scorrimento di prima
  della pressione: se intanto Backspace, Alt+← o il tasto laterale hanno cambiato cartella,
  Ctrl+Tab la scheda o Ctrl+rotellina la vista (anche dell'anteprima, `previewZoom`), la lista
  nuova salta a quello scorrimento; il tasto destro apre il menu sotto il trascinamento. La strada:
  trattarlo come la scheda in mano (`A.tdrag.busy()` in `onKey`, `onChar`, rotellina, tasti del
  mouse, `WM_CONTEXTMENU`), con `listsBusy`.

- [ ] **La fine dell'intestazione di un gruppo in Elenco ricopia i margini del nome** (trovato da
  `/controllo` nel prompt 080, dubbio): `tableGroupHeadsDraw` (`core/table-rows.cpp`) toglie
  `GAP_XS + GAP_S` come fa `listParts` (`app.cpp`) per il nome in una colonna. C'era già, tutto in
  [z]f; ora il conto è in due posti tra motore e app, e se `listParts` cambia l'intestazione non lo
  segue. Da fare: la rientranza della fine del nome in un campo di `TableLines`, messa da
  `layoutItems`.

- [ ] **Dopo un clic il tooltip non torna finché il mouse non esce dalla voce** (deciso da Zyruel il
  10/12, come i tooltip di Windows; motivo non detto; scartato: lasciarlo ricomparire e scriverlo in
  DESIGN). Visto da Claude il 10/12 nelle prove del prompt 068 (z-f-dev a 100%, uguale nella build
  di prima): il clic chiude il tooltip (`tipHide` in `WM_LBUTTONDOWN`), ma a 100 ms è già di nuovo
  lì. Deduzione: un movimento sullo stesso punto dopo il clic lo riarma con `TIP_DELAY_NEAR`
  (`tipMouseMove`, `tooltip.cpp`). Da fare: ricordare l'elemento cliccato e non riarmare finché il
  mouse non passa a un altro; poi DESIGN core, "Tooltip".

- [ ] **Il nome di [z]f scritto nel codice di `core/base.h`** (trovato da `/controllo` nel prompt
  066): il messaggio di `winStateMissing`, solo nella build di prova, dice "[z]f si chiude" e ha
  il titolo "[z]f, build di prova". Una build di prova di [z]t direbbe [z]f. Da fare: il nome
  dell'app da `id.h`, come `ZF_LOG_NAME` (un `ZF_NAME`, che il piano del motore prevede per
  `update.cpp` nel prompt 081). Il 066 non cambiava codice oltre gli `#include`. Lo stesso, dal
  `/controllo tutto` del 068: `core/gfx.cpp` passa "z-f" come nome della sorgente a `D3DCompile`, e
  `core/gfx.cpp` e `core/text.cpp` hanno ancora l'intestazione "[z]f — …" (con il prompt 078).
- [ ] **`prove\finestre.ps1` non vede il menu del launcher né il DPI** (prompt 067): la finestra
  `z-f-dev-menu` risulta "(senza finestra)", e per sapere la scala di ogni finestra è servito uno
  script scritto sul momento (`EnumWindows` con thread, classe, `GetDpiForWindow` e rettangolo, il
  processo reso DPI-aware). Da fare: in `finestre.ps1` le finestre senza titolo e la colonna DPI.
- [ ] **Riquadro stretto in Dettagli: le colonne che non ci stanno si nascondono da sole** (deciso
  da Zyruel il 10/12, motivo: il nome è la cosa che serve di più e deve restare leggibile, e i
  riquadri stretti devono restare possibili; motivo proposto da Claude, scelto da Zyruel; visto da
  Claude l'8/12 nelle prove del prompt 041, z-f-dev a 100%, due riquadri affiancati con la finestra
  alla misura minima, ognuno largo circa 340 px, tutte le colonne visibili). Le voci mostrano
  l'icona e "…" al posto del nome, e nell'intestazione "Nome" non si vede: le altre colonne, ognuna
  al minimo `COL_MIN`, non lasciano a Nome i suoi `COL_NAME_MIN` (DESIGN §7, "Lista"). Da fare
  (`columns.cpp`): una colonna che non ci sta nemmeno al minimo si nasconde, nell'ordine in cui
  oggi le colonne cedono (Destinazione, Attributi, Data creazione, Tipo, Data modifica,
  Dimensione), e torna quando lo spazio c'è; vale anche per un riquadro solo alla finestra minima
  (Deduzione: lì la lista è larga circa 210 px). Poi DESIGN §7, "Lista". `PANE_MIN_W` resta 340.
- [ ] **Riquadri: quali clic attivano il riquadro** (deciso da Zyruel il 10/12; dal controllo del
  prompt 041, 8/12). DESIGN §7 dice "si attiva con un clic in qualunque punto". Da fare:
  - un clic su ⚙ o sul pulsante dei profili non attiva nessun riquadro e non rilegge niente (oggi
    attiva quello in alto a sinistra e ne rilegge la cartella). Motivo: sono pulsanti della finestra,
    non di un riquadro, e una rilettura inutile è lavoro sprecato (proposto da Claude, scelto da
    Zyruel);
  - un clic sullo spazio vuoto della fila di schede in alto di un riquadro non attivo lo attiva e
    trascina la finestra (oggi trascina, `HTCAPTION`, senza attivarlo). Motivo: DESIGN dice già "in
    qualunque punto", niente eccezioni da ricordare (proposto da Claude, scelto da Zyruel);
  - i tasti laterali del mouse sopra la barra del titolo (`WM_APPCOMMAND`) navigano il riquadro
    sotto il mouse, come sulla lista (`WM_XBUTTONDOWN`); oggi navigano quello attivo. Motivo: stesso
    tasto, stesso effetto (proposto da Claude, scelto da Zyruel);
  - tasto destro e clic centrale sulla presa del bordo tra due riquadri (cursore ↔) non fanno
    niente: oggi attivano il riquadro da quel lato e aprono il menu della lista o una scheda nuova.
    Non chiesto: DESIGN §7 ("Bordi") dice già che col tasto destro su un bordo non succede niente;
    il clic centrale fa lo stesso (scelta di Claude).
- [ ] **Riquadri: ogni riquadro con i suoi timer dell'anteprima e i suoi caratteri del Markdown**
  (deciso da Zyruel il 10/12, motivo: un riquadro non deve mai disturbare quello attivo, anche poco;
  motivo proposto da Claude, scelto da Zyruel; Claude consigliava di lasciarli con un commento; dal
  ricontrollo del prompt 041, 8/12, effetto piccolo, non visto a schermo). Oggi i timer 11 e 12
  dell'anteprima sono uno per la finestra: la richiesta di un riquadro non attivo rimanda il
  "caricamento…" di quello attivo, e viceversa. I caratteri del Markdown sono della finestra
  (`styleReset` in `pvSetResult`): un riquadro non attivo che mostra un file non Markdown fa rifare
  l'impaginazione a quello attivo.
- [ ] **Riquadri: `panesMinSize` e l'avviso di F6** (dal ricontrollo del prompt 041, 8/12; non
  chiesto, lo dicono le regole). `panesMinSize` usa la barra laterale com'è: stringendo la finestra
  si ferma prima che la barra ceda fino a `SIDE_MIN`, mentre DESIGN §7 vuole la somma dei minimi.
  L'avviso di F6 con un riquadro solo scrive i tasti a mano invece di prenderli da `kShortcuts`
  (CLAUDE.md, "Scorciatoie").
- [ ] **Riquadri: zip e Questo PC non si rileggono a ogni attivazione** (deciso da Zyruel il 10/12,
  motivo: si aggiornano già per altre vie, l'arrivo di un'unità e F5, e rileggerli a ogni clic è
  lavoro sprecato; motivo proposto da Claude, scelto da Zyruel; dal controllo delle correzioni del
  prompt 042, 8/12). Dentro uno zip e in Questo PC non c'è un osservatore (`startWatch` esce
  subito), quindi `A.watching` resta falso e `watchRetry` li tratta come osservatori persi: ogni
  clic o F6 che attiva il riquadro rilegge l'archivio o le unità, su un thread; anche all'arrivo di
  un'unità, per uno zip su quella lettera. Da fare: `watchRetry` salta gli zip e Questo PC. Nello
  stesso codice, un caso dubbio: `panesDriveArrived` non fa niente se `WM_DEVICECHANGE` arriva
  dentro un `PaneOn` (`g_paneOther`); nessun caso concreto trovato. Da rimandare all'uscita dal
  `PaneOn` (scelta di Claude, più sicura di un commento).

- [ ] **I principi in un posto solo: `docs/core/DESIGN.md` §1** (deciso da Zyruel il 10/12, motivo:
  una cosa in un posto, perché due testi quasi uguali prima o poi divergono e DESIGN è già il più
  completo ed è della suite; motivo proposto da Claude, scelto da Zyruel). Oggi i principi di
  `CLAUDE.md` (parte della suite) e DESIGN §1 dicono quasi le stesse cose con parole diverse (il
  prompt 064 li ha spostati senza riscriverli). Da fare: DESIGN §1 tiene il testo completo, con
  quello che c'è solo in `CLAUDE.md` (frame sotto 1 ms, `PostMessage` con il contatore di
  generazione); `CLAUDE.md` tiene i nomi dei principi, il rimando a DESIGN §1 e le regole del codice.
- [ ] **Un thread che non parte: un avviso comune** (deciso da Zyruel il 10/12, motivo: un'azione
  non deve sparire senza dire niente, anche nel caso estremo, e costa poche righe in un posto solo;
  motivo proposto da Claude, scelto da Zyruel; dal `/controllo tutto` del 062, succede solo con
  handle o memoria esauriti). Se `workStart` torna falso, il clic su "›", "Cartella delle
  impostazioni", Connetti/Ricollega, la rinomina, un rilascio, l'anteprima e il controllo degli
  aggiornamenti non fanno niente e non dicono niente; `favOpenStart`, `procStart` e `gotoRunLaunch`
  invece avvisano. Le code del processo non lo gestiscono: `iconThreadStart` ricrea l'evento a
  ogni richiesta, `pvBigIcon` aspetta `IS.shellReady` per sempre. Elenco dei punti in
  `build\controllo-codice-062.md` (Correttezza). Da fare: un avviso d'errore comune quando `workStart`
  non parte, più `SetEvent(IS.shellReady)` se
  il thread delle icone non parte.
- [ ] **`schede.txt` tenuto da un altro programma oltre i 100 ms all'avvio: non sovrascriverlo**
  (deciso da Zyruel il 10/12, motivo: la sessione salvata è un dato dell'utente e un blocco
  momentaneo non deve cancellarla, per quanto raro; motivo proposto da Claude, scelto da Zyruel;
  visto da Claude il 9/12 con `finestre-prova.py bloccato`, blocco di 1,5 s). La lettura
  all'avvio (`sideFastRun`) riprova `SAVE_TRIES` volte a `SAVE_RETRY` (5 × 20 ms); poi tratta il
  file come mancante: il crash di prima non si riconosce, le schede non si riaprono e la sessione
  viene sovrascritta alla prima scrittura. Con un blocco di 70 ms (un antivirus) tutto torna. Da
  fare: dopo i tentativi non si riscrive `schede.txt` finché non si è riuscito a leggerlo
  (rilettura più tardi, con un avviso).
- [ ] **Riquadri: l'esito di un lavoro va nel riquadro che l'ha chiesto** (deciso da Zyruel il 10/12,
  motivo: l'avviso ha senso accanto alla cartella a cui si riferisce, e DESIGN l'aveva già deciso;
  motivo proposto da Claude, scelto da Zyruel; dal controllo delle correzioni del prompt 042, 8/12,
  non visto a schermo). Gli avvisi dati dentro il `PaneOn` di un riquadro (osservatore, lettura)
  vanno nella sua barra, ma gli esiti dei lavori (`onFileJob`, `onFsDone`, annulla, `onZipJob`)
  arrivano nel riquadro attivo nel momento in cui finiscono: Incolla nel riquadro A, clic su B
  prima della fine, e "N elementi copiati in …" compare in B. "Estrazione dall'archivio…" si
  rinnova (`zipOnTimer`) nel riquadro attivo di quel momento: dopo F6 per circa 1 s si vede in
  tutti e due. DESIGN §7, "Avvisi dei riquadri", dice "nel riquadro da cui viene" e resta così. Da
  fare: i lavori portano l'id del riquadro che li ha chiesti (`paneActiveId` alla partenza, vicino
  a `hereNow`) e l'esito va lì in un `PaneOn`.

- [ ] **Le cartelle recenti di "Vai a" sono del processo, senza lock** (`goto.cpp`, `RC`; trovato
  da `/controllo tutto` nel prompt 062, verificato sul codice il 10/12). Ogni finestra nuova
  rilegge `recenti.txt` (`sideFastRun` → `recentLoaded`) e somma di nuovo le visite di tutte le
  voci già in memoria: "Aperta N volte" e la classifica raddoppiano a ogni finestra. Con due
  finestre, `recentVisit` in una e `gotoBuild` nell'altra lavorano sullo stesso vettore da thread
  diversi (crash possibile). Con "Vai a" aperto, `recentForget`/`recentTrim` spostano gli indici
  di `GoItem::recent`. Strada: un lock come `g_session`, il file unito una volta sola nel
  processo, il percorso al posto dell'indice.
- [ ] **Un gesto in corso inibisce tutto solo con la scheda in mano** (regola decisa da Zyruel il
  9/12; `/controllo tutto` del 062, verificato in `onKey` il 10/12). Gli ingressi guardano solo
  `A.tdrag.busy()` (10 punti in `input.cpp`, più `listmouse.cpp`): durante un rettangolo di
  selezione, il trascinamento di un bordo tra riquadri o di una colonna, o di un preferito, Ctrl+W
  chiude la scheda, Ctrl+P apre "Vai a", il clic centrale chiude una scheda, il tasto destro apre il
  menu, i tasti laterali cambiano cartella. Rotellina e Ctrl+rotellina durante il rettangolo
  (`mqAxisLost`, `mqTick` in `listmouse.cpp`) restano: eccezione decisa da Zyruel il 10/12 e
  scritta in DESIGN §7 ("Rettangolo"), motivo: servono ad allungare il rettangolo oltre la parte
  visibile, e scritte in DESIGN non sembrano un errore (proposto da Claude, scelto da Zyruel). Con
  la scheda in mano passano Alt+F4 e Alt+Spazio (`WM_SYSKEYDOWN`, probabile). Strada: una funzione
  sola per "un gesto in corso" (scheda, rettangolo, colonna, bordo, preferito) al posto di
  `A.tdrag.busy()`, che lascia passare rotellina e Ctrl+rotellina solo per il rettangolo, e
  `WM_SYSKEYDOWN`/`WM_SYSCHAR` fermati durante il gesto. Anche l'estrazione da uno zip col tasto
  premuto (`DD.zipWait`, `zipout.cpp`) è un gesto (`/controllo tutto` del 068): oggi Esc toglie
  filtro o selezione e il trascinamento parte lo stesso; Esc deve chiamare `zipDragCancel()`.
- [ ] **Una scheda che si attiva da fuori scarta la rinomina in corso** (`tabs.cpp:75`,
  `tabActivate` fa `A.renaming = false`; `/controllo tutto` del 068, probabile, non visto a
  schermo): una cartella mandata a [z]f (`onCopyData` → scheda nuova) o un profilo applicato da
  un'altra finestra durante una rinomina perdono il nome scritto. Strada: `renameCommitAll()`,
  come `paneActivate`.
- [ ] **Il menu di "›" può sostituire un altro menu** (`crumbs.cpp`, `onCrumbResult`; `/controllo
  tutto` del 068, probabile): se le sottocartelle arrivano prima del "caricamento…" e intanto si è
  aperto il menu contestuale (tasto destro su un file), il menu di "›" lo sostituisce. Strada:
  annullare `CB.pendingSeg` quando si apre un altro menu o pannello.
- [ ] **Tre contorni di 2 px dal 200%: tornano a 1 px** (deciso da Zyruel il 10/12, `/controllo
  tutto` del 068; motivo non detto, l'opzione diceva "1 px come le altre", DESIGN §3 "Linee e
  bordi: 1 px, anche ad alta risoluzione"). Oggi sono `max(1, floor(scala))`: il contorno
  dell'interruttore spento (`options.cpp:701`), il bordo del trascinamento dei file
  (`drag.cpp:903`) e il contorno del cursore della lista (`render.cpp:289`). Scartato: scrivere
  l'eccezione in DESIGN.
- [ ] **La data dell'ultimo controllo degli aggiornamenti sempre in `gg/mm/aaaa hh:mm`** (deciso da
  Zyruel il 10/12, `/controllo tutto` del 068; motivo non detto, l'opzione diceva "una regola sola").
  Oggi `updLastText` (`update.cpp:668-670`) scrive "oggi alle 9:30", "ieri alle 9:30", "il 5/3 alle
  9:30". Scartato (consigliato da Claude): "oggi alle"/"ieri alle" ammessi in DESIGN §9, il resto
  con la data intera.
- [ ] **Coerenza e pulizia dal `/controllo tutto` del 068** (10/12, verificati sul codice; elenco
  con le righe in `build\controllo-codice.md`):
  - tempi scritti come numeri invece che in `theme.h`: 100 ms del vsync (`core/loop.cpp`, due volte),
    100 ms delle prime letture (`main.cpp:557`, uguale a `MENU_FAV_WAIT`), 50 e 16,7 di `dt`
    (`core/loop.cpp:81`), `Sleep(16)` (`core/hybrid.cpp:66`), passo di 10 ms (`launcher.cpp:383`),
    `STALE_MS`/`ASK_AGAIN_MS` (`goto.cpp`), `kThUploadMs` (`thumbs.cpp`); numeri visivi: `w * 0.6f`
    (`options.cpp:621`), minimo 2 px dello spinner (`core/draw.cpp`), tolleranza 2 px
    (`preview.cpp:2240`), `drawField` con `scale` invece di `px()` (`core/text.cpp`);
  - testi: "Si apre in 200–400 ms" (`options.cpp:767`, DESIGN dice 200–450); "Impossibile leggere
    l'archivio … (codice N)" senza il perché (`zipout.cpp:93`); "errore di rete 12029" senza il
    codice tra parentesi (`update.cpp:226`);
  - misura mancante: rinomina, nuova cartella e nuovo file (`fsRun`, né F12 né `hitchLog`);
  - doppioni: `leafName` (`zipout.cpp`) = `leafOf`; `errWhy`/`errText`; `parentPath`/`parentOf`;
    cinque chiavi di percorso (`lkKey`, `viewKey`, `dsKey`, `pathKey`, `dirKey`); dwmapi caricata in
    tre posti; `A.menu.open = false` invece di `menuClose()` (`tabs.cpp:76`, `crumbs.cpp:288`);
  - scorciatoie: F12, Ctrl+Tab, Ctrl+Maiusc+Tab, Ctrl +/−/0 a mano in `onKey` invece che con `K(…)`;
  - commenti: `drag.cpp:6-10` (al rilascio non passa più dalla shell), `preview.cpp:2516` (storia),
    `watch.cpp:4` ("50 ms" invece di `WATCH_BATCH`); `docs/z-f/DESIGN.md:449` (data e autore della
    scelta, da portare in `locale/scelte-design.md`);
  - dubbi: `render()` chiamato direttamente aspetta il vsync fino a 100 ms sul thread UI
    (ridimensionamento); `CreateProcess` sul thread dell'icona; lavoro rifatto a ogni frame in
    `drawTooltip`, `drawOptions`, `drawCrumbs`; `shortcutFor` al posto di `shortcutsOf` in sei
    tooltip; `MenuItem::icon` 3 e 4 senza nome; lock tenuto in `dsEachDir`.
- [ ] **Il controllo degli aggiornamenti col server di prova a volte finisce con "errore di rete
  12030"** (visto da Claude il 10/12 nelle prove del prompt 070, z-f-dev MSVC, con
  `prove\aggiornamenti-casi.py … --giri=20`): 4 su 20 con una pagina sola, 2 su 20 con il codice di
  prima del 070, circa 5 su 45 a due pagine. C'era già prima, le pagine non c'entrano. Il server
  accetta la connessione, risponde, e dopo non riceve niente; nel registro manca "pagine chieste",
  quindi fallisce la lettura della prima pagina. Esclusa la finestra della prova prima ancora in
  chiusura (lo script la aspetta). Con GitHub non visto (2 controlli): forse è il server di prova
  (la chiusura con `shutdown`, già sospettata per il 12030 nel suo commento). L'esito è un errore
  senza avviso, e il controllo si rifà all'ora dopo. Da capire con un client WinHTTP a parte contro
  il server di prova, poi correggere il server o `httpGet`.
- [ ] **`finestre-prova.py`: tasti e catture senza la finestra davanti** (chiusura del prompt 068):
  nel 068 una finestra di Windows davanti a tutto impediva le prove con la tastiera, e le prove del
  menu, dei profili, degli avvisi e del launcher sono state fatte con uno script scritto lì
  (`PostMessage` di tasti e clic, catture con `PrintWindow`, confronto dei pixel tra due build).
  Il metodo è in `/prova` ("Senza la finestra davanti"); da portare in `finestre-prova.py` come
  comandi `tasto`, `clic`, `cattura` e `confronta`.
- [ ] **`finestre-prova.py cornice`: la cornice provata senza il mouse vero, con due build**
  (chiusura del prompt 078): nel 078 l'ha fatta uno script scritto lì, fuori dal repository.
  - `WM_NCHITTEST` su una griglia di punti, dal bordo superiore alla riga del percorso, ogni 12 px
    in orizzontale e 3 in verticale, con la finestra a 1200 × 800: l'esito di ogni punto
    (`HTCLIENT`, `HTCAPTION`, `HTMAXBUTTON`…);
  - poi □, □, – e × mandati come `WM_NCLBUTTONDOWN`/`UP` (`HTMAXBUTTON`, `HTMINBUTTON`,
    `HTCLOSE`), con `IsZoomed`/`IsIconic` dopo ognuno e il processo finito dopo ×;
  - con `--exe` della build di prima, le due griglie confrontate riga per riga.

  Serve quando si tocca `core/chrome.cpp`, `appTitleHit` o la barra del titolo. Non prova lo snap
  layout, il menu di sistema e gli hover: quelli vogliono il mouse vero.
- [ ] **`finestre-prova.py`: un comando per i numeri di F12 su una cartella, con due build** (la
  misura "lettura di una cartella grande" dei piani, come WinSxS): nel prompt 061 l'ha fatta uno
  script scritto lì (`avvia`, `posa`, attesa, F12, `png`, per ogni exe), e i numeri si leggono
  dall'immagine. Meglio se il comando li stampa: F12 li ha già, basterebbe scriverli nel registro.
  Rifatto a mano nel 062 (WinSxS, Dimensione, miniature: 16 aperture lette dall'immagine). F12 si
  può aprire con `PostMessage(WM_KEYDOWN, VK_F12)` alla finestra di prova, anche senza il primo
  piano e senza tastiera vera: va bene anche quando c'è una finestra di Windows davanti.
- [ ] **Chiusa l'ultima finestra, il processo non finisce entro 5 s** (visto da Claude il 10/12 nelle
  misure del prompt 061, `finestre-prova.py giri 10`, z-f-dev con `--new-window`: "processo finito
  NO" con la build di prima del 061 e con quella nuova; la prima va chiusa per PID, la nuova finisce
  da sola più tardi). Da capire cosa lo tiene vivo con
  `prove\uscita-prova.cpp` (pile dei thread dopo la chiusura), poi correggere.
- [ ] **L'icona resta viva dopo i tentativi** (deciso da Zyruel il 10/12, prompt 057; motivo: deve
  comparire comunque, anche con un Explorer lento, senza aspettare il prossimo accesso). Oggi, se
  all'accesso l'area di notifica non è pronta, l'icona riprova ogni `ICON_RETRY_MS` al massimo
  `ICON_RETRY_MAX` volte e poi il processo esce (`iconAddRetry`, `launcher.cpp`). Da fare: finiti i
  tentativi a tempo il processo resta acceso e aspetta solo `TaskbarCreated` (nessuna CPU, circa
  1,7 MB); poi DESIGN §7 ("Launcher", la riga che dice "poi il processo esce"), ARCHITETTURA (il
  nuovo tentativo) e la prova di "uscita e rientro da Windows" in `prove/solo-zyruel.md`. Con
  `/zw:fix`, in una sessione sua (CLAUDE.md, "Il lavoro").
- [ ] **Uno script per provare il menu del launcher** (proposta della chiusura del 055): in quella
  sessione sono serviti due script a mano (posizione della finestra, clic) e molti `SendKeys`; se
  i prompt 056–057 li riusano, un `prove\menu-prova.py` accanto a `finestre-prova.py`. (Il 056 ha
  aggiunto `prove\icona-prova.py` per i messaggi dell'icona; la posizione della finestra del menu e i
  clic sulle voci restano a mano.)

- [ ] **GPU e WARP, dalla revisione del rilascio 1.0.0-beta.13** (rimandati da Zyruel il 9/12: casi
  rari dopo una GPU persa):
  - `gpuRecovered` (`core/hybrid.cpp`) scarta il device nuovo mentre il WARP della finestra si costruisce
    su un thread (`A.warpPending`): con due reimpostazioni di fila la finestra resta sul WARP e
    torna alla GPU solo dopo `GPU_REGAIN` (~5 s). Tenere il device più nuovo e provarlo in
    `onOwnWarp` prima di adottare il WARP;
  - una seconda finestra a cui il device del processo rifiuta la swapchain (`main.cpp`, `winRun`)
    crea il suo WARP con `gdevCreate(true)` sul suo thread UI: passare anch'essa da
    `ownWarpRun`/`WM_APP_WARP`, o scrivere perché all'avvio va bene;
  - misure mancanti in ARCHITETTURA: il WARP su un thread (`onOwnWarp` sul thread UI, con
    `ZF_GPU_PERSA` e una swapchain rifiutata) e la scheda trascinata (misurata il 9/12 con 2 e 3
    riquadri; manca una serie di trascinamenti con 4 riquadri).
  - la prova a schermo delle guide della scheda trascinata (trascinare con `WM_MOUSEMOVE` e
    `MK_LBUTTON`, catture a ogni passo, rilascio su una guida) è stata scritta a mano
    nello scratchpad della sessione e si perde: da portare come `guide` in `prove\riquadri-prova.py`
    (usa `finestre-prova.py`; `zona()` di cattura con `cattura.ps1` vuole la larghezza dello schermo
    come sesto argomento).

- [ ] **Prove a schermo con la copia di una cartella: le voci uguali fanno comparire una finestra
  di Windows "Sostituisci o ignora"** che blocca la finestra proprietaria (la X non risponde). Non è
  di [z]f: `cartella.sh dest` mette `file-01…` che coincidono con quelli di una cartella grande.
  Per provare una copia lunga: destinazione vuota (la prova passa per `dest` svuotata).

- [ ] **Punti dubbi del `/controllo` del 9/12 su sessione e GPU** (non corretti, certezza "dubbio"):
  - `final` di `sessionLeave` si calcola da tre contatori letti fuori da `g_sessionLock`
    (`winsClosing`, `winHidden`, `winsShownLast`): due finestre che chiudono insieme potrebbero
    risultare tutte e due l'ultima, e restare nel file; da calcolare dentro il lock;
  - la rilettura di `schede.txt` (`sideFastRun`) ripete `profilesReadRetry`: un solo helper di
    rilettura con tentativi, usato da tutti e due;
  - ricontrollo del 9/12 sulle correzioni (certezza "dubbio", gravità bassa): una nascosta senza voce
    (chiusa entro 1 s dall'avvio) entra in `sessionLeave` con `hideSeq` 0 e può risultare più
    vecchia di un'altra nascosta; dopo `sessionReshown` il file resta quello pulito di prima fino al
    timer 23 (1 s), e una finestra ancora in `WM_DESTROY` risulta `IsWindow`; `winsClosing` e
    `winHidden(false)` non sono sotto lo stesso lock; con `ownWarp` e un menu lasciato aperto il
    timer 4 si riarma ogni `GPU_REGAIN` senza contare; la prova `nascosta` dipende dal tempo
    (il Cestino non deve finire prima della consegna) e lascia 6000 file di prova nel Cestino a
    ogni esecuzione;
  - con la GPU persa e `GPU_RETRY_SLOW` ogni tentativo crea e butta un WARP sul thread UI, senza
    fine (fermarsi non si può: la finestra non disegna): tenere il WARP tra un tentativo e l'altro.
    Ora i tentativi falliti lasciano una riga nel registro, e quelli di una finestra su un WARP suo
    si fermano dopo `GPU_REGAIN_TRIES`.

- [ ] **Profili con tutte le finestre, casi rari** (ricontrollo del prompt 037, `profiles.cpp`;
  nessuno visto nelle prove, tutti con finestre che si aprono o si chiudono nello stesso istante;
  da sistemare con il prompt 044, che torna sui profili):
  - il nome sul pulsante delle altre finestre (`PROF_NAMED`, `profileShow`) si perde se intanto
    arriva in quella finestra l'elenco di un'altra scrittura di `profili.txt` (`profilesLoaded`)
    che non ha ancora il profilo: il pulsante resta senza nome;
  - un salvataggio aspetta tutte le parti senza limite di tempo (`ProfGather::left`): una finestra
    che non risponde (ferma in un ciclo modale della shell) lo tiene in sospeso, senza avviso;
  - una parte da applicare (`ProfApply`) mandata a una finestra che proprio allora chiude la
    libera `workDrain`: quella parte del profilo non si apre, e nessuna finestra nuova la
    sostituisce;
  - le finestre ancora in partenza (`WinLive::starting`, `profOthers`) non sono né riusate né
    chiuse da "al posto delle schede": restano accanto a quelle del profilo.

- [ ] **Chiudere una finestra costa a volte 30–55 ms in `WM_CLOSE`** (visto da Claude nel 038,
  registro del 3/12 e del 4/12, "messaggio lento 0x0010", anche con finestre non ultime; c'era già
  prima delle correzioni del controllo). La finestra sparisce subito dopo e nessuno aspetta.
  `WM_DESTROY` non è mai comparso da solo come messaggio lento (oltre 25 ms): il tempo può essere
  fuori dal nostro gestore, in `DestroyWindow` (finestre figlie con la swapchain, DWM). *Dal 4/12
  notte* `WM_CLOSE` misura le parti quando la chiusura è lenta (righe `chiusura: …`, elenco in
  ARCHITETTURA, "Misure e diagnostica"); nelle prove `giri 10` e `tre 012` di quella notte non è successo. Alla
  prossima volta che compare: leggere le righe e decidere se spostare qualcosa su un thread.

- [ ] **Percorso di rete scritto in "Vai a": si apre una cartella vuota invece della cartella giusta**
  (visto da Zyruel al lavoro il 30/11 su un Windows Server, non riprodotto). Scrivendo
  `\\server\condivisione\sub` e Invio si apriva "sub" vuota; con `\\server\condivisione\` e Invio
  la condivisione si apriva e mostrava SUB. Se le sottocartelle della condivisione non sono ancora
  arrivate, `gotoSearchPath` (`goto.cpp`) ha solo la voce col testo scritto e Invio apre il
  percorso così come è scritto. Due ipotesi scartate il 30/11 con `FindFirstFileExW` su
  `\\localhost\c$` (Windows): il minuscolo non conta (si apre), e una sottocartella che non c'è dà
  3 (`ERROR_PATH_NOT_FOUND`, "Percorso non trovato"), non il 2 che `enumFindFirst` (`listing.cpp`)
  scambia per "radice vuota". Resta da sapere, al lavoro: se aprendo SUB dalla condivisione si
  vedono i suoi file; che cosa dicevano titolo, barra di stato e avviso della cartella vuota; le
  righe di `z-f-log.txt` di quel momento; se si ripete scrivendo di nuovo il percorso intero
  (forse un collegamento DFS o l'enumerazione basata sull'accesso, non verificato). Da notare
  comunque: `ERROR_FILE_NOT_FOUND` vale "vuota" per ogni cartella, non solo per una radice.

- [ ] **Un "messaggio lento 0x0020" (WM_SETCURSOR) di 27,8 ms all'avvio** (z-f-dev, 30/11, prove
  del prompt 009): il mouse era sopra la finestra mentre compariva. Il gestore fa solo test di
  posizione in memoria; al riavvio nello stesso punto non si è ripetuto. Forse il primo
  caricamento del cursore di Windows: da guardare se torna.
