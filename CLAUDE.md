# [z] — istruzioni per Claude

[z] è la suite di app per Windows di Zyruel ([z]f, il file explorer; [z]t, il task manager):
C++17, Win32, Direct3D 11, nessun framework. È gratuita e open source (licenza MIT).
Questo file vale per tutta la suite. Le regole di [z]f sono in `.claude/rules/z-f.md` (D-017):
Claude Code le carica quando legge un file di `app/z-f/` o di `docs/z-f/`.

**Lingua:** commenti nel codice, testi dell'interfaccia e documentazione sono in italiano;
`shader.hlsl` è solo ASCII.

**Documenti:** l'indice è `docs/README.md` (a cosa serve ogni file, quando si legge, come si
aggiorna). La base (CLAUDE.md utente e plugin `zw`) porta la lingua con Zyruel, le domande, i
commit solo quando li chiede, la chiusura e la guardia. Le decisioni sul modo di lavorare sono
in un repository privato di Zyruel, clonato in `locale/` (fuori da questo repository: l'indice
dice dove).

## Principi (da prendere sul serio, sempre)

1. **Leggerezza:** nessuna dipendenza, niente processi o DLL in più all'avvio (shell32 e ole32
   sono a caricamento ritardato).
2. **Velocità misurata, non presunta:** barra di stato, pannello F12 e `build\z-f-log.txt`
   (rallentamenti con l'ora) dicono i tempi. Ogni funzione nuova si misura; un peggioramento si
   discute prima di tenerlo. Riferimento: frame sotto 1 ms; l'avvio di ogni app nella sua parte.
3. **Correttezza:**
   - il thread dell'interfaccia non tocca mai il disco e non aspetta mai niente: né disco, né shell, né vsync;
   - il lavoro lento va su un thread, che consegna il risultato con `PostMessage` e un contatore di generazione per scartare i risultati superati.
4. **Pulizia e niente duplicazioni:** prima di scrivere qualcosa, cerca se esiste già. Componenti,
   colori, misure e tempi sono in un posto solo.
5. **Coerenza dell'interfaccia:** **`docs/core/DESIGN.md` e il DESIGN dell'app sono vincolanti.** Si inventa
   solo per elementi davvero nuovi, e in quel caso li si aggiunge al DESIGN (a quello comune se valgono per
   la suite). Tutti i valori visivi stanno in `core/theme.h`
   e si usano con `px()`; un numero visivo scritto direttamente nel codice nuovo è un errore.
6. **Mai interrompere l'utente:** niente finestre di dialogo nostre. Si agisce e si avvisa con
   `notice()`.

## Struttura

- **Cartelle (D-012):** `core/` è il motore della suite, `app/<app>/` ogni app (`app/z-f/`); i
  documenti in `docs/core/` e `docs/<app>/` (D-015).
- **Unity build:** ogni app si compila da un solo file, `app/<app>/<app>.cpp`, che include i file
  di `core/` e i moduli dell'app in ordine di dipendenza; `build.bat <app> [dev|debug]` (il nome è
  obbligatorio). Le dichiarazioni anticipate stanno nell'`app.h` dell'app.
- **Repository:** `origin` = github.com/Zyruel/-z-, **pubblico** (licenza MIT); la storia fino alla
  1.0.0-beta.1 è nel remoto privato `archivio`, dove non si pusha più. Commit e push sui
  rami delle aree e su `dev` (sotto). `main` riceve solo i rilasci, con la pull request di `/rilascio`
  (skill in `.claude/skills/rilascio`, la lancia solo Zyruel: se chiede una pull request `dev` →
  `main` senza `/rilascio`, non la si apre e gli si ricorda `/rilascio`). `main` è protetto su
  GitHub e da `.githooks/pre-push` (attivo con `git config core.hooksPath .githooks`, una volta
  per clone: i worktree lo condividono, come `.git/info/parole-private.txt`).
- **Rami e cartelle (D-021, D-023):** un ramo per area, ognuno nella sua copia di lavoro (un
  `git worktree`, con `locale\` che è una giunzione verso quello della cartella principale):
  - `dev-core`, il motore (`core/`, `build.bat`, `docs/core/`), in `-z-\.claude\worktrees\core`;
    tocca solo il motore e si prova con `prove/motore-minimo.cpp` (`build.bat motore [avvio]`: MSVC
    e zig senza avvisi, con `avvio` anche la prova d'avvio): le app possono non compilare
    finché non lo uniscono. Una modifica al motore che serve a un'app nasce qui;
  - `dev-zf`, [z]f, in `-z-\.claude\worktrees\z-f`; `dev-zt`, [z]t, in `-z-\.claude\worktrees\z-t`.
    Un'app unisce `dev-core` nel suo ramo e lì si adatta;
  - la cartella principale `Projects\-z-` sta su `dev`, il punto d'incontro: lì vivono la coda dei
    prompt, le skill, gli hook, `CLAUDE.md` e `docs/README.md`, e lì un prompt si apre, va in corso
    e si chiude (commit "Coda: …"). **Il commit alla chiusura:** `/zw:close` di un prompt della
    coda, con le prove e `/controllo` passati, committa senza chiedere sul ramo dell'area e la
    "Coda:" su `dev`; il push resta su richiesta di Zyruel (nella 1.0.0-beta.14 61 messaggi su 325
    chiedevano un commit, nessuno rifiutato; due push sì). Il codice e i documenti della sua area (ARCHITETTURA, NOVITA, il
    DESIGN dell'app, le prove da verificare) vanno sul ramo dell'area, nella sua copia; una sessione
    comincia lì con `git merge dev` se `dev` è avanti;
  - su `dev` il codice entra solo con un'unione (`.githooks/pre-commit` lo controlla): il ramo di
    un'app quando l'app esce, `dev-core` a ogni rilascio, e con lui le app già uscite che l'hanno
    unito (rilascio corale). Così `dev` può sempre uscire.
- **Revisione del ciclo:** dopo un rilascio, `/zw:review` del plugin (la lancia solo Zyruel)
  valuta come si è lavorato nel ciclo: processo, decisioni, skill, script, permessi. Prende i dati
  dalle trascrizioni delle sessioni e da git e scrive un resoconto privato in `locale/reviews/`,
  con la configurazione di [z]f in `.claude/review.json`; si applicano solo le proposte che Zyruel
  sceglie. Ha preso il posto di `/bilancio`; i bilanci fino alla 1.0.0-beta.7 restano in
  `build\bilanci\`.
- **Repository pubblico:** nei file e nei messaggi di commit niente dati personali (l'autore è
  Zyruel, mai il nome di battesimo; niente riferimenti ad amici o altre persone; niente percorsi con
  il nome utente, nomi di server, condivisioni e cartelle di lavoro: negli esempi `\\server\…`,
  `C:\Users\utente`) e niente nomi di altri file manager presi a confronto.
  `.githooks/pre-push` lo controlla nei commit in uscita (email non anonime, percorsi con un nome
  utente, `.exe`/`.sig`/chiavi, parole private, in `.git/info/parole-private.txt`) e blocca il push
  dicendo commit, file e riga: si corregge il commit.

## Provare

- **Zero avvisi** con MSVC (attenzione a C4244, int → float, che zig non segnala) e con zig.
- **Percorsi nei file .md:** si scrivono con lo strumento Edit (da Bash i backslash possono
  rovinarsi).
- **Su un PC vero, non a memoria.** Zyruel preferisce che le prove le faccia Claude quando può (con
  i messaggi alla finestra, `prove/finestra-prova.py`, uguale in [z]f e [z]t e senza permesso dello
  schermo; il controllo dello schermo solo dove i messaggi non arrivano: `/prova`, sezione 4);
  altrimenti gli si chiede uno screenshot.
- **Rispetto per Zyruel:** se sta usando il PC (con un'app a schermo intero, per esempio), non si
  tocca schermo né tastiera; non si interferisce con le sue finestre di [z]f (le prove in z-f-dev,
  in una finestra separata con `prove\dev.bat`; le finestre di prova si chiudono per PID, mai per
  nome); le prove col mouse nella lista in una cartella di prova con file finti
  (`prove/cartella.sh`).

## Convenzioni del codice

- **Disegno:**
  - primitive: `rect`, `rrect` (angoli arrotondati via shader), `drawText`, `drawUiIcon` (font di icone di Windows), `drawIcon` (icone della shell), `graphQuad` (un tratto di grafico con l'area sotto, via shader);
  - un frame si disegna solo se `A.dirty`, o se un'animazione ha impostato `A.animActive`.
- **Animazioni:** solo con `approach` e `hoverFadeUpdate`/`hoverAlpha`, `easeOut` (`core/anim.h`) e
  `fadeA`, con le costanti `ui::TAU_*` e `ui::DUR_*`.
- **Componenti da riusare del motore** (`core/`; quelli di un'app sono nelle sue regole, per [z]f
  `.claude/rules/z-f.md`). Il motore chiede all'app quello che è suo con i richiami di
  `core/app-richiami.h`, chiamate dirette, mai puntatori a funzione:
  - i pannelli sovrapposti: `panelEnter` (dissolvenza d'ingresso) e `drawPanel` (ombra, fondo,
    contorno), in `core/draw.cpp`: ogni pannello nuovo passa da lì;
  - il menu (`menuAdd`, `menuPlace`, `core/menu.cpp`), anche per gli elenchi che scorrono, con le
    voci a spunta che non lo chiudono (`MenuItem::keep`);
  - le voci e la barra di scorrimento degli elenchi nei pannelli (`drawPanelItem`,
    `drawPanelScroll`), la stessa barra in orizzontale (`drawPanelScrollH`) e il suo cursore per il
    mouse (`panelThumb`), in `core/draw.cpp`;
  - `drawSpinner` (`core/draw.cpp`), l'anello di punti di un lavoro in corso (almeno un giro):
    l'unica animazione continua, solo dove l'utente guarda (DESIGN §5);
  - le barre in fondo: `drawBarBand`, `drawBarCount`, `drawBarView`/`barViewW` (`core/draw.cpp`),
    disegnate da destra;
  - il grafico degli ultimi secondi (`core/graph.cpp`, su `dev-core`): la storia `GraphHist` dell'app,
    solo sul thread dell'interfaccia (`graphInit`, `graphPush` col campione che il thread consegna,
    `graphAt`, `graphMax`), la scala `graphTop` (fissa, o sul massimo tondo anche nell'unità dei
    byte), `graphDraw`, il campione sotto il mouse `graphAgeAt` e il tooltip `graphTip`
    (`core/tooltip.cpp`);
  - il titolo che apre e chiude (`core/draw.cpp`, DESIGN comune §7): `drawFoldArrow` (la freccia
    ˅/›), `drawFoldName` (il nome) e `drawFold` (i due affiancati, con la fine del nome per il clic);
    il clic e lo stato aperto/chiuso sono dell'app;
  - l'interruttore `drawSwitch` (`core/draw.cpp`, `ui::TAU_SWITCH`), con un'animazione per
    interruttore dell'app (sotto zero: niente animazione alla comparsa);
  - la conferma sul posto ("Elimina?", "Togli?"), una per finestra in `UI.confirm` con le regole
    del DESIGN comune §7: `confirmSet`, `confirmHover`, `confirmKey`, `confirmPress`,
    `confirmCancel`, `confirmDraw`/`confirmAt` (`core/draw.cpp`); l'app dice dove sta la domanda e
    che cosa fa il secondo gesto (in [z]f gli id a gruppi `CONFIRM_FAV`, `CONFIRM_PROFILE`);
  - la barra laterale (`core/sidebar.cpp`, su `dev-core`), stato in `UI.sidebar` con le regole del
    DESIGN comune §7: `sidebarLayout`, `sidebarShow`, `sidebarWheel`/`sidebarScrollClamp`,
    `sidebarHoverSet`, il bordo con il gesto dei bordi della tabella (`sidebarEdgeAt`,
    `sidebarChosen`/`sidebarShown`/`sidebarWidthSet`, `sidebarEdgeReset`), il disegno con
    `sidebarDrawBegin`, `sidebarSection`, `sidebarRow` (testo a destra, barra d'uso, ciò che l'app
    aggiunge in un lambda), `sidebarNote`; il contenuto e l'hit test sono dell'app;
  - il tooltip (`core/tooltip.cpp`): a ogni movimento del mouse `tipAllowed`, poi l'elemento sotto
    il mouse a `tipTrack` (ritardo, comparsa veloce tra elementi vicini); il contenuto con `tipRow`;
    quelli della tabella con `tableTipHeadAt` (titolo e imbuto di una colonna), `tableTipSort`,
    `tableTipColFilter` e `tableTipFilter` (il campo del filtro con la sua ×);
  - gli avvisi: `Notice` e `noticeSet` (`core/notice.h`), con un'icona facoltativa prima del testo
    (`IC_SHIELD` per i diritti), disegnati con `drawNotice`; l'app li dà con il suo `notice()`;
    l'avviso dell'esito di una copia negli appunti, `clipSetNotice`, lo stesso in ogni app;
  - il lavoro su un thread con un risultato per la finestra: `workStart`/`workPost`, con `ZF_WORK`
    accanto alla struttura (`core/work.h`); le generazioni con `workGen`; il lavoro periodico
    (`WorkEvery`: `workEveryStart`, `workEveryPause` da ridotta a icona, `workEveryStop`);
  - `TextField` e `drawField` (anche il suggerimento a campo vuoto, "Cerca…"), `drawTextMarked`
    per evidenziare le lettere trovate da una ricerca, il testo negli appunti con `clipSetText` e
    `clipAskText` (su un thread, con l'esito alla finestra), il testo su più righe con
    `textLineEnd` (a capo dopo i caratteri di rottura: lo spazio, o `L" \\"` per i percorsi), in
    `core/text.cpp`;
  - il frame e il ciclo dei messaggi (`render`, `loopStep`, `core/loop.cpp`): la classe della
    finestra ha `uiWindowProc`, che misura i messaggi e dà a `uiWndProc` quelli comuni (area non
    client, dimensione, DPI, GPU, i timer del motore dal 101, icone, aggiornamento e riavvio,
    impostazioni dalle altre finestre) e
    all'app gli altri (`appWndProc`); il contenuto lo disegna `appDrawWindow`;
  - il pannello F12 (`drawStats`, `core/stats.cpp`), con le righe dell'app in `appStatsRows`; il
    tasto F12 chiama `statsToggle`, che azzera i peggiori (quelli dell'app in `appStatsReset`); ciò
    che sta sotto il pannello lo dice `statsCovers`;
  - l'avvio di una finestra (`core/avvio.cpp`): `enableDpiAwareness`, `d3dPreloadStart`,
    `winClassRegister`, `winShowFirst` con `startShow` (compare senza attivarsi, `loopStep` la attiva
    dopo il primo frame), `firstWait` per le prime letture (`FIRST_WAIT`), `probeQuantile` per
    `--prova-avvio`;
  - la cornice (`core/chrome.cpp`): area non client, – □ ×, menu di sistema, icona della finestra;
    i punti della barra del titolo che sono dell'app li dice `appTitleHit`;
  - le finestre del processo (`core/windows.cpp`): `winsEach`, le impostazioni alle altre con
    `winsShare`, `WinStart` e il posto con `winPlaceSet`;
  - i file dei dati (`core/settings.cpp`): la cartella `zfDataPath` (da `ZF_ID`), letti con
    `readDataLines` su un thread e scritti solo con `saveDataAsync` (temporaneo poi rinominato); in
    `impostazioni.txt` le chiavi del motore e quelle dell'app (`appSettingsText`/
    `appSettingsApply`), `settingsSave` dopo ogni cambio, `fontSizeStep`, `themeApply`; quelle
    cambiate in un'altra finestra le riceve il motore (`settingsFromOther`), all'app restano
    `appSettingsOtherBefore`/`appSettingsOther`;
  - lo stato del motore di una finestra (`core/stato.cpp`): `coreStateNew` e `coreStateFree`,
    chiamati dall'app con il suo stato; l'altezza di una riga `rowHeightNow` (`core/ui.h`) e la
    misura delle icone della shell `iconSetScaled` (al cambio di DPI la rifà il motore);
  - l'aggiornamento (`core/update.cpp`): `updCheck`, `drawUpdateIcon`, il riavvio di tutte le
    finestre (`updRestartAll`, `restartLaunch`, con `appRestartSave`/`appRestartArgs`); nomi e tag
    da `id.h` (`ZF_NAME`, `ZF_FILE`, `ZF_TAG`);
  - le icone della shell (`core/icons.cpp`): `iconForKey` sulle code del thread, `drawIcon`; l'icona
    grande per l'intestazione di un pannello con `iconBigForKey` e `drawIconBig`; da dove viene
    l'icona di una voce lo dice l'app;
  - la tabella, i dati (`core/table.h`): lo stato `TableState` (ordine, vista, selezione, filtri,
    gruppi, ordinamento), che la lista dell'app eredita; `tableSort`, `tableFilterInto` (filtro per
    testo e per colonna, `TableFilter`), `tableValues` (i valori di una colonna con i conteggi),
    `tableGroupsBuild`, `tableFilterText`. Sono template sulla sorgente delle righe, una struttura
    dell'app che dice per colonna confronto, valore e testo (in [z]f `FileRows`): niente puntatori a
    funzione nel confronto (prove\tabella-misura.cpp);
  - la tabella, le colonne (`core/table-cols.cpp`): le definizioni `TableCols` (in [z]f
    `kCols`), la disposizione di una lista `TableLayout` (`tableColsPlace`, `tableColStart`/`End`,
    i bordi) e le colonne della finestra `TableWin` (larghezze scelte, colonne mostrate); le
    larghezze (`tableColSetWidth`, il trascinamento `tableDragStart`/`Move`/`End` su una struttura
    dell'app con i suoi bordi, in [z]f `FileEdges`; `tableColFit`, con `digitsWidth` di
    `core/text.cpp`); l'intestazione
    (`tableHeadDraw`, con l'imbuto del filtro); i menu delle colonne, dei gruppi e del filtro
    (`tableMenuCols`, `tableMenuGroups`, `tableMenuFilter`); le larghezze in `impostazioni.txt`
    (`tableColsSettingsText`, `tableColsSettingsApply`, fino a `COL_MAX`);
  - la tabella, le righe (`core/table-rows.cpp`): la geometria a linee di una lista `TableLines`
    (in [z]f data con `lines()`, che rilegge la vista corrente) e il campo del filtro
    `TableFilterBar`, che la lista dell'app eredita; la selezione (`tableSel*`, `tableSelEach`), i
    gruppi nella geometria, lo scorrimento e il cursore in vista (`tableEnsureVisible`, con il
    richiamo `appRowShowEnd`), la tastiera per linee (`tableLineStep`/`tablePageStep`), il disegno
    (`tableItemBgDraw`, `tableCursorDraw`, `tableGroupHeadsDraw`, `tableFilterBarDraw`, con
    `tableFilterFieldAt`/`tableFilterClearAt` per il mouse); la barra di scorrimento della lista
    (`tableThumb`, `tableScrollBarDraw`, `tableScrollBarDown`/`Move`/`End`, Esc che annulla);
  - le scorciatoie (`core/shortcuts.cpp`): la tabella dell'app (in [z]f `kShortcuts`, data con
    `appShortcuts`) è l'elenco di riferimento. Ogni tasto può indicare la voce di menu che fa la
    stessa cosa: `menuAdd` la mostra da sola (`shortcutFor`), e una voce nuova con scorciatoia si
    collega lì, non si scrive a mano. Un tasto che esegue solo un comando si scrive con
    `K(comando, modificatori, tasto)` e l'app lo esegue con `shortcutCmd`; il nome si ricava dal
    tasto (`keyName`). A mano solo i tasti che dipendono dal contesto (frecce, Esc, Backspace…).
- **Commenti:** spiegano il perché, non il cosa, in italiano.
- **Modifiche ai file con lo strumento Edit**, anche quando sono tante nello stesso file. Gli
  script (Python, `sed -i`) solo per un cambio meccanico uguale su molti file: nella 1.0.0-beta.6
  gli script di sostituzione hanno dato 6 errori (heredoc non chiuso, testo non trovato, codifica
  della console), Edit 2. Nella 1.0.0-beta.7 la regola è stata ignorata 34 volte in una sessione
  (con i backslash dei `.md` rovinati): ora `.claude/hooks/regole.sh` ferma il Python in linea
  (`python -c`, `python - <<`) che scrive file di `core/`, di `app/` o `.md`; un cambio meccanico su molti
  file si fa con uno script in un file dello scratchpad, con un `assert` per ogni sostituzione.

## Debiti tecnici noti (da sistemare quando si tocca quel codice)

- **Numeri sparsi:** migrati a `theme.h` (colori, misure, segnaposto delle icone `PH_*`). Restano
  qualche `+ 1`/`- 2` di 1 px per le linee, che `docs/core/DESIGN.md` ammette, e `ROW_EXTRA` arrotondato con
  `lroundf` invece di `px()`, eccezione voluta e scritta in `theme.h` e `docs/core/DESIGN.md` §3.
- **Vsync:** sul PC di Zyruel a volte il log mostra "attesa vsync lunga" (40–110 ms). Ora non blocca
  più l'input, ma la causa non è dimostrata: forse la cattura dello schermo da remoto, forse le
  transizioni di Windows.

## Il lavoro

Il lavoro pronto è in `docs/prompt/`, un prompt per sessione (`/zw:next`); il
prossimo passo si sceglie con Zyruel da `docs/z-f/idee.md`. Prove a mano, piccole correzioni e idee
si scrivono nei loro elenchi appena vengono fuori, non a memoria (`docs/README.md`). Il monitor
di Zyruel è a 175%.

Prima di cominciare una funzione: rileggere `docs/core/DESIGN.md`, il DESIGN dell'app e la parte di
`docs/z-f/ARCHITETTURA.md` che la riguarda.

**Ogni correzione passa da `/zw:fix`** (da `docs/z-f/da-sistemare.md`, da un'issue, da una prova
fallita): prima i casi che la modifica tocca, poi il codice. Nella 1.0.0-beta.13 nessuna delle 8
sessioni di correzioni l'ha usata, e 6 sessioni hanno avuto bisogno di due o più ricontrolli.

**Una funzione grande in più sessioni.** Con un piano di 3 o più fasi, dopo ogni fase compilata
senza avvisi si propone una sessione nuova (contesto "fresh", nella stessa cartella e sullo stesso
ramo, senza un worktree nuovo) con il percorso del piano, le fasi fatte e i file toccati: il lavoro non committato resta
nella cartella. Le prove a schermo di una funzione finita si possono passare allo stesso modo, con
`/prove-schermo` e la sua sezione di `prove\da-verificare.md` come argomento. Nella 1.0.0-beta.7 una funzione in 4 fasi
fatta tutta in una sessione ha portato il contesto da 80k a 711k token: metà del costo del ciclo.
Ogni fase di codice finisce con `/controllo` sul solo codice di quella fase, prima di proporre la
sessione dopo (D-024): nel 076 tre fasi senza controllo (circa 1300 righe nuove) hanno lasciato
all'ultima circa 33 segnalazioni.
Allo stesso modo, quando una sessione ha già fatto un compito (decisioni, un'analisi, le prove) e
Zyruel chiede di scrivere codice, prima di cominciare si offre la sessione nuova (`start_session`,
"offer", contesto "fresh") con le decisioni prese e i file: nella 1.0.0-beta.12 analisi, decisioni,
correzioni e plugin in una sessione sola hanno dato 46 giri oltre 400k, gli unici del ciclo.
Una domanda di Zyruel sul modo di lavorare (sessioni, fasi, ordine) ha sempre una risposta scritta
prima di ripresentare il piano.

**Le sessioni figlie** (avviate da un'altra sessione; il brief lo ripete): non possono cambiare
`.claude/` della cartella principale (skill, hook, impostazioni), quindi scrivono la modifica
esatta (file, testo vecchio, testo nuovo) nel resoconto finale e la applica la sessione madre;
una decisione presa in una figlia si scrive e si toglie dalla lista "Per Zyruel" del piano; a
lavoro finito, committato e senza nulla in sospeso, la figlia si archivia da sola (permesso di
Zyruel). Nella 1.0.0-beta.14: 9 modifiche a `.claude/` rifiutate in 5 sessioni figlie, una
sessione in più per due righe di `/prova`, circa 24 messaggi di Zyruel per instradare e
archiviare, una decisione chiesta due volte.

Dopo:
- misurare e controllare il log (`/prova`);
- le prove nuove le fa la sessione, prima di `/zw:close`, con `prove/finestra-prova.py` (`/prova`
  §8): in `prove\da-verificare.md` restano scritte solo quelle che i messaggi non possono fare, e
  un difetto trovato va in `da-sistemare.md` (nella 1.0.0-beta.14 il file è passato da 174 a 255
  voci aperte, con una sola sessione di prove);
- aggiornare `docs/z-f/ARCHITETTURA.md` (funzione, misure, tabella dei moduli), `NOVITA.md` (sezione della
  versione in corso, nella sua parte: Novità, Ottimizzazioni o Correzioni) e il DESIGN (comune o dell'app); il README solo se cambia qualcosa per chi usa [z]f (elenco
  "Cosa sa fare", scorciatoie), restando breve;
- zero avvisi con MSVC;
- `/controllo` (skill in `.claude/skills/controllo`) sui file cambiati: le regole di questo file e
  dei DESIGN, controllate sul codice, con un resoconto e senza correzioni automatiche
  (prima di un rilascio, o quando serve, `/controllo tutto`). Si fa sul codice che va nel commit:
  se dopo il controllo si cambia ancora codice (una richiesta in più di Zyruel), si ricontrollano
  i file toccati dopo, prima del commit.
