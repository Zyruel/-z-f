---
paths:
  - "app/z-f/**"
  - "docs/z-f/**"
---

# [z]f

[z]f è il file explorer per Windows di Zyruel. L'obiettivo è essere il miglior file explorer per Windows.

**Nome:** **[z]f** nell'interfaccia e nei testi; **z-f** dove le parentesi quadre darebbero
problemi (file, cartelle, registro, classe della finestra, mutex); `ZF_` negli identificatori C++.
Fino alla 0.15 si chiamava zx (le copie `build\zx-0.N.exe` sono di allora; il codice di
transizione è in `cleanupLegacyZx` e `migrateLegacyData`).

**Velocità:** riferimento di [z]f, contenuto visibile a 64–80 ms dall'avvio (principio 2).

- **Versione:** `ZF_VERSION` in `app/z-f/id.h`, con il Semantic Versioning dalla 1.0
  (`1.0.0-beta.N`, `1.0.0-rc.N`, `1.0.0`, poi `1.0.1`, `1.1.0`, `2.0.0`: le regole in `/rilascio`).
  Fino alla 0.28 le versioni erano `0.N`.

## Compilare e provare [z]f

Come si compila e si prova, passo per passo: `/prova` (skill in `.claude/skills/prova`). Le regole:

- **Si compila da Bash:** `cmd //c '.\build.bat z-f dev'` per la build di prova (`build\z-f-dev.exe`),
  `cmd //c '.\build.bat z-f'` per `build\z-f.exe` (la build MSVC di Zyruel; come file manager
  predefinito registra una sua copia sul Desktop, slegata da `build\`), `build.bat prova` per i programmi di `prove\`.
- **Non scrivere nel registro** al posto di Zyruel: l'interruttore "[z]f al posto di Explorer"
  lo usa lui. Questa regola e la chiusura per nome le ferma `.claude/hooks/regole.sh`. Unica
  eccezione (D-025): le chiavi finte delle prove di [z]t, sotto `HKCU\Software\z-t-prova`
  (scritte `HKCU\…` o `HKCU:\…`, senza `..` e senza altre chiavi nello stesso comando).
- **Dopo ogni prova:** controllare `build\z-f-log.txt` (le voci normali dell'avvio sono in `/prova`).

## Convenzioni del codice di [z]f

- **Componenti da riusare** (quelli del motore, come pannelli, menu, tooltip, barre in fondo,
  `drawSpinner`, `TextField` e `workStart`, sono in `CLAUDE.md`, "Componenti da riusare del
  motore"):
  - la lettura delle sottocartelle su un thread (`readSubfolders`, in `crumbs.cpp`);
  - le informazioni di un file (`readInfo` sul thread, `fileRows`, `driveRows`) servono al
    tooltip e all'anteprima;
  - l'anteprima (`preview.cpp`): decodifica WIC ridotta con EXIF (`pvImage`), testo con la
    codifica riconosciuta (`pvText`), icona grande della shell (`pvBigIcon`); le usano anche le
    miniature (`thumbs.cpp`, con `pvCancelled`);
  - le voci della lista, in elenco e in griglia: `itemRect`, `itemBg`, `itemAt`, `gridParts`
    (`app.cpp`). Il codice nuovo che riguarda una voce passa da lì, mai da `rowH`;
  - domande su percorsi e unità, solo dal thread UI (`app.cpp`): `slowPath` (rete o ottica: niente
    letture in background, dopo le locali), `onlineOnly` (file solo online: non si leggono),
    `driveKind` (il tipo di unità con le parole di Windows), `uncShareRoot`;
  - file negli appunti e trascinati: `clipSetFiles` (Copia/Taglia, `shell.cpp`), `hdropPaths`
    (lettura di `CF_HDROP` in un passaggio, `fileops.cpp`);
  - percorsi dentro uno zip (`zip.cpp`): `zipSplit`/`zipInside` sul thread, `Listing::zipLen` sul
    thread UI, `zipReadMem` per leggere un file in memoria; aprire, copiare e trascinare da uno zip
    con `zipJobStart` (`zipout.cpp`). Niente shell su questi percorsi (zipfldr è lenta);
  - collegamenti (.lnk): `linkRead` (`lnk.cpp`, lettore nostro, solo su un thread), `linkOf` per
    la destinazione già letta di una voce e `linkReveal` per "Apri percorso file" (`links.cpp`);
    i percorsi di rete di Windows: `netPlacesRead` (`lnk.cpp`, solo su un thread), in `A.drives`
    con `SideItem::place`;
    la cartella che contiene un percorso: `parentOf` (`app.cpp`);
  - `notice` (`shell.cpp`: l'avviso nella barra del riquadro, con `noticeSet` del motore);
  - aprire un file con la sua app o un indirizzo con la shell: `shellOpenStart` (`shell.cpp`, su un
    thread);
  - nelle barre in fondo, della lista e dell'anteprima, le parti di [z]f: `drawBarCounts` (file e
    cartelle, con `drawBarCount` del motore) e `drawBarFilter` (`render.cpp`, con
    `tableFilterBarDraw` del motore);
  - le colonne di Dettagli (`columns.cpp`): `kCols` (le colonne dei file per le funzioni
    `tableCol*` del motore, `core/table-cols.cpp`), `kColOrder`, `colWanted`, `colStart`/
    `colEnd`, `colText`, `colTitle`, dove sta l'intestazione (`colHead`); i bordi di [z]f per il
    trascinamento del motore (`FileEdges`, `listmouse.cpp`); il nome come si mostra, con le
    estensioni nascoste: `shownLen`;
    le voci di una cartella come righe della tabella del motore (`core/table.h`): `FileRows`, con
    il confronto dell'ordinamento (`sortListing` la usa, anche sul thread di lettura), il valore di
    una voce in una colonna (`colBucket` con `ColCtx`, preparato per le colonne che si chiedono),
    `colValueLabel` e `colValueBefore`. Ordine, filtro (`applyFilter` in `app.cpp`), valori e gruppi
    passano dalle funzioni `table*` del motore con una `FileRows`;
  - i gruppi: `tableGroupsBuild` (da `applyFilter`: la tabella `A.groups` e la vista riordinata) e la
    geometria del motore (`core/table-rows.cpp`), con i nomi di [z]f in `app.cpp` e le linee date da
    `lines()` (`app.h`): `groupsPlace`, `itemAlong`, `itemsInSpan` (le voci tra due posizioni lungo
    l'asse, per disegno e rettangolo), `groupHeadAt`, `lineStep`/`pageStep` (tastiera per linee
    attraverso i gruppi); `viewUsesDirTotals` se la vista dipende dai totali delle cartelle;
  - le voci di una lista, la principale e (nel suo `PaneScope`) l'anteprima di una cartella:
    `drawListItems`, `layoutItems` (`ListPane`, `paneSwap` in `app.h`); la stessa cartella
    riletta, selezione e voci ritrovate per nome: `remapByName` (`app.cpp`);
  - le schede e i riquadri da salvare o riaprire: `tabsSerialize`, `layoutParse` (legge il file in un
    `SavedLayout`), `tabsRestore` (`tabs.cpp`), `panesRestore` (`panes.cpp`), l'anteprima di ogni
    riquadro `panePrevText`/`panePrevApply` (`settings.cpp`);
  - l'esito di un lavoro che apre una cartella: `hereNow` alla partenza, `stillAt` all'esito
    (`tabs.cpp`; DESIGN §7, "Avvisi");
  - il pulsante dell'aggiornamento nelle opzioni (`updAction`, `options.cpp`; il resto
    dell'aggiornamento è del motore);
  - il pannello delle opzioni;
  - i pulsanti di [z]f nella cornice e nella riga del percorso (`chrome.cpp`, id da `CH_APP`;
    la cornice comune è `core/chrome.cpp`).
- **Operazioni sui file** (`fileops.cpp`): copia, sposta, Cestino passano da `foRun`
  (`IFileOperation` con l'esito di ogni elemento) e si registrano con `undoPush`; rinomina e
  nuova cartella da `fsStart`. Un'operazione nuova sui file passa da lì, così si può annullare.
- **File di [z]f** in `%APPDATA%\z-f` (`preferiti.txt`, `impostazioni.txt`, `recenti.txt`, `viste.txt`, `profili.txt`, `annulla.txt` solo con la sua opzione, `schede.txt` (le finestre del processo principale, sempre), `riavvio-<pid>.txt` per un istante durante un aggiornamento),
  letti all'avvio dal thread veloce della barra laterale e scritti solo con `saveDataAsync`, che
  usa un file temporaneo e poi lo rinomina.
- **Scorciatoie** (la regola è in `CLAUDE.md`, "le scorciatoie"): la tabella di [z]f è
  `kShortcuts` in `options.cpp`, con le voci di menu (`MenuId`). `onKey` esegue un tasto della
  tabella con `shortcutCmd` → `menuRun`, lo stesso codice del menu (i comandi senza voce, come
  `M_BACK`, hanno il loro `case` in `menuRun`); a mano solo i tasti che dipendono dal contesto
  (frecce, Esc, Backspace, Ctrl+V, Ctrl+1…9…).
