# [z]f — come è fatto

Questo file è per chi legge o modifica il codice: come funziona ogni parte, perché è fatta così e
quanto costa. Cosa sa fare [z]f e le scorciatoie sono nel [LEGGIMI](LEGGIMI.md); aspetto e
comportamento visibile in [`DESIGN.md`](DESIGN.md); la storia, versione per versione, in
[`NOVITA.md`](../../NOVITA.md) e nei commit.

Ogni area ha tre parti: **come funziona** (funzioni, thread, file), **perché così** (le
alternative scartate, in una frase) e **Misurato:** (l'ultimo numero, con data e cartella di
prova). Quando si cambia il codice si aggiorna la sua area: una misura nuova sostituisce la
vecchia, non le si aggiunge accanto. Niente storia (date, prompt, "prima…"): è in git e in
`NOVITA.md`.

## Nome tecnico

**[z]f** è il nome dell'applicazione. Dove le parentesi quadre darebbero problemi (file,
cartelle, registro, nomi interni di Windows) il nome tecnico è **z-f**: `z-f.exe`,
`%APPDATA%\z-f`, `z-f-log.txt`; nel codice C++ gli identificatori sono `ZF_...`.

La build di prova (`build.bat z-f dev`, `ZF_DEV`) usa il nome **z-f-dev** (`ZF_ID` in `id.h`) per
tutto ciò con cui le finestre si riconoscono: classe della finestra, mutex dell'istanza, messaggi
tra finestre, `%APPDATA%\z-f-dev` e `%TEMP%\z-f-dev`. Le finestre di prova sono così un [z]f a
parte: non ricevono le cartelle aperte da fuori, non cambiano le opzioni delle finestre vere né
ne riscrivono i file. Restano in comune:
- il registro dei rallentamenti (`build\z-f-log.txt` accanto all'exe);
- la memoria condivisa dei dialoghi Apri e Salva (`Local\z-f-ultima-finestra`): con due nomi,
  con tutte e due le build aperte, ognuna si crederebbe l'ultima usata e farebbero saltare lo
  stesso dialogo insieme (sezione "Dialoghi Apri e Salva");
- "[z]f al posto di Explorer", che Windows ha uno solo: la build di prova legge lo stato ma non
  scrive nel registro, né dalle opzioni né con `--predefinito` (`kDefaultLocked`,
  `integration.cpp`), perché registrerebbe `z-f-dev.exe` al posto di `z-f.exe`, o spegnendolo
  toglierebbe l'integrazione vera.

Il vecchio nome è zx (le copie `build\zx-0.N.exe`). Al primo avvio `migrateLegacyData`
(`settings.cpp`) sposta `%APPDATA%\zx` in `%APPDATA%\z-f`; quando si attiva o disattiva "[z]f al
posto di Explorer", `cleanupLegacyZx` (`integration.cpp`) toglie l'integrazione di zx rimettendo
i valori originali.

## Regole comuni del codice

Valgono per ogni area qui sotto, che quindi non le ripete. Le regole del codice sono in
CLAUDE.md (Principi, Convenzioni del codice); qui i dettagli che servono a seguirle.

- **Il thread dell'interfaccia non tocca mai il disco e non aspetta niente** (disco, shell, rete,
  vsync). Il lavoro lento va su un thread, che consegna il risultato alla finestra con
  `PostMessage` e un contatore di generazione: un risultato superato (l'utente è andato altrove)
  si scarta. Vale anche per le cose piccole che toccano il disco o un altro processo: creare una
  cartella, avviare un processo, aprire o chiudere un handle su una cartella (il watcher),
  scrivere il log. Un lock preso dal thread UI non si tiene mai durante una scrittura su disco.
- **Il lavoro sui thread passa da `work.h`**, che non usa `A` né i tipi di [z]f:
  - `ZF_WORK(WM_APP_X, Tipo)`, una riga accanto alla struttura: il dato che il messaggio porta
    nel `lParam` e come si libera (`ZF_WORK_FREE` per una liberazione diversa: `WM_APP_WARP` rende
    il device, `WM_APP_DIRMOVED` usa `free`, `WM_APP_PROFILES` passa il timer dei tentativi,
    `WM_APP_PROFGATHER` conta la parte persa). I 28 messaggi con un puntatore ce l'hanno;
  - `workStart<run>(richiesta)` avvia il thread con una `std::unique_ptr`: se non parte la richiesta
    resta a chi chiama, intatta, e `GetLastError` è quello di `CreateThread`;
  - `workPost<WM_APP_X>(hwnd, dato, wParam)` consegna; con la finestra già chiusa il dato si libera
    lì, con la stessa funzione di `ZF_WORK`. Un messaggio senza `ZF_WORK` non compila;
  - `workDrain` in `WM_DESTROY` libera i dati dei messaggi rimasti in coda, dalla tabella che
    `ZF_WORK` riempie all'avvio (nessun `case` da tenere allineato a mano);
  - `workGen` dà le generazioni, unica nel processo e quindi anche tra i riquadri;
  - `workPostOnce` manda il messaggio per lotto delle code del processo, `workGone` dice a un
    thread che il suo lavoro è superato (anteprima, miniature, estrazione da uno zip).

  Chi lo usa: tutti i lavori con un risultato o un esito, 31 punti (lista, anteprima, menu del
  percorso, tooltip, "Vai a", barra laterale e operazioni di rete, aperture dei preferiti,
  trascinamenti verso la shell e i preferiti, estrazioni da uno zip, operazioni sui file, appunti,
  profili, aggiornamento, integrazione, il WARP di una finestra); i dati tra le finestre del processo
  (impostazioni, profili) con `workPost`, o `profPost` quando serve il lock delle finestre; l'esito
  dell'aggiornamento con `updFinish`, che consegna col lock dell'aggiornamento.

  Le code del processo (dimensioni delle cartelle, icone, collegamenti, miniature) tengono i loro
  thread e consegnano con `workPostOnce`. Chi decide se un risultato è superato resta il gestore del
  modulo; COM, priorità e misure restano nella funzione del thread. Restano fuori, col loro schema, i thread
  che vivono quanto qualcosa (osservatori, menu della shell, dialoghi Apri e Salva, finestre,
  scrittori del processo), l'avvio della GPU e i messaggi col timer dei profili (un messaggio non
  consegnato passa il timer alla finestra seguente, non con la liberazione di `ZF_WORK`).

  Perché così: i template per tipo sono una `new`, un `CreateThread` e un `PostMessage`, senza
  chiamate indirette sul thread (una classe base virtuale per i risultati aggiungerebbe un puntatore
  a ognuno e una chiamata a ogni `delete`); la tabella si legge solo alla chiusura di una finestra.
  - *Misurato* (10/12/2026, build di prova MSVC, insieme a una con `work.h` nei soli primi 18
    punti): l'exe cresce di 4 KB;
  - uguali entro il rumore: l'avvio a giri alternati (contenuto 53–58 ms, frame 0,10 ms), l'avvio su
    WinSxS (contenuto 77 ms; lettura 33 ms, chiavi 15, ordinamento 6, per 33 477 voci), la colonna
    Dimensione di WinSxS (33 475 cartelle in 5,4 s a disco in cache);
  - uguali anche la prima schermata di miniature in Icone grandi dei 2 963 file di
    `prove/griglia-prova.py` (111–135 ms) e la memoria dopo 10 finestre nuove chiuse a lettura
    ancora in corso (privata +1 MB, handle fermi).
- **Attese sul thread UI, le sole eccezioni** (volute e misurate):
  - `dwmFlush` nel passaggio WARP → GPU, una volta;
  - l'attesa della GPU con F12 aperto, per misurarla;
  - la scrittura dei file in coda (`saveFlush`) quando la finestra non c'è più: alla fine del
    processo, in `WM_ENDSESSION` e nel `WM_DESTROY` dell'ultima finestra del processo principale, prima di liberare il mutex
    dell'istanza unica (0,2–0,8 ms, "chiusura: file salvati" nel registro). Nel caso peggiore,
    un file che un'altra finestra sta leggendo proprio allora, la rinomina si riprova fino a
    (`SAVE_TRIES` − 1) × `SAVE_RETRY` = 80 ms per file; `profili.txt` può aspettare anche il
    mutex delle altre finestre (`PROFILE_LOCK_WAIT`, 1 s) e la sua rilettura (altri 80 ms). Un
    tentativo solo perderebbe l'ultima modifica, e lì nessuno aspetta la finestra.
  - il contesto Direct3D preso da un'altra finestra (`CtxLock`, sezione "Avvio, finestra e
    rendering"): al più un suo frame, con il suo Present e, con F12 aperto, la sua attesa della GPU
    (0,17 ms al 90% con due finestre che scorrono insieme; in F12 e nel registro); anche
    `onIconResults`, che lo prende una volta per lotto di icone (attesa in F12 e nel registro);
  - una finestra che parte mentre il driver della GPU si carica ne aspetta la fine (`devForWindow`),
    prima del suo primo frame.
- **Tempi e soglie in `theme.h`**, come gli altri valori: le soglie del registro (`LOG_*`) e i
  tempi del lavoro in background (`WATCH_BATCH`, `SIDE_RELOAD`, `ZIP_TEMP_KEEP`, dimensione delle
  cartelle `DS_*`, salto dei dialoghi `FD_*`, appunti aperti da un altro programma `CLIP_*`).
- **Unità lente e file solo online**, decisi in un posto solo (`app.cpp`, solo dal thread UI):
  `slowPath` dice se un percorso è su un'unità di rete o ottica (niente letture in background,
  sempre dopo le locali: barra laterale, "Vai a", miniature, dimensione delle cartelle);
  `onlineOnly` dice se un file è un segnaposto di OneDrive e simili, che non si legge per non
  scaricarlo.
- **Niente lavoro a vuoto:** un frame si disegna solo se `A.dirty` o se un'animazione ha impostato
  `A.animActive`; a riposo [z]f non usa CPU.
- **DLL al primo uso:** shell32, ole32, WIC, mpr, winhttp e bcrypt non si pagano all'avvio, o si
  pagano su un altro thread (dettagli in "Compilare: MSVC e zig").
- **Ogni funzione si misura:** i tempi vanno nel pannello F12, i casi lenti nel registro (vedi
  "Misure e diagnostica").
- **Stato di una finestra o del processo:** uno `static` nuovo che riguarda una finestra è
  `thread_local` (con vettori o stringhe: un puntatore in `winStateNew`, o in `coreStateNew` se è di
  `core/`, usato con `ZF_WIN`); un
  thread di lavoro non legge lo stato della finestra e riceve la finestra nella richiesta. Il
  dettaglio è in "Avvio, finestra e rendering", "Stato della finestra".

## Struttura del codice

Si compila un solo file, `app/z-f/z-f.cpp`, che include i moduli nell'ordine in cui dipendono l'uno
dall'altro (*unity build*): compilazione veloce, ottimizzazione su tutto il programma, nessun
costo di collegamento. Ogni modulo comincia con una riga che dice cosa fa; le dichiarazioni
condivise sono in `app.h`. I file del motore della suite stanno in `core/` (in tabella con il
percorso), quelli di [z]f in `app/z-f/`; `build.bat z-f` compila `app\z-f\z-f.cpp`.

**Lo stato dell'interfaccia** (`core/ui.h`): `UiState` ha i campi che servono a ogni app (finestra,
scala, tema, frame e animazioni, GPU, tempi del frame e F12, avvio, impostazioni condivise tra le
finestre, aggiornamento, misure comuni del layout, il menu); il motore lo legge con `UI`
(`t_ui`, `ZF_WIN` come `A`) e `px()` usa `UI.scale`. Così le funzioni del motore possono stare in
`core/` senza conoscere `App`.

`App` eredita `UiState` e `PaneState` (`struct App : UiState, PaneState`): il codice di [z]f
continua a scrivere `A.scale`, `A.dirty`, `A.menu`, perché è lo stesso oggetto; `winStateNew`
imposta `t_ui = t_app`, `winStateFree` lo azzera. `UiState` non è nel `PaneState`, quindi
`paneSwap`, `PaneScope` e `PaneOn` non la scambiano: è della finestra. Perché una base e non un
nome nuovo per lo stato comune (`UI.scale` in tutto [z]f): nessuna riga di [z]f cambia.

Il menu è di `core/` (`PopupMenu`, `MenuItem`, `HoverFade`; anche `vals`, i valori del menu del
filtro di una colonna, che è del motore); i campi del menu che sono solo di [z]f (`side`,
`preview`, `forPath`) sono nella base `MenuExtra` (`menu-extra.h`, prima di `core/ui.h`), e si
scrivono `A.menu.side` come gli altri. Una base e non un campo `MenuExtra`
dentro `PopupMenu`, che sarebbe `A.menu.x.side` (le due alternative sono in `idee.md`).

**I messaggi della finestra:** la classe della finestra ha come procedura `uiWindowProc`
(`core/loop.cpp`), che misura il messaggio, conta i cicli modali (`g_modalCalls`) e lo dà a
`uiWndProc`. Questa tiene quelli uguali per ogni app (area non client, `WM_SIZE`, DPI, GPU, i
timer del motore, con i numeri da 101: GPU, tooltip, aggiornamento; i risultati delle icone e
dell'aggiornamento, il riavvio, le impostazioni dalle altre finestre; a `WM_DESTROY` toglie la
finestra dall'attesa dell'aggiornamento, poi lo passa all'app), chiamando prima il richiamo dell'app quando serve (`appInput` per mouse e
tastiera, `appResized`, `appDpiChanged`); quelli che non tiene vanno a `appWndProc` di [z]f.

**Il frame:** `render()` fa il tempo, le animazioni, il Present e l'attesa del vsync, e chiede
all'app il contenuto: `appFrameHold` (non disegnare adesso), `appFrameBegin` (scorrimento e
layout), `appDrawWindow`, `appAnimating`.

**La cornice:** `core/chrome.cpp` ha l'area non client e – □ ×; i pulsanti e le schede nella barra
del titolo restano di [z]f (`chrome.cpp`), con gli id da `CH_APP` in su. Le misure del layout che
servono alla cornice (`tabH`, `capW`) sono in `UiState`.

Misurato (10/12/2026, `avvio-confronto.sh`, 10 giri): contenuto 39,1 ms, primo fuoco 9,3 ms,
icone 64,5 ms, frame 0,06 ms (90%: 0,10 ms). Il passaggio WARP → GPU nel registro è
`messaggio lento 0x8034` (`WM_APP_GPU`, messaggio del motore).

**Il motore senza [z]f:** impostazioni, aggiornamento, icone e scorciatoie sono in `core/`, e ciò
che è dell'app lo chiedono i richiami (`appSettingsText`/`appSettingsApply`, `appSettingsSaving`,
`appFontSize`, `appRestartSave`/`appRestartArgs`, `appSlowPath`, `appShortcuts`, `appTipWait`).
`prove\motore-minimo.cpp` include solo `core/` e apre una finestra con pannello, menu, tooltip,
avviso e F12: se un file di `core/` usa qualcosa di [z]f, non compila.

| Modulo | Cosa contiene |
|---|---|
| `id.h` | chi è l'app: `ZF_VERSION`, `ZF_ID`, il nome nei testi (`ZF_NAME`) e nei file (`ZF_FILE`), il nome del registro `ZF_LOG_NAME`; prima di `core/base.h`, senza tipi di Windows |
| `core/base.h` | include di sistema, misura del tempo, registro dei rallentamenti, UTF-16 ↔ UTF-8 (`toUtf8`, `fromUtf8`), i messaggi interni del motore (da `WM_APP + 48`) e i suoi timer (da 101; quelli delle app da 1 a 99) |
| `messaggi.h` | i messaggi interni di [z]f (da `WM_APP + 1` a `+ 47`), `risorse.h`, i campi di [z]f in `WinLive` (`WinLiveExtra`) |
| `core/work.h` | lavoro sui thread: avvio, consegna alla finestra, liberazione alla chiusura (`ZF_WORK`, `workDrain`), generazioni; `WinLive` (`WIN_LIVE`), lo stato di una finestra che i thread possono leggere dopo la sua chiusura |
| `core/theme.h` | colori, misure e tempi dell'interfaccia della suite con un nome per ognuno (regole d'uso in `docs/core/DESIGN.md`) |
| `theme.h` | misure e tempi degli elementi solo di [z]f (schede, colonne dei file, profili, riquadri, anteprima, vista a icone, "Vai a", opzioni, lavoro sui file), stesso `namespace ui`; dopo `core/theme.h` |
| `core/gfx.cpp` | D3D11: device del processo (`GDev`, con il lock del contesto), swapchain flip-model della finestra, shader, batch di quad (rettangoli, glifi, icone in un unico vertex buffer), ritaglio (`clipBegin`) |
| `core/text.cpp` | glifi rasterizzati con GDI al primo uso in un atlante RGBA (ClearType), disegno del testo, casella di testo, testo negli appunti; la larghezza di un testo con le cifre più larghe (`digitsWidth`, per adattare una colonna); `textLineEnd` con i caratteri di rottura (spazio, o anche `\` per i percorsi) |
| `core/table.h` | la tabella, i dati: `TableState` (ordine, vista, selezione, scorrimento, filtri, gruppi, ordinamento), `TableFilter`, `TableValue`, `Group`; le funzioni template sulla sorgente delle righe: `tableSort`, `tableFilterInto` (con `TableTest` per una riga sola), `tableValues`, `tableFilterText`, `tableGroupsBuild`; `TABLE_COLS` (24) è il massimo delle colonne di una tabella, ad array fissi (il tetto vero è 32: le maschere di colonna sono `uint32_t`); prima di `core/ui.h` (il menu del filtro tiene i suoi `TableValue`) |
| `listing.cpp` | lettura delle cartelle su thread di lavoro, chiavi di ordinamento naturale |
| `zip.cpp` | archivi zip in sola lettura: directory centrale (zip64), albero delle cartelle in memoria, inflate e CRC nostri, estrazione su un thread |
| `lnk.cpp` | lettore dei collegamenti di Windows (.lnk), senza la shell; percorsi di rete di Windows |
| `menu-extra.h` | i campi di [z]f nel menu del motore (`MenuExtra`), con `SideItem` che gli serve; prima di `core/ui.h` |
| `core/ui.h` | lo stato dell'interfaccia di una finestra (`UiState`, `UI`), il menu (`PopupMenu`, `MenuItem`), `HoverFade`, la conferma sul posto (`Confirm`), la barra laterale (`Sidebar`), `px()`, l'altezza di una riga (`rowHeightNow`) |
| `core/anim.h` | le animazioni: `approach`, `hoverFadeUpdate`/`hoverAlpha`/`hoverFadeMoved`, `easeOut` |
| `core/app-richiami.h` | i richiami: ciò che il motore chiede all'app, dichiarato qui e definito da [z]f (`appMenuExec`, `appItemIcon`, `appTipBuild`, `appSettingsText`, `appShortcuts`, `appRowShowEnd`, `notice`…), ognuno con chi lo chiama |
| `core/icons.cpp` | icone della shell su un thread dedicato (`iconForKey`, `iconReal`, `iconExt`), atlante BGRA, `drawIcon`, la misura alla scala della finestra (`iconSetScaled`), l'icona grande per l'intestazione di un pannello (`iconBigForKey`, `drawIconBig`: cache e fascia in cima all'atlante a parte, dall'elenco extra large della shell); da dove prende l'icona una voce lo dice l'app (`icons.cpp` di [z]f) |
| `core/shortcuts.cpp` | le scorciatoie: tasti (`ShortcutKey`, `K`), gruppi (`ShortcutGroup`), nome del tasto (`keyName`), il comando di un tasto (`shortcutCmd`), la scorciatoia di una voce di menu (`shortcutFor`, `shortcutsOf`); la tabella la dà l'app con `appShortcuts` |
| `core/draw.cpp` | il disegno comune: pannelli sovrapposti (`panelEnter`, `drawPanel`), voci e barre di scorrimento degli elenchi (`drawPanelItem`, `drawPanelScroll`/`H`, `panelThumb`), `drawSpinner`, `drawSwitch` (l'interruttore, con uno `anim` per interruttore dell'app: sotto zero niente animazione alla comparsa; in [z]f nelle opzioni), `drawTextRight`, la conferma sul posto (`confirmSet`, `confirmCancel`, `confirmHover`, `confirmKey`, `confirmPress`, `confirmDraw`, `confirmAt`: stato in `UI.confirm`, regole in `docs/core/DESIGN.md` §7), `drawCursorLabel`, `drawMarqueeRect`, barre in fondo (`drawBarBand`, `drawBarView`/`barViewW`, `drawBarCount`), `withThousands`, il rettangolo `Box` |
| `core/menu.cpp` | il menu: misura e posto (`menuPlace`), voci (`menuAdd`, `menuSep`), scorrimento, mouse (`menuHit`), tastiera (`menuKey`), disegno (`drawMenu`); la scelta va a `appMenuExec` |
| `core/table-cols.cpp` | la tabella, le colonne: definizioni (`TableColDef`, `TableCols`), disposizione di una lista (`TableLayout`: `tableColsPlace`, inizio e fine del testo, bordi, colonna sotto un punto), quelle della finestra (`TableWin`: larghezze scelte, colonne mostrate, bordo sotto il mouse e trascinato, imbuto); le larghezze (`tableColSetWidth`, `tableEdgeSet`, il trascinamento `tableDragStart`/`Move`/`End` e l'adattamento `tableColFit`, template); l'intestazione (`tableHeadDraw`, l'imbuto: `tableGlyphBox`, `tableGlyphAt`, `tableFilterHeadAt`); i menu delle colonne, dei gruppi e del filtro (`tableMenuCols`, `tableMenuGroups`, `tableMenuFilter`, `tableMenuFilterToggle`). Dopo `core/menu.cpp` |
| `core/table-rows.cpp` | la tabella, le righe: la geometria a linee di una lista (`TableLines`: misure delle celle, voci per linea, `across` per le linee che sono colonne, hover, cursore che scivola) e il campo del filtro (`TableFilterBar`), ereditate da `ListPane`; la selezione (`tableSel*`, `tableSelEach`), i gruppi nella geometria (`tableGroupsPlace`, `tableGroupOf`, `tableItemAlong`, `tableItemsInSpan`, `tableGroupHeadAt`), scorrimento e cursore (`tableClampScroll`, `tableScrollToItem`, `tableCursorInView`, `tableEnsureVisible`, con il richiamo `appRowShowEnd`), la tastiera per linee (`tableLineStep`, `tablePageStep`), il disegno (`tableItemBgDraw`, `tableCursorDraw`, `tableGroupHeadsDraw`, `tableFilterBarDraw`, con `tableFilterFieldAt`/`tableFilterClearAt` per il mouse); la barra di scorrimento della lista (`tableThumb`, `tableScrollBarDraw`, `tableScrollBarDown`/`Move`/`End`, Esc che annulla: in [z]f `listThumbEnd`, `input.cpp`, anche per l'anteprima). Dopo `core/table-cols.cpp` |
| `core/sidebar.cpp` | la barra laterale: stato in `UI.sidebar`, larghezza e bordo (per il gesto dei bordi della tabella), scorrimento, superficie, titolo di sezione, voce con testo a destra e barra d'uso, nota (`sidebar*`); il contenuto e l'hit test sono dell'app ("Barra laterale"). Dopo `core/table-rows.cpp` |
| `core/notice.h` | gli avvisi: `Notice` (testo, tipo, scadenza, icona), `noticeSet` e `drawNotice` (nella barra di stato di [z]f); l'avviso dell'esito di una copia negli appunti (`clipSetNotice`, da `onClipSet` di [z]f); `notice()` è di [z]f (`shell.cpp`), che li tiene per riquadro |
| `core/stats.cpp` | il pannello F12 (`drawStats`): le righe comuni (frame, messaggio più lento, vsync, risoluzione, memoria, GDI, avvio, passaggio WARP → GPU) e le colonne; le righe dell'app con `appStatsRows` (`StatsRows`), in tre punti (`STATS_TOP`, `STATS_MIDDLE`, `STATS_STARTUP`); F12 con `statsToggle`, che azzera i peggiori (quelli di [z]f in `appStatsReset`, `render.cpp`); `statsCovers`, il punto sotto il pannello (in [z]f `statsAt`, `input.cpp`, che con menu, opzioni o "Vai a" aperti dà false) |
| `core/graph.cpp` | il grafico degli ultimi secondi: la storia dei campioni `GraphHist` (`graphInit`, `graphPush`, `graphAt`, `graphMax`), la scala `graphTop`, il disegno `graphDraw` con la primitiva `graphQuad` di `core/gfx.cpp`, il campione sotto il mouse `graphAgeAt`; il tooltip è `graphTip` in `core/tooltip.cpp` ("Grafico degli ultimi secondi" nel DESIGN comune). Dopo `core/draw.cpp`; [z]f non lo include |
| `core/chrome.cpp` | la cornice comune: area non client (`chromeNcCalcSize`, `chromeNcHitTest`, che chiede all'app con `appTitleHit` se un punto della barra del titolo è suo), – □ × (`chromeSysRect`, `chromeSysExec`, `drawChromeSys`), menu di sistema (`chromeSysMenu`: `DefWindowProc` non lo apre, perché la barra del titolo per lui è area client), icona della finestra (`winIconSet`) |
| `win-extra.h` | i campi di [z]f in una finestra da aprire (`WinStartExtra`: cartella, profilo, riavvio, menu del launcher…); prima di `core/windows.cpp` |
| `core/windows.cpp` | le finestre del processo: elenco (`winsEach`, `winsRemove`), le impostazioni passate alle altre (`winsShare`, `WM_APP_SETTINGS`, unite da `settingsMerge`), `WinStart` e il posto (`placeParse`, `placeText`, `winPlaceSet`, `winPutBehind`); le finestre per il riavvio (`winsSerialize`) e il messaggio alle altre del processo (`othersPost`) |
| `core/settings.cpp` | la cartella dei dati (`zfDataPath`, da `ZF_ID`), la scrittura atomica in background (`saveDataAsync`), il tema (`themeStart`, `themeApply`), `impostazioni.txt`: le chiavi del motore (dimensione, carattere, tema, animazioni, barra laterale, aggiornamenti), le altre con `appSettingsText`/`appSettingsApply`; la dimensione del testo (`fontSizeStep`); le impostazioni da un'altra finestra (`settingsFromOther`, con `appSettingsOtherBefore`/`appSettingsOther`) |
| `core/update.cpp` | aggiornamento automatico dalle Release di GitHub (WinHTTP, JSON, versioni, impronta e firma con CNG), scambio dell'exe, riavvio di tutte le finestre (`--riavvio`, `--finestra`; il resto lo aggiunge l'app con `appRestartSave`/`appRestartArgs`), icona di stato; nomi e tag da `id.h` (`ZF_NAME`, `ZF_FILE`, `ZF_TAG`) |
| `core/hybrid.cpp` | WARP all'avvio, poi passaggio alla GPU (`appBusy` dice se l'app è in un trascinamento, `appDeviceChanged` le passa il device nuovo); il device di una finestra che parte (`winGfxStart`); la finestra figlia che disegna (`viewRegister`); GPU persa, ricreata una volta per tutte |
| `core/loop.cpp` | il frame (`render`: tempo, animazioni, Present, attesa del vsync; il contenuto lo disegna l'app con `appDrawWindow`), il ciclo dei messaggi (`loopStep`), `noteVsyncWait`, i messaggi comuni della finestra (`uiWndProc`: area non client, dimensione, DPI, GPU, i timer del motore, i risultati delle icone e dell'aggiornamento, il riavvio, le impostazioni dalle altre finestre, `WM_DESTROY` per l'aggiornamento) chiamati prima di quelli dell'app (`appWndProc`) da `uiWindowProc`, con la misura dei messaggi lenti; dopo il primo frame attiva la finestra comparsa senza attivarsi (`UI.activateLater`) |
| `core/avvio.cpp` | l'avvio di una finestra, con l'ordine delle chiamate che resta a `main.cpp`: DPI (`enableDpiAwareness`, che usa anche `launcher.cpp`), `d3d11.dll` su un thread (`d3dPreloadStart`), la classe della finestra con quella della swapchain (`winClassRegister`), come la chiede chi avvia (`startShow`), la comparsa senza attivarsi (`winShowFirst`), la breve attesa delle prime letture (`firstWait`, `FIRST_WAIT`), i quantili di `--prova-avvio` (`probeQuantile`). Dopo `core/loop.cpp` |
| `app.h` / `app.cpp` | stato (`App`, con la base `UiState` dell'interfaccia, la base `TableWin` delle colonne della finestra e la base `PaneState` del riquadro attivo: `ListPane` della lista, con le basi `TableLayout` delle sue colonne, `TableLines` della geometria delle voci e `TableFilterBar` del campo del filtro, `ListNav` della sua navigazione, schede e anteprima); layout, selezione (con le funzioni del motore), filtro, navigazione, ricariche |
| `columns.cpp` | colonne della lista: le colonne dei file per il motore (`kColDefs`, `kCols`), quali si vedono (`colWanted`), testo delle celle, estensioni nascoste, dove sta l'intestazione (`colHead`); le voci di una cartella come righe della tabella del motore (`FileRows`: confronto dell'ordinamento, `sortListing`, valore di una voce in una colonna con `colBucket`, testo e ordine dei valori) |
| `dirsize.cpp` | dimensione totale delle cartelle su un thread (urgenti per il tooltip, coda di sfondo per la colonna), cache |
| `links.cpp` | colonna Destinazione dei collegamenti: destinazioni lette su un thread, cache, clic ("Apri percorso file") |
| `watch.cpp` | aggiornamento in tempo reale (`ReadDirectoryChangesW`), compresi spostamento ed eliminazione della cartella aperta; la cartella dell'anteprima (`previewWatch`) |
| `icons.cpp` | da dove prende l'icona una voce di [z]f (`iconFor`, `iconForFile`, `iconDrive`): il thread e l'atlante sono di `core/icons.cpp` |
| `render.cpp` | il contenuto di un frame (`appDrawWindow`, con `appFrameBegin` prima: scorrimento, layout), voci di una lista (`drawListItems`, anche per l'anteprima), barre in fondo della lista, le righe di [z]f nel pannello F12 (`appStatsRows`); le icone delle voci dei pannelli (`appItemIcon`) |
| `shell.cpp` | menu completo della shell e comandi della shell (su un thread loro), appunti, rinomina nella riga |
| `fileops.cpp` | operazioni sui file su un thread (`IFileOperation` con l'esito di ogni elemento, rinomina, nuova cartella, nuovo file), cronologia per annullare e ripetere |
| `tabs.cpp` | schede: scambio dello stato, barra delle schede, sessione in schede.txt (anche i riquadri: albero, anteprima di ognuno) e riapertura all'avvio o dopo un crash (`layoutParse`) |
| `sidebar.cpp` | barra laterale: preferiti (file in `%APPDATA%\z-f`), unità e percorsi di rete, letti su thread separati; il cestino di un preferito con la conferma sul posto del motore (`favConfirmPress`, `favArmed`; id `CONFIRM_FAV`, `app.h`) |
| `integration.cpp` | [z]f al posto di Explorer: chiavi in HKCU, salvataggio e ripristino dei valori precedenti; in fondo la voce `Run` che avvia l'icona del launcher (`--icona`) all'accesso a Windows |
| `filedlg.cpp` | dialoghi Apri e Salva degli altri programmi nella cartella di [z]f (`SetWinEventHook`, campo del nome da un thread) |
| `settings.cpp` | le impostazioni di [z]f (`appSettingsText`, `appSettingsApply`), l'anteprima di ogni riquadro, il passaggio dai file di zx; le chiavi del motore e il salvataggio sono di `core/settings.cpp` |
| `chrome.cpp` | i pulsanti di [z]f nella cornice (opzioni, barra laterale, profili) e nella riga del percorso; quali punti della barra del titolo sono di [z]f (`appTitleHit`: pulsanti, schede, bordi dei riquadri); il disegno della barra del titolo, con – □ × del motore |
| `crumbs.cpp` | percorso a segmenti cliccabili, menu delle sottocartelle |
| `tooltip-extra.h` | i campi di [z]f nel tooltip del motore (`TooltipExtra`), i tipi (`TipKind`) e le informazioni del thread (`TipInfo`); prima di `core/tooltip.cpp` |
| `core/tooltip.cpp` | il tooltip: stato (`Tooltip`, `T`, con `owner`), righe (`tipRow`, `InfoRows`), `tipShow`, `tipHide`, disegno; il tooltip che segue il mouse (`tipAllowed`, `tipTrack`: in [z]f `tipMouseMove`, `tooltip.cpp`); i tooltip della tabella (`TIP_TABLE_*`, sopra i `TipKind` di [z]f: `tableTipHeadAt`, solo in Dettagli, `tableTipSort`, `tableTipColFilter`, `tableTipFilter`); i timer `TIMER_TIP`, `TIMER_TIP_INFO` (`tipOnTimer`, da `uiWndProc`; se aspettare le informazioni dal thread lo dice l'app con `appTipWait`). Dopo i moduli di [z]f che servono a `TooltipExtra` (`app.h` dichiara `tipHide` e `drawTooltip` per quelli prima) |
| `core/stato.cpp` | lo stato del motore di una finestra: `coreStateNew` (caratteri, tooltip, `WinLive`, icone) e `coreStateFree` (code delle icone, oggetti GDI, device, icone della finestra, poi lo stato), chiamati da `winStateNew`/`winStateFree`; `stateDelete`. Dopo `core/tooltip.cpp` |
| `tooltip.cpp` | tooltip di [z]f: che cosa c'è sotto il mouse (`tipTarget`), contenuto (`tipBuild`), informazioni lette su un thread (anche per l'anteprima) |
| `preview.cpp` | pannello di anteprima: immagini (WIC), testo (con la selezione e la copia), testo formattato (JSON, XML, Markdown letto, anche lui con la selezione), cartelle come seconda lista (`ListPane`), informazioni; lettura e decodifica su un thread |
| `panes.cpp` | riquadri della finestra: il riquadro attivo nei campi di `App`, gli altri nella loro `Pane`; `PaneOn` per renderne attivo un altro per un momento, la consegna dei risultati al riquadro che li ha chiesti, la ricostruzione dei riquadri salvati (`panesRestore`) |
| `thumbs.cpp` | vista a icone: miniature (cache di Windows, WIC, shell, icone) su thread, atlante sulla GPU, per la lista e l'anteprima (`ThClient`); zoom e vista per cartella (`viste.txt`) |
| `options.cpp` | pannello delle opzioni, tabella delle scorciatoie (`kShortcuts`, anche per i menu; al motore con `appShortcuts`), versione, il pulsante dell'aggiornamento (`updAction`), le impostazioni da un'altra finestra per [z]f (`appSettingsOtherBefore`, `appSettingsOther`) |
| `runcmd.cpp` | file e comandi scritti in "Vai a": cosa si esegue e con quali parametri (`runAnalyze`, solo su un thread; provato da `prove\vai-a-esegue-prova.cpp`) |
| `goto.cpp` | "Vai a": cartelle recenti (`recenti.txt`), ricerca fuzzy, sottocartelle lette su un thread, pannello, riga "Esegui" |
| `drag.cpp` | trascinamento dei file: sorgente (oggetto dati della shell), destinazione (IDropTarget), rilascio alla shell su un thread |
| `tabdrag.cpp` | scheda trascinata: riordino nella fila, passaggio a un altro riquadro, divisione di un riquadro da una guida |
| `zipout.cpp` | dallo zip verso fuori: aprire, copiare e trascinare con i file estratti su un thread in `%TEMP%\z-f` |
| `listmouse.cpp` | lista col mouse: selezione col rettangolo, le parti di [z]f delle colonne ridimensionabili (i bordi per il motore, `FileEdges`, con Destinazione che cede e i bordi dei pannelli; i testi da misurare, `FileRows::fitTexts`) |
| `menu.cpp` | le voci dei menu di [z]f (lista, voci della barra laterale, schede, rilascio col tasto destro, vista) e che cosa fanno (`appMenuExec`, `menuRun`); i richiami del menu del motore |
| `profiles.cpp` | profili: tutte le finestre, con riquadri, schede, anteprima e posto, salvate con un nome (`profili.txt`), apertura al posto delle finestre aperte o in finestre nuove, tendina nella barra del titolo (l'eliminazione con la conferma sul posto del motore: `profArmed`, id `CONFIRM_PROFILE`; una conferma rimasta da una tendina chiusa da fuori la toglie `profConfirmDrop`) |
| `input.cpp` | tastiera, mouse, i messaggi della finestra che sono di [z]f (`appWndProc`, `appInput`, `appResized`, `appDpiChanged`) |
| `main.cpp` | avvio, istanza unica, le finestre di [z]f (`winRun`); che cosa fa [z]f quando cambia il device (`appDeviceChanged`) |
| `launcher.cpp` | il menu dei preferiti del launcher in una finestra sua (popup senza cornice), nel processo acceso o in un processo solo per il menu (`--menu=x,y`); la scelta e le sue azioni; in fondo il processo con la sola icona nell'area di notifica (`--icona`) |
| `z-f.rc` / `z-f.ico` / `risorse.h` | risorse dell'exe: l'icona, disegnata da `strumenti\icona.py`; gli ID, in comune con `messaggi.h` |

## Misure e diagnostica

**Come funziona.**

- **Registro dei rallentamenti:** `z-f-log.txt` accanto all'eseguibile, con l'ora di ogni evento:
  - messaggi oltre `LOG_MSG` (25 ms), tranne quelli che entrano in un ciclo modale, il cui tempo
    è dell'utente: spostamento e ridimensionamento (l'elenco in `uiWindowProc`, `core/loop.cpp`), trascinamento e menu
    di Windows (`WM_ENTERMENULOOP`), contati da `g_modalCalls`;
  - frame con preparazione oltre `LOG_FRAME` (16 ms) e Present oltre 16 ms; attese del contesto
    Direct3D preso da un'altra finestra oltre `LOG_FRAME` ("attesa contesto D3D");
  - attese del vsync oltre `LOG_VSYNC` (34 ms);
  - oggetti e comandi della shell sul thread UI oltre 25 ms (`hitchLog`), che il conteggio dei
    messaggi non vede;
  - i casi con una soglia loro: menu e comandi della shell sul loro thread (`LOG_MENU`), ricerca
    di "Vai a" (`LOG_GOTO`), lettura ed estrazione degli zip (`LOG_ZIP`, 100 ms: "zip: elenco
    lento", "zip: estrazione" col codice in MB).

  Le soglie sono tutte in `theme.h` (`LOG_*`). Le righe vanno in una coda e le scrive un thread:
  il registro stesso non tocca il disco dal thread dell'interfaccia.

  Il primo Present su una swapchain nuova della GPU (15–30 ms per il driver) si chiama "primo
  Present GPU" ed è normale. In una finestra nuova, sul device del processo, non compare alla
  nascita: arriva come "Present lento" (60–85 ms) al primo Present dopo un ridimensionamento
  (misure in "Avvio, finestra e rendering").

  Una chiusura lenta ("messaggio lento 0x0010") scrive anche le sue parti: `chiusura: WM_DESTROY`,
  le parti di WM_DESTROY oltre `LOG_CLOSE_PART` (`chiusura: schede`, `appunti`, `dialoghi`,
  `trascinamento`, `salvati e coda`) e `chiusura: resto di DestroyWindow` (finestre figlie con la
  swapchain, DWM).
- **Pannello F12:** l'adattatore usato, i tempi di ogni fase dell'avvio e di ogni funzione (quali,
  lo dice ogni area qui sotto), il messaggio più lento e l'attesa del vsync più lunga.
  - **Peso del processo**, in fondo alla sezione della cartella: memoria privata e working set
    (`K32GetProcessMemoryInfo`, in kernel32: niente psapi.dll) e gli oggetti GDI e USER con il loro
    picco (`GetGuiResources`), il riferimento per misurare una funzione nuova.
  - *Perché GDI e USER:* Windows limita gli oggetti GDI di un processo (10.000 di solito): uno che
    cresce a ogni uso è una perdita.
  - *Misurato* (29/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%, finestra 984×672 sulla cartella del
    progetto, con l'anteprima aperta): all'avvio privata 83 MB, working set 71 MB, GDI 63, USER 33;
    dopo l'anteprima su una ventina di voci GDI 65, USER 32; dodici aperture delle opzioni non
    cambiano niente. Il menu completo di Windows (estensioni della shell) porta GDI a 315 e USER a
    133-135 nei primi giri, poi restano lì per altri cinque: è un livello, non una crescita a ogni
    apertura (`prove/memoria.ps1`, nello stesso momento: privata 85 MB, 1437 handle, 47 thread).
- **Barra dei tempi** (opzione `barra_tempi`, spenta di solito): lettura, ordinamento, filtro,
  costruzione del frame e avvio, dalla creazione del processo al primo frame.
- **Crash:** `crashFilter` (`main.cpp`) scrive codice e indirizzo dell'errore, relativo al modulo,
  in `z-f-crash.txt` accanto all'eseguibile.
- **Diagnostica del rendering:** `--gpu=hw` (solo GPU, attende il driver), `--gpu=warp` (solo
  rendering software).
- **Prove ripetibili** in `prove\` (avvio, tema all'avvio, istanza unica, dialoghi, appunti, zip,
  collegamenti, file solo online…), citate nelle aree che le usano; come si usano lo dice la skill `/prova`.

## Avvio, finestra e rendering

**Come funziona.**

- **Istanza unica** (`main.cpp`): se [z]f è già aperto, `z-f.exe <cartella>` consegna il percorso
  al processo che c'è con `WM_COPYDATA` ed esce subito, prima di creare finestre o D3D. Riceve la
  finestra di [z]f più in alto (`findMainInstance`; una visibile, se c'è: una nascosta sta
  chiudendo e aspetta un'operazione sui file); tutte le finestre del processo principale hanno la
  proprietà `z-f.istanza`. Con un'opzione `--` (`--new-window`, `--gpu=...`) si apre comunque un
  processo separato, le cui finestre non ricevono le cartelle aperte da fuori. Prova:
  `prove\istanza.bat`.
- **La cartella consegnata** si apre in una scheda della finestra, che va in primo piano; se è già
  aperta in una scheda (anche ancora in caricamento) passa a quella. Si accetta anche un file (apre
  la cartella e lo seleziona) e la forma di Explorer `/select,<percorso>`.
- **Il mutex** (`Local\z-f-istanza`) dice "c'è un processo principale": lo tiene il processo finché
  ha una finestra. Lo chiude l'ultima finestra nel suo `WM_DESTROY` (`winsClosing`: un contatore
  delle finestre aperte o in partenza che scende all'inizio della chiusura, così due finestre che
  chiudono insieme non si aspettano a vicenda e una che sta partendo lo tiene aperto), non a fine
  processo: uscire può durare secondi (vedi "Barra laterale", le voci lente). Se nessuna finestra
  arriva al `WM_DESTROY` (non è partita) lo chiude `wWinMain` alla fine;
  - prima di chiuderlo si scrivono i file in coda (`saveFlush`, con dentro `schede.txt`): un
    processo principale nuovo può partire subito e leggerebbe i file di prima; la finestra non c'è
    più e nessuno aspetta (eccezione in "Regole comuni del codice"). La proprietà ogni finestra la
    toglie per prima cosa in `WM_DESTROY`: `OleFlushClipboard`, dopo, può servire i messaggi di
    altri processi, e una cartella arrivata lì finirebbe in una finestra che sparisce;
  - l'attesa di un processo principale senza ancora una finestra è a tempo (`FWD_WAIT`, `FWD_POLL`),
    non a giri di `Sleep(10)`: ogni `Sleep` dura un passo del timer di Windows (15,6 ms) e 3 s
    diventavano 4,7.
- **Finestre separate** (opzione `finestre_separate`): la finestra che riceve la cartella apre una
  finestra nuova nello stesso processo, come Ctrl+N (`onCopyData` → `winOpenNew` con la voce da
  selezionare), e risponde 1 come per una scheda. Chi ha avviato [z]f ha già dato al processo il
  permesso di venire in primo piano (`AllowSetForegroundWindow`). L'opzione la conosce solo il
  processo principale, che ha già letto le impostazioni: il processo che avvia non tocca il disco;
  - l'interruttore può stare in un altro processo di [z]f (`--new-window`), che lo comunica con il
    messaggio registrato `z-f.finestre-separate` (`othersPost`); le finestre dello stesso processo
    lo ricevono con le impostazioni (`winsShare`). La risposta 2 ("aprila tu") di una versione di
    prima si gestisce ancora: chi avvia [z]f diventa un processo a sé (un processo rimasto aperto
    dopo un aggiornamento);
  - *Misurato:* `saveFlush` alla chiusura 0,2–0,8 ms ("chiusura: file salvati" nel registro, a
    ogni chiusura dell'ultima finestra); il processo che consegna la cartella esce dopo 11–19 ms
    (5/12/2026, z-f-dev MSVC), anche con `finestre_separate` e con la prima finestra già chiusa; un
    processo solo in ogni caso.
- **Finestra Win32** con swapchain D3D11 in modalità flip e latenza di un frame
  (`SetMaximumFrameLatency(1)` e l'oggetto d'attesa della swapchain). La finestra compare subito
  con lo sfondo del tema.
- **Attivazione dopo il primo frame** (`winShowFirst`, `core/avvio.cpp`, da `main.cpp`): la
  finestra si mostra con `SW_SHOWNOACTIVATE`, poi si crea D3D e si disegna il primo frame, e solo
  dopo `loopStep` chiama `SetForegroundWindow` (perché: "Perché così"). Se chi avvia [z]f chiede la
  finestra ridotta a icona o ingrandita (`STARTUPINFO`, `startShow`), `ShowWindow` la mostra subito
  così, attivandola. In F12 "attivazione (dopo il primo frame)".
- **Prova d'avvio** (`--prova-avvio`, `main.cpp`):
  - scrive nel registro "prova avvio: contenuto", "primo fuoco" (con 1 se la finestra è in primo
    piano) e "icone";
  - poi, sul renderer definitivo (nell'ibrido dopo il passaggio alla GPU), disegna 120 frame di
    seguito, scrive "prova avvio: frame" e "frame 90%" (tempo CPU, `A.frameMs`, dei soli frame
    disegnati davvero: mediana e 90%) e chiude la finestra. Il registro ha due decimali, per i frame
    sotto il millisecondo;
  - se il passaggio alla GPU non arriva si chiude dopo circa 5–6 s (il limite si guarda al timer
    della prova, ogni 2 s) con i frame che ha, anche nessuno; ridotta a icona si chiude subito. Con
    `--gpu=hw` e la GPU che non parte si misurano i frame di WARP, il renderer che resta.
- **Stato della finestra** (processo unico; DESIGN §7, "Più finestre"):
  - lo stato di una finestra è del thread che la fa vivere: `A`, `G`, le strutture dei moduli che la
    riguardano (`F`, `FI`, `FM`, `FS`, `CB`, `CH`, `DD`, `GT`, `MQ`, `OP`, `PV`, `PM`, `PF`, `T`,
    `UH`, `I`, `TH`, `DSW`) e i loro `static` (osservatori, menu, barra laterale, appunti, zip…)
    sono `thread_local`; le strutture con vettori, stringhe e mappe sono puntatori `thread_local`,
    usati col nome di sempre attraverso `ZF_WIN` (`base.h`); i valori semplici sono `thread_local`
    diretti, con inizializzazione costante;
  - chi crea i puntatori: `winStateNew` (`main.cpp`) quelli di [z]f, e chiama `coreStateNew`
    (`core/stato.cpp`) per quelli del motore; `UI` non è creato a parte, è la base `UiState` di `A`;
  - restano del processo le cache e le loro code (`IS`, `THS`, `DS`, `LK`, zip), impostazioni e
    scritture (`g_saveLock`…), le modifiche ai profili in attesa di scrittura (`g_profOps`, numerate
    da `g_profOpGen`), la sessione in `schede.txt` (`g_session`, `g_sessionLock`, `tabs.cpp`),
    aggiornamento (`U`), l'ultima finestra di [z]f usata per i dialoghi (`fdLastZf`; l'aggancio dei
    dialoghi, `FD`, è della finestra), shader, registro, `g_dropTarget` (senza stato: OLE lo chiama
    sul thread che l'ha registrato) e le misure di F12 scritte dai thread (`g_profMergeUs`,
    `g_fdJumpUs`);
  - **`WinLive`** (`messaggi.h`): la parte della finestra che leggono i thread di lavoro, dietro un
    `shared_ptr` che ogni richiesta copia (`WIN_LIVE`), così un thread che finisce dopo la chiusura
    della finestra legge memoria ancora viva.
    - *Cosa tiene:* il giro lento della barra laterale (`slowBusy`), la chiusura per i profili
      (`profClosing`), la chiusura per icone, miniature e thread del menu della shell (`closed`) e i
      "messaggio già in coda" di icone, miniature, dimensioni e collegamenti (`iconPosted`…);
    - *Generazioni:* quelle più recenti, con cui una richiesta capisce di essere superata, non sono
      qui ma di chi ha chiesto (una per client delle miniature, `ThClient::latest`; una per
      anteprima, `Preview::latest`; il confronto dell'osservatore di una lista, `WatchCheck`, uno
      per osservatore: sezione "Riquadri");
  - del processo apposta, con contatori atomici: le generazioni del menu della shell (`g_smGen`,
    `g_smLatest`), delle estrazioni da zip (`g_zipLatest`, con `workGen`) e degli appunti
    (`g_clipSetGen`): mouse, tastiera e appunti sono uno solo, e l'ultima richiesta di qualsiasi
    finestra supera le altre; `g_defaultBusy` (il registro è uno: l'esito va a tutte le finestre,
    che rileggono l'interruttore, e l'avviso solo a chi l'ha chiesto), `g_tabIds` (un numero di
    scheda mai usato da nessuna finestra); `shortcutsReady` (`core/shortcuts.cpp`) completa la tabella una volta, con uno
    statico locale (C++ lo inizializza una volta anche con due thread insieme), come `thStart`,
    `dsStart`, `linksStart`;
  - icone e miniature: thread, code e risultati del processo (`IS`, `THS`); gli atlanti sono della
    finestra, e con loro mappa e posti nell'atlante (`I`, `TH`, con le copie in RAM delle
    miniature). Ogni risultato porta la sua finestra e solo lei lo prende (`onIconResults`,
    `thTakeResults`); una richiesta di icona scartata dalla coda piena torna alla sua finestra come
    risultato `dropped`, così nessuna finestra tocca la cache di un'altra;
  - dimensioni delle cartelle e collegamenti: cache e thread del processo; la coda della cartella
    aperta è della finestra attiva (`DS.owner`, `LK.live`; una finestra in secondo piano non la
    porta via: `dsMayQueue`), e passa a una finestra quando si attiva (`WM_ACTIVATE`,
    `bgQueuesActivated`); la richiesta urgente del tooltip avvisa la finestra che l'ha fatta
    (`DS.askLive`);
  - **il device è del processo** (`gfx.cpp`): `GDev` tiene device, contesto, shader, stati, indici,
    costanti e query, con un conteggio dei riferimenti (uno del processo finché è il corrente,
    `g_dev` con `g_devLock`, uno per finestra). `Gfx` (`G`, della finestra) tiene il suo `GDev`, la
    swapchain, il buffer dei vertici e gli atlanti di glifi, icone, anteprima e miniature (le mappe
    di icone e miniature sono della finestra, come i loro atlanti). Il device si crea senza
    `D3D11_CREATE_DEVICE_SINGLETHREADED`, perché ogni finestra crea texture dal suo thread;
  - **il contesto immediato non è sicuro tra thread**: si usa solo con il suo lock (`CtxLock`, una
    sezione critica rientrante), che `render` tiene dal layout al `Present` compreso, e ogni
    caricamento negli atlanti (glifi, icone, miniature), il ridimensionamento della swapchain, la
    sua creazione e il rilascio della parte di una finestra. Ogni frame imposta tutto lo stato da
    capo, quindi quello lasciato da un'altra finestra non conta. L'attesa del lock è in F12 ("attesa
    del contesto") e nel registro sopra `LOG_FRAME` ("attesa contesto D3D"), e non entra nel tempo
    del frame;
    - *Perché un lock nostro e non `ID3D11Multithread`:* quello rende sicura ogni chiamata, ma una
      finestra potrebbe ancora entrare tra due chiamate di un'altra (il suo render target tra quello
      dell'altra e il suo disegno);
    - *Limite noto:* il Present resta dentro il lock, perché DXGI usa il contesto immediato
      (Deduzione: fuori dal lock andrebbe verificato sulla documentazione di Direct3D). Un Present
      lento ferma per quel tempo anche i frame delle altre finestre (60–85 ms, una volta, al primo
      Present dopo il ridimensionamento di una finestra nuova). Da guardare se "attesa contesto D3D"
      compare nel registro;
  - **quale device prende una finestra** (`core/hybrid.cpp`): la prima, nell'avvio ibrido o con
    `--gpu=warp`, crea WARP e lo pubblica come corrente; `hwThread` (ibrido e `--gpu=hw`) pubblica
    la GPU e lo dice alla prima (`g_mainHwnd`), che ci passa con il passaggio WARP → GPU di sempre.
    Le altre (`devForWindow`) aspettano il driver se sta partendo (`g_hwReady`) e prendono il
    corrente; se non c'è creano WARP e lo pubblicano. WARP si libera quando la prima lo lascia;
  - **GPU persa**: la prima finestra che se ne accorge segna il device come perso (`devLost`) e un
    thread crea il nuovo una volta sola (`gpuRecoverThread`: GPU, altrimenti WARP, altrimenti
    riprova dopo `GPU_RETRY`), lo pubblica e manda `WM_APP_GPU` a tutte le finestre (`winsEach`).
    Ognuna, se il suo device non è il corrente, rifà la sua parte (`gpuRecovered`); il vecchio si
    libera con l'ultima. Nell'avvio ibrido, prima del passaggio, la GPU che il driver sta preparando
    fa da ripristino. Due ripristini di fila aspettano `GPU_RETRY` tra loro;
  - **GPU persa, i casi rari:** se il device nuovo non va per una finestra, il suo WARP si crea su
    un thread (`ownWarpRun`, consegna con `WM_APP_WARP`; `A.warpPending` evita un secondo
    tentativo intanto; `workDrain` libera il device di un messaggio rimasto in coda), e il
    thread UI non aspetta (la creazione, se supera `LOG_MSG`, è nel registro, "WARP suo creato su un
    thread"). Una finestra che parte e ripiega su un WARP suo (`winRun`) si segna `A.ownWarp` e
    riprova la GPU come quella ripristinata;
  - **GPU persa, la riprova:** una swapchain che non si crea nemmeno su un WARP suo si riprova ogni
    `GPU_RETRY_SLOW` (ogni tentativo fallito è nel registro, "GPU: tentativo non riuscito"); una
    finestra rimasta sul suo WARP (`A.ownWarp`) riprova la GPU ogni `GPU_REGAIN` (timer 4), solo in
    un momento tranquillo e per al massimo `GPU_REGAIN_TRIES` tentativi falliti (un `WM_APP_GPU`
    ricomincia il conto). Con la GPU persa `render` azzera `A.dirty`, `A.animActive` e lo
    scorrimento in corso, e `gpuRecovered` rimette `A.dirty`: il ciclo non gira a vuoto. L'attesa di
    un momento tranquillo prima del passaggio WARP → GPU sono `GPU_SWITCH_*`;
  - `g_clipboardOwner` è `thread_local`: gli appunti OLE sono del thread che li ha messi, che li
    consegna a Windows quando la sua finestra chiude;
  - i profili come li conosce una finestra (`PF`) sono della finestra: le finestre si parlano
    attraverso `profili.txt` (anche con quelle di altri processi), e l'elenco appena scritto va a
    tutte le finestre del processo (`profilesDone`); vale per una finestra se comprende la sua
    ultima modifica (`PF.gen` ≤ la generazione scritta: le generazioni sono del processo), così ce
    l'ha anche una finestra la cui rilettura della tendina si è saltata per la modifica di un'altra;
  - una rilettura della tendina porta la generazione scritta che c'era quando ha letto il file
    (`g_profWrittenGen`, con `g_writeLock`) e si scarta se intanto è arrivato un elenco scritto più
    nuovo (`PF.written`): posta dopo aver lasciato il lock, può arrivare dopo di lui;
  - l'esito di una scrittura fallita di `profili.txt` va a ogni finestra (`profilesRequeue`, con il
    lock delle finestre): l'avviso del salvataggio in quelle con una modifica in attesa; il timer
    dei tentativi in una sola. La generazione di una modifica si prende dentro `g_saveLock`, così le
    modifiche entrano in coda in ordine;
  - i thread di lavoro ricevono la finestra nella richiesta (`r->hwnd`, e `WinLive` dove leggono una
    generazione), mai da `A`. Nella build di prova lo stato usato fuori dal thread di una finestra
    ferma [z]f: "fuori finestra: <nome>" nel registro, un messaggio, poi la fine;
  - **una finestra è un thread** (`main.cpp`): `wWinMain` fa una volta l'avvio del processo (classi,
    lock, tema, il driver della GPU in modalità solo GPU), poi `winRun` fa vivere una finestra dalla
    creazione alla fine del suo ciclo dei messaggi. La prima resta sul thread principale (l'avvio
    misurato non cambia); le altre ("Nuova finestra", i profili, le cartelle da fuori con
    `finestre_separate`, il riavvio) creano un thread con `winRun` (`winOpenNew`, `winOpenPlaced`,
    `restartOpenRest`, `winLaunch`, `winThread`). Se non parte (thread, finestra o Direct3D) lo dice
    un avviso nella finestra che l'ha chiesta (`winStartFailed`, `startFailed`);
  - **una volta per processo** anche `iconInit` e `updStartup`: il controllo degli aggiornamenti
    vive nella prima finestra (il riavvio con tutte le finestre: "Aggiornamento automatico"). Le
    misure d'avvio di una finestra nuova partono dal suo thread (`t_winBorn`, `winAgeMs`);
  - **il processo finisce con l'ultima finestra**: `g_winCount` conta le finestre vive o in partenza
    (prima di creare il thread, così il processo non finisce tra la richiesta e la partenza); il
    thread principale, chiusa la sua, aspetta le altre rispondendo ai messaggi e poi fa `saveFlush`
    una volta;
  - **avvio grafico**: l'avvio ibrido (WARP, poi GPU) è solo della prima; le altre disegnano subito
    sul device del processo con una swapchain loro (sopra, "il device è del processo");
  - **liberare alla chiusura** (`winStateFree`): ferma gli osservatori, toglie richieste e risultati
    della finestra dalla coda delle miniature (`thumbsWindowClosed`; quelli in lavorazione su un
    thread non entrano più, `WinLive::closed`), rilascia le code di dimensioni e collegamenti se
    erano sue (`bgQueuesClosed`: le riprende la prossima finestra che si attiva), toglie l'aggancio
    dei dialoghi, libera le texture dei riquadri;
  - poi quello del motore (`coreStateFree`: code delle icone, che mettono `WinLive::closed`,
    caratteri GDI, device, icone della finestra e i suoi stati); dopo, perché contano su `closed`, i
    thread del menu della shell (`shellMenusClose`); infine OLE e gli oggetti di `winStateNew`;
  - **i messaggi rimasti in coda**: `WM_DESTROY` libera per ultimo, dopo `saveFlush`, i `WM_APP_*`
    con un puntatore (`workDrain`; `DestroyWindow` svuota la coda senza liberarli). Il timer
    dei tentativi di profili.txt passa a un'altra finestra (`profilesTimerHandOff`). La prima
    finestra si libera solo se ne restano altre (il riavvio dopo un aggiornamento non legge più `A`:
    `restartKeep`). `fdActivated` è su `WM_ACTIVATE`: tra finestre dello stesso processo
    `WM_ACTIVATEAPP` non arriva;
  - **le finestre vive** (`g_wins` con `g_winsLock`, `winsEach`): una finestra entra appena creata
    ed esce all'inizio di `WM_DESTROY` (`winsRemove`), così un messaggio mandato con il lock preso
    trova la finestra viva e quello rimasto in coda lo libera `workDrain`. Il lock si tiene
    solo per `PostMessage`, che non aspetta;
  - **impostazioni tra le finestre** (`core/settings.cpp` e `settings.cpp`; DESIGN §7, "Più finestre"): barra laterale e
    anteprima (aperte, misure, posizione, sezioni della barra, vista delle cartelle nell'anteprima)
    sono di ogni finestra, segnate in `appSettingsText` accanto alla loro riga; le altre sono di [z]f.
    `settingsSave` manda alle altre finestre solo le righe di [z]f cambiate (`settingsShare`,
    `winsShare`, `WM_APP_SETTINGS`), e solo dopo che impostazioni.txt è letto (prima manderebbe i
    valori predefiniti). Due cambi che si incrociano in due finestre arrivano così tutti e due a
    tutte;
  - **la stessa impostazione in due finestre insieme**: ogni cambio ha un numero d'ordine preso con
    il lock (`g_setSeq`); una riga ricevuta vale solo se è più nuova dell'ultimo cambio fatto qui
    sulla stessa chiave (`A.setSeq`), così finisce uguale in tutte;
  - **chi le riceve** è il motore (`settingsFromOther`, `core/settings.cpp`, da `uiWndProc`): le
    applica con carattere e tema, chiude menu e tooltip aperti e non salva; arrivate prima del file
    le segna tra le chiavi cambiate (`UI.setEarly`), che valgono sopra il file. Una finestra nuova
    riceve, entrando in `g_wins`, le righe cambiate da quando il processo è partito (`g_setShared`):
    un cambio appena fatto può non essere ancora scritto;
  - **quello che si portano dietro le chiavi di [z]f** (`options.cpp`): `appSettingsOtherBefore` si
    segna il prima (voce in vista, colonne, larghezze, dimensione delle cartelle, anteprima
    formattata), `appSettingsOther` rifà voce in vista, colonne nascoste con `colHidden`, layout,
    dimensione delle cartelle e anteprima formattata; il menu si chiude se cambiano le colonne;
    - *Perché un messaggio e non una copia con un lock:* ogni finestra legge le sue impostazioni a
      ogni frame; con una copia del processo il lock si pagherebbe sempre, il messaggio solo quando
      un'impostazione cambia (una volta per finestra, poche righe di testo). Misurato: il messaggio
      passa da `uiWindowProc` (`core/loop.cpp`) come gli altri (registro "messaggio lento", F12), e nelle prove non è mai
      comparso;
    - *Limite noto (Deduzione):* impostazioni.txt lo scrive l'ultima finestra che salva, con le sue
      misure di barra e anteprima. Due finestre che salvano nello stesso istante possono lasciarci
      il valore di prima di un'impostazione di [z]f, finché qualcuno non salva di nuovo;
  - **tema**: colori e fondo delle classi sono del processo; con "Come Windows" tutte le finestre
    sentono il cambio insieme, e `g_themeLock` fa cambiare i colori a una sola. I pennelli del fondo
    sono uno per tema e non si cancellano (un'altra finestra può averne appena letto uno);
  - *Perché puntatori:* MSVC costruisce un oggetto `thread_local` con costruttore in ogni thread del
    processo all'avvio del thread (55 thread in una finestra, quasi tutti della shell e di COM), zig
    al primo uso (`prove\tls-prova.cpp`: 64 thread su 64 con MSVC, 0 con zig e con un puntatore). Un
    thread di lavoro troverebbe una copia vuota senza errori. Le strutture si creano con `new X()`,
    che azzera i campi senza inizializzatore come per uno statico.
  - *`G` senza stringhe:* `Gfx` (`G`, `thread_local` diretto) ha solo puntatori e numeri: una
    stringa nei suoi inizializzatori darebbe a `G` un inizializzatore per thread con MSVC (`??__EG`
    nel `.map`, `LINK=/MAP`).
- **Rendering ibrido** (predefinito, `core/hybrid.cpp`): il primo frame lo disegna WARP, il renderer
  software di Direct3D. Quando WARP è pronto, un thread inizializza la GPU; poi il programma passa
  alla GPU senza sfarfallio: disegna su una seconda finestra figlia posta sotto la prima, aspetta
  che il compositore mostri quel frame, poi rimuove la vecchia. Gli atlanti di glifi e icone si
  copiano dal device WARP, che vive nella RAM, a quello della GPU invece di ricostruirli. Se in quel
  momento si sta usando o trascinando la finestra, il passaggio aspetta un momento tranquillo (al
  massimo 2 s).
- **GPU persa** (driver aggiornato o reimpostato): non si disegna finché un thread non crea un
  device nuovo (GPU, altrimenti WARP); poi glifi e icone si rifanno al primo uso, anteprima e
  miniature tornano dalle copie in RAM. Nel registro: "GPU persa", "GPU ripristinata". Il device
  nuovo è uno per tutte le finestre (sopra, "GPU persa" nello stato della finestra). Nella build di
  prova `ZF_GPU_PERSA=<ms>` fa perdere il device alla finestra che disegna dopo `<ms>` dalla sua
  nascita, una volta per processo, senza reimpostare il driver vero.
- **Ciclo principale:** aspetta il vsync insieme ai messaggi (`MsgWaitForMultipleObjectsEx`),
  quindi un input sveglia subito il ciclo invece di restare in coda dietro a un frame. Senza vsync
  per 100 ms (finestra coperta) si disegna comunque.
- **Testo:** tutto disegnato dalla GPU, con un atlante di glifi rasterizzati da GDI al primo uso.
  Se Windows usa ClearType i glifi hanno tre coperture per pixel, una per subpixel, fuse con lo
  sfondo dallo shader con il dual-source blending (come il testo delle app di Windows);
  altrimenti scala di grigi con lo stesso percorso.
- **Icone e testo in un solo shader:** le icone stanno in un atlante BGRA letto dallo stesso
  shader del testo; le UV con x ≥ 1 indicano l'atlante delle icone.
- **Un buffer di vertici per tutto il frame** (`gfx.cpp`): `quad` e `rrect` scrivono in coda in un
  buffer dinamico di `MAXQ` quadrati (16 384, 2,4 MB). A inizio frame `mapVB` lo mappa con
  `D3D11_MAP_WRITE_DISCARD`; quando la coda si svuota a metà frame (`flushQuads`: un ritaglio,
  l'atlante dei glifi che cambia) si continua nello stesso buffer dopo i quadrati già mandati, con
  `D3D11_MAP_WRITE_NO_OVERWRITE` e `DrawIndexed` dal vertice `base * 4`; di nuovo `DISCARD` solo
  col buffer pieno. Con WARP il disegno è lo stesso.
  - *Perché:* con `DISCARD` a ogni svuotamento il driver dà ogni volta un buffer nuovo, con la GPU
    ancora al lavoro sul vecchio, e ne tiene più d'uno: con un Markdown letto o l'anteprima di una
    cartella la memoria GPU condivisa raddoppiava (16,4 MB).
  - *Misurato* (29/11, RTX 5070 Ti, finestre nuove di z-f-dev, `prove\memoria.ps1`): memoria GPU
    condivisa 8,0 MB con un Markdown letto, 7,9 con l'anteprima di una cartella o col testo
    semplice; memoria privata 76,6 e 75,5 MB. Markdown da 252 KB fatto scorrere a finestra
    ingrandita con F12 aperto: preparazione 0,33 ms (peggiore 0,43), lavoro della GPU 0,04 ms.
- **Tema** (`theme.h`, `core/settings.cpp`):
  - i colori sono una tabella sola, `ZF_COLORS`, con il valore scuro e quello chiaro di ogni
    colore sulla stessa riga; i nomi `C_*` sono variabili che `themeColors` riempie con la colonna
    del tema in uso;
  - `themeApply` sceglie: `tema=scuro` o `chiaro`, oppure `sistema` (predefinito), che legge
    `AppsUseLightTheme` in HKCU. Si applica prima di creare la finestra (il fondo che GDI disegna
    prima di D3D è già giusto), all'arrivo di `impostazioni.txt`, dalle opzioni e a
    `WM_SETTINGCHANGE` "ImmersiveColorSet" (Windows cambia modalità);
  - cambia anche la cornice (`DWMWA_USE_IMMERSIVE_DARK_MODE`), il fondo delle classi di finestra
    e, alla prossima apertura, il menu completo della shell (`SetPreferredAppMode` di uxtheme,
    ForceDark o ForceLight, in `enableDarkMenus`);
  - niente si ridisegna in anticipo: gli atlanti di glifi e icone hanno solo coperture e immagini,
    e il colore lo dà il quad, quindi il frame dopo il cambio è già tutto nel tema nuovo. In F12
    "tema prima della finestra" e "tema: ultima applicazione" (anche quando il tema resta: con
    "Come Windows" è la lettura del registro);
  - all'avvio un tema scelto a mano diverso da quello di Windows arriva con `impostazioni.txt` dopo
    `ShowWindow`, nell'attesa prima del primo frame: per 20–30 ms (finestra visibile a 12–15 ms,
    primo frame a 35–47 ms) fondo GDI e cornice sono dell'altro tema. Non si vede, perché in quei
    millisecondi l'animazione d'apertura di Windows tiene la finestra quasi trasparente
    (`prove\tema-avvio.cpp`, 30/11, `tema=chiaro` e Windows in scuro: i colori letti dallo schermo
    ogni 6 ms passano da ciò che c'è dietro al chiaro senza mai scurirsi);
    - con gli effetti di animazione di Windows spenti è da verificare (`prove\da-verificare.md`; la
      correzione possibile è in `idee.md`);
  - *Misurato* (30/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%, finestra ingrandita 2560×1392,
    Windows in scuro): prima della finestra 0,048 ms (registro, tema uguale); dalle opzioni Scuro
    → Chiaro 0,086–0,095 ms, Chiaro → Come Windows (registro e cambio) 0,102–0,114 ms, Come
    Windows → Scuro (uguale, senza registro) 0,000 ms; frame dopo il cambio 0,21 ms (peggiore
    0,50);
    - `WM_SETTINGCHANGE` "ImmersiveColorSet" mandato alla sola finestra di prova
      (`SendMessageTimeoutW`, Windows non cambiato): 0,058–0,129 ms, tutta lettura del registro;
      `RegGetValueW` sul thread UI quindi non aspetta (HKCU è in memoria). Un cambio vero da Windows
      è quella lettura più il cambio, come Chiaro → Come Windows (deduzione, non misurato).
- **Animazioni:** un solo meccanismo, l'avvicinamento esponenziale con una costante di tempo nota
  (`approach`, `ui::TAU_*`), più le durate fisse `ui::DUR_*`; si ridisegna solo finché qualcosa si
  muove. Quali animazioni ci sono e come si spengono: [`DESIGN.md`](DESIGN.md) §5.
  - un hover che sfuma è una `HoverFade` (`hoverFadeUpdate` una volta per frame, `hoverAlpha` per
    voce), una per elenco o gruppo di glifi: la voce attiva dei pannelli (`PopupMenu::fade`,
    `GT.fade`, passata a `drawPanelItem`, da capo a ogni apertura), i glifi della tendina dei
    profili (`PM.glyphFade`), quelli della barra laterale (`A.sideGlyphFade`). Se le voci si rifanno
    a pannello aperto (ricerca di "Vai a", profili riletti) `hoverFadeMoved` porta la voce attiva al
    suo indice nuovo;
  - misurato (2/12, z-f-dev a 100%, dopo menu, "Vai a", profili e cestino): preparazione del frame
    0,20 ms, peggiore 0,34; la voce del menu entra in ~60 ms ed esce in ~200 ms (pixel letti dallo
    schermo); a riposo 16 ms di CPU in 3 s.
- **Hover col mouse fermo** (`hoverFollowList`, `input.cpp`): a ogni frame, dopo scorrimento e
  layout, ciò che sta sotto il mouse si rilegge dalla sua posizione (`GetCursorPos`), con lo
  stesso codice di `WM_MOUSEMOVE`:
  - nella lista (`listHoverAt`): voce, intestazione di gruppo, voce dell'anteprima, destinazione
    di un collegamento;
  - nell'intestazione delle colonne (`colHeadHoverAt`): bordo, colonna e imbuto del filtro, che
    dopo Esc da un menu o con Ctrl+B e Alt+P resterebbero su una colonna non più sotto il mouse;
  - nella barra laterale (`sideHoverAt`): la voce, il cestino di un preferito, il glifo di una
    voce non raggiungibile;
  - nel testo dell'anteprima: il quadratino di un nodo (`previewNodeHover`), la tabella del
    Markdown con la sua barra (`previewTableHover`).

  Se cambiano, il tooltip in arrivo si chiude, perché era della voce di prima. Un tooltip di gruppo
  aperto si confronta col gruppo che ora sta a quell'indice (`tipGroupFollow`, per valore e non per
  `Listing`, che una ricarica può rifare allo stesso indirizzo): un altro gruppo lo chiude, lo
  stesso con altre voci ne rifà il testo. Non con un tasto del mouse premuto, durante un
  trascinamento o con un menu o un pannello aperti, dove neanche `WM_MOUSEMOVE` lo aggiorna.

  *Misurato* (novembre 2026, Ryzen 9 7900): 0,5 µs a frame per posizione, tasti e cattura; il
  resto è il calcolo di un `WM_MOUSEMOVE`.
- **Icona della finestra:** la classe della finestra registra l'icona generica di Windows;
  `winIconSet` (`core/chrome.cpp`) carica la nostra dopo il primo frame, come `dropRegister`, con
  `LoadImageW` alla misura grande e piccola del DPI della finestra, e la dà con `WM_SETICON`; di
  nuovo a ogni `WM_DPICHANGED`, liberando le vecchie. In F12 "icona della finestra"; oltre
  `LOG_MSG`, "icona della finestra lenta" nel registro.
- **Il file dell'icona** (`app\z-f\z-f.ico`, aspetto in `DESIGN.md`): risorsa dell'exe (`app\z-f\z-f.rc`,
  con l'ID `ZF_ICON` in `app\z-f\risorse.h`, incluso sia dal .rc sia da `messaggi.h`), compilata da `rc`
  in `build.bat` e da zig stesso in `build_zig.bat`. Ci sono le misure di ogni DPI comune fino a
  225% (28 e 56 per 175%, 36 e 72 per 225%), tutte in PNG.
  - la scrive `python strumenti\icona.py z-f` (l'icona è "[f]"; lo script è del motore e disegna
    anche "[t]" per [z]t), uno script Pillow usato una volta come `strumenti\firma.cpp`, che legge i
    due colori da `theme.h` (i valori scuri; Pillow sta nel sito utente di Python, quindi si lancia
    senza `-I`): 16 e 20 px disegnate a pixel, le altre dalla stessa geometria agganciata ai pixel,
    disegnata a 4× e ridotta con una media esatta (BOX: niente aloni scuri);
  - *Perché tutte le misure:* una che manca Windows la ricava riducendone un'altra, con bordi
    sfumati e un alone scuro (le immagini di `prove\icona-misure.cpp`).
  - *Perché PNG:* le sole misure fino a 64 in BMP a 32 bit pesano 45,7 KB. WindowsCodecs.dll non
    si aggiunge, perché la carica comunque la shell.
  - *Misurato* (novembre 2026): il .ico pesa 8,7 KB. La prima decodifica PNG del processo porta
    "icona della finestra" a 2,8 ms (1,6 più della BMP; mediane di 10 avvii alternati,
    `prove\avvio.bat`), dopo il primo frame: il contenuto resta a 52–53 ms. Poi ogni misura costa
    0,06–0,11 ms, come in BMP (`prove\icona-misure.cpp`).

**Perché così.**

- WARP non deve caricare nessun driver, quindi il primo frame non aspetta la GPU, che su un PC di
  prova costa circa 140 ms. Su schermi grandi però WARP da solo sarebbe troppo lento (circa 15 ms
  a frame a 2560×1369, contro 0,2 ms della GPU): per questo poi si passa alla GPU.
- Il thread della GPU parte solo *dopo* che WARP è pronto: caricare le DLL del driver tiene
  occupato il loader lock di Windows, e farlo in parallelo bloccava WARP (misurato: da 25 a
  98 ms).
- L'icona nostra si carica dopo il primo frame: le due `LoadImageW` costano 1,3–2,7 ms e prima di
  `CreateWindowEx` ritardavano tutto l'avvio (1,6–2,8 ms, contro 0,0 dell'icona generica).
- Con la finestra coperta l'attesa del vsync può arrivare a 100 ms: per questo il ciclo aspetta
  vsync e messaggi insieme.
- L'attivazione va dopo il primo frame perché il primo fuoco di una finestra costa a Windows
  14–17 ms (il secondo 0,5 ms): avvia il Text Input Framework del thread (`textinputframework.dll`,
  `CoreMessaging.dll`, `CoreUIComponents.dll`, `wintypes.dll`, `Oleacc.dll`, `OLEAUT32.dll`…), che
  serve a IME, pannello delle emoji e dettatura. Nel registro è il "messaggio lento 0x0006" (a
  volte con dentro `0x0281`, `WM_IME_SETCONTEXT`), in `DefWindowProc`: [z]f non gestisce né
  `WM_ACTIVATE` né `WM_IME_SETCONTEXT`. Caricare prima quelle DLL su un altro thread toglie solo
  circa 3 ms: il resto è l'avvio per thread, che si fa solo sul thread della finestra.
  Disattivare il Text Input Framework per [z]f toglierebbe anche IME ed emoji: no. Le volte lente
  (25–80 ms) sono probabilmente l'attesa di un altro processo di Windows, come TextInputHost, o la
  cache del disco fredda.
- L'hover si ricalcola a ogni frame invece che dopo ogni cosa che sposta la lista (rotellina,
  scorrimento morbido, filtro, ricarica, gruppi, pannelli che si aprono): un punto solo le copre
  tutte, anche quelle che verranno, e un frame si disegna solo quando qualcosa è cambiato.

**Misurato:**

- RTX 5070 Ti: contenuto visibile a 70–81 ms, passaggio alla GPU intorno ai 200 ms;
- GPU persa (simulata): ripristino in 58 ms, di cui 36 sul thread dell'interfaccia;
- memoria (novembre 2026, RTX 5070 Ti, elenco, `prove\memoria.ps1`): una finestra con una scheda
  occupa 70 MB di working set e 84 MB di memoria privata, più 27 MB sulla GPU; con 11 schede
  (System32, SysWOW64, Program Files…) 78 e 88 MB, quindi meno di 1 MB a scheda. Quasi tutto è il
  driver della GPU caricato nel processo: con `--gpu=warp` la stessa finestra sta in 39 MB di
  working set e 22 di privata. Dopo il passaggio alla GPU WARP si scarica (`D3D10Warp.dll` non
  resta tra i moduli);
- memoria, altri casi: una finestra aperta da fuori con `finestre_separate` è una finestra in più
  nello stesso processo (sotto, "una finestra in più"), invece di un processo con il suo driver
  (circa 63 MB di working set e 75 di privata). La griglia aggiunge l'atlante delle miniature (64 MB
  sulla GPU, più 16–49 con l'anteprima di una cartella in Icone) e fino a 96 MB di copie in RAM
  (sezione Miniature);
- memoria di una cartella enorme, in proporzione: WinSxS (30.734 voci, nomi di 95 caratteri in
  media) porta la finestra da 76 a 98–101 MB di privata. Quasi tutto è la lettura (nomi 5,6 MB,
  chiavi 6,2, minuscole 5,6, voci 1,2: sezione "Lettura delle cartelle e lista"); la cache delle
  dimensioni delle cartelle, con 41.000 voci, pesa da 4 a 6 MB (sezione "Dimensione delle
  cartelle");
- un device in più nello stesso processo (3/12/2026, RTX 5070 Ti, driver 32.0.16.2124, monitor a
  175%, swapchain da 1600×1000 pixel fisici; `prove\device-misura.cpp`, un processo nuovo per caso,
  tre prove ciascuno, `prove\memoria.ps1`). Il programma ha solo device, swapchain e un clear, senza
  le risorse di [z]f:
  - A, un device e una finestra: privata 51,9–53,1 MB, GPU dedicata 25,0, 15 thread, 342–348 handle;
    device creato in 143–167 ms (il primo carica il driver), swapchain in 3,4–4,4 ms;
  - B, due device e due finestre: privata 65,3–65,7 MB, GPU dedicata 49,7, 25 thread, 431 handle; il
    secondo device in 33–48 ms, la seconda swapchain in 2,1–2,8 ms;
  - C, un device e due finestre (due swapchain): privata 51,6–53,4 MB, GPU dedicata 37,5, 15 thread,
    349 handle; la seconda swapchain in 1,1–1,8 ms;
  - quindi, per finestra in più: un device suo costa circa 13 MB di privata, 25 MB sulla GPU e 10
    thread (B − A); una swapchain sul device comune solo i suoi due buffer, 12,5 MB sulla GPU (1600
    × 1000 × 4 byte × 2), e niente di privata (C − A).
- il primo frame di una finestra piccola in un processo appena partito (9/12/2026, RTX 5070 Ti,
  `prove\menu-freddo-misura.cpp`, 8 giri alternati, finestra senza cornice 280×420 senza focus,
  fuori dallo schermo, solo un clear e il Present): dalla creazione del processo, con WARP la
  finestra è creata a 14–15 ms, device e swapchain pronti a 32–40 ms e il primo Present a 33–42 ms
  (mediana 38,4); con la GPU device e swapchain a 155–184 ms e il primo Present a 157–207 ms
  (mediana 169,8). Non include lo shader, gli atlanti né le voci;
- stato della finestra `thread_local` contro statico, misurati insieme (3/12/2026, z-f-dev MSVC con
  il controllo `ZF_WIN`, RTX 5070 Ti, 175%; `prove\avvio-confronto.sh -n 15`, cartella utente; la
  build statica con la stessa misura dei frame):
  - statico e `thread_local`: contenuto 39,1 e 39,1 ms, primo fuoco 8,9 e 8,8, icone 63,0 e 64,4;
    frame (CPU, 120 sulla GPU) 0,09 e 0,09 ms di mediana, 0,10 e 0,11 al 90%;
  - memoria, una finestra per build sulla stessa cartella di prova (`prove\memoria.ps1`, dopo 8 s):
    privata 75,3 e 75,4 MB, working set 65,8 e 65,0, GPU dedicata 26,7 e 26,7, thread 55 e 56;
  - creare e chiudere un thread (`prove\tls-prova.cpp`, MSVC, 2000 thread): 55–72 µs con un oggetto
    `thread_local` di 4 KB costruito in ognuno, 55–57 µs con un puntatore.
- valori e code per finestra (fase 2a) contro la fase 1, misurati insieme (3/12/2026, z-f-dev MSVC,
  stessa macchina e cartella; `prove\avvio-confronto.sh -n 20`): contenuto 36,6 e 36,6 ms, primo
  fuoco 8,2 e 8,3, icone 60,9 e 61,1, frame 0,09 e 0,09 ms (0,11 e 0,12 al 90%). Memoria dopo 9 s:
  privata 76,4 e 76,0 MB, GPU dedicata 26,7 e 26,7, thread 52 e 55.
- una finestra in più nello stesso processo (Ctrl+N; 4/12/2026, z-f-dev MSVC, RTX 5070 Ti, 175%,
  cartella di prova con 158 file, `prove\memoria.ps1`):
  - memoria: con una finestra privata 87,1 MB, working set 66,8, GPU dedicata 28,9, 56 thread; con
    due 107,5, 78,1, 57,5 e 77 thread: la seconda costa circa 20–30 MB di privata e 29 sulla GPU,
    invece dei 75 di un processo. Chiusa, GPU, thread e handle tornano come prima; la privata dopo
    1, 10 e 20 aperture e chiusure è 105,9, 123,6 e 116,7 MB. Deduzione: non cresce a ogni finestra,
    la memoria liberata resta al processo (heap e driver la tengono per riusarla);
  - thread del menu completo della shell: chiusa la finestra che li usava, i suoi finiscono (una
    finestra nascosta per thread, contate: 2 con il menu, 1 dopo la chiusura, in tre giri); i thread
    di lavoro di Windows aperti dal menu scendono da soli in circa 40 s (87 → 60);
  - tempi, su 20 aperture e chiusure: "finestra nuova: contenuto" (dalla partenza del suo thread)
    mediana 27,8 ms (26–48); "finestra chiusa: liberata" (`winStateFree`, sul thread della finestra
    che chiude) mediana 8,7 ms (8–14).
- device comune contro un device per finestra, misurati insieme (8/12/2026, z-f-dev MSVC, RTX 5070
  Ti, scala del monitor non letta; `prove\finestre-prova.py scorri`, tre finestre affiancate larghe
  un terzo dello schermo sulla cartella di 200 `.txt`; due giri per build alternati, più uno della
  nuova da solo):
  - memoria (privata, GPU dedicata, thread), una, due e tre finestre: prima 74,6–75,5 / 106,1–106,9
    / 137,3–138,1 MB, 27,3 / 54,3 / 81,3 MB, 54 / 75 / 97 thread; ora 75,1–76,3 / 86,5–87,8 /
    97,6–98,2 MB, 27,3 / 41,8 / 56,3 MB, 54 / 56–57 / 58–59 thread. Ogni finestra in più: prima 31
    MB di privata, 27 sulla GPU e 21 thread, ora 10,4–11,5 MB, 14,5 e 2 thread (la GPU: swapchain,
    buffer dei vertici e atlanti di glifi e icone);
  - "finestra nuova: contenuto": prima 43–58 ms (con "primo Present GPU" di 16–27 ms), ora 8,1–10,1
    ms;
  - due finestre che scorrono insieme per 6 s (rotellina mandata alle due ogni 50 ms, circa 1140
    frame ciascuna): frame (CPU, senza l'attesa) 0,09–0,10 ms di mediana, 0,12 al 90%, 0,19–0,23 al
    99%;
    - attesa del contesto, con il lock preso prima del layout: la seconda ha aspettato in 1063 frame
      su 1148, 0,17 ms al 90%, 0,19 al 99%, 0,32 nel caso peggiore; la prima in 52 frame, al massimo
      0,19 ms;
    - con il lock preso dopo il layout la seconda aspettava in 236–240 frame (0,13 ms al 90%, 0,51
      nel caso peggiore), ma un glifo nuovo poteva aspettare dentro il layout, fuori dalla misura;
  - una volta per giro "Present lento" di 61–85 ms sulla seconda finestra quando lo script la
    ridimensiona; prima, allo stesso punto, 20–25 ms, più il "primo Present GPU" alla nascita.
    Deduzione: il driver prepara la swapchain al primo Present dopo il ridimensionamento invece che
    alla nascita. Durante quel Present il contesto è preso: un'altra finestra che disegnasse
    aspetterebbe (non è successo nelle prove);
  - avvio di una finestra (`prove\avvio-confronto.sh -n 20`, PC fermo per tutta la misura):
    contenuto 48,7 e 47,2 ms, primo fuoco 8,5 e 8,3, icone 78,3 e 75,0, frame 0,09 e 0,09 (0,10 e
    0,10 al 90%). Due confronti con il PC toccato davano da +5 a −7 ms sul contenuto: il rumore;
    WARP con `D3D11_CREATE_DEVICE_SINGLETHREADED` non era più veloce (+5 ms, nello stesso rumore);
  - Ctrl+N a 145 ms dall'avvio ibrido, prima del passaggio alla GPU: la finestra nuova aspetta il
    driver (contenuto a 139 ms dalla sua partenza) e disegna sulla GPU, la prima passa come sempre;
  - GPU persa simulata con due finestre affiancate: "GPU persa" una volta, "GPU ripristinata" in
    tutte e due (4 e 28 ms sul thread dell'interfaccia), tutte e due disegnano, GPU dedicata come
    prima (48,6 MB);
  - `--gpu=warp` e `--gpu=hw`, una finestra: frame 0,11 e 0,08 ms di mediana, privata 23,8 e 74,5
    MB;
  - GPU persa simulata (`ZF_GPU_PERSA=4000`, una finestra): ripristino in 53 ms, di cui 32 sul
    thread dell'interfaccia; poi frame a 0,08 ms e GPU dedicata 26,7 MB come prima (il device
    vecchio liberato).
- avvio che consegna la cartella alla principale ed esce: 11–13 ms, processo compreso (il primo
  58 ms, a disco freddo): è anche il costo in più di una finestra separata, prima del suo avvio.
- l'icona pesa 46 KB nell'exe (1.097.728 byte) e non cambia il contenuto visibile
  (`prove\avvio.bat`, 20 avvii alternati con e senza: mediana 52,9 e 52,5 ms).
- primo fuoco con `prove\ime-avvio.cpp` (una finestra nascosta che prende il fuoco solo nel suo
  thread), 20 processi: 14–17 ms. Attivazione dentro `ShowWindow` e dopo il primo frame a
  confronto (`prove\avvio.bat` con `--prova-avvio`, 16 avvii alternati per build): contenuto
  visibile 74 ms (56–120) e **51 ms** (37–63), primo fuoco 29 ms prima del frame e 11,5 ms dopo,
  in primo piano 16 su 16 in tutte e due. Dentro `ShowWindow` il registro aveva "messaggio lento
  0x0006" in 3 avvii su 91 (25,5, 58,9 e 77,6 ms).

  Con `--prova-avvio` la chiusura subito dopo l'avvio registra "messaggio lento 0x0010" (30–100 ms,
  a volte con dentro "0x0086"): è la chiusura a metà del passaggio WARP → GPU, solo nella prova.

## Lettura delle cartelle e lista

**Come funziona.**

- **Lettura** (`listing.cpp`) su un thread: `FindFirstFileExW` con `FindExInfoBasic` e
  `FIND_FIRST_EX_LARGE_FETCH`. Lo stesso thread prepara i nomi in minuscolo per il filtro e le
  chiavi di ordinamento.
- **Memoria della lista:** nomi, minuscole e chiavi stanno in tre vettori contigui, senza una
  stringa per voce. La lista resta in memoria finché la cartella è aperta, quindi alla fine della
  lettura un vettore con più di `kListSlackMax` (1 MB) di spazio vuoto si restringe (`listTrim`).
  Le chiavi partono da 1,25 token per carattere (di solito ne servono 1,1): la stima basta e la
  copia non serve.
- **Ordinamento naturale** con chiavi precalcolate: ogni nome diventa una volta sola una sequenza
  di token da 16 bit (minuscole, accenti rimossi, numeri confrontati per valore), poi `memcmp`.
  Sostituisce `StrCmpLogicalW` (differenze in "Differenze note rispetto a Explorer").
- **Filtro** mentre si scrive: sottostringa sui nomi già in minuscolo.
- **Lista virtualizzata:** si disegnano solo le voci visibili.
  - **Linee:** Dettagli, Elenco e Icone passano dalle stesse funzioni (`itemRect`, `itemBg`,
    `itemAt`, `gridParts`, `listParts` in `app.cpp`): le voci stanno su *linee* di `perLine` voci
    (una riga in Dettagli, una riga di celle in Icone, una colonna in Elenco) e lo scorrimento va
    lungo l'asse delle linee: `lineLen`, `viewLen`, `tableContentLen` e `scrollOffset` dicono quanto è
    lunga una linea, quanto se ne vede e di quanto si spostano le voci in x o in y. Sono del motore
    (`core/table-rows.cpp`, voce "La tabella"), con gli stessi nomi in `app.cpp` (tranne
    `tableContentLen`);
    - così tastiera, rotellina, barra di scorrimento (orizzontale in Elenco), rettangolo,
      trascinamento e cursore sono un codice solo per le tre viste; il rettangolo tiene il punto di
      partenza in coordinate del contenuto su tutti e due gli assi.
  - **Bordo destro** delle voci: `itemsRight` (`app.h`, `tableItemsRight` del motore), prima della
    barra verticale, e in Elenco, che non ce l'ha, fino al bordo della lista.
  - **Cursore in vista:** quando `layout` cambia la geometria (voci per linea, lunghezza della linea
    o spazio visibile), il cursore che si vedeva resta in vista (`cursorInView`, poi
    `ensureVisible`); se l'utente ha scorso lontano dal cursore, la lista resta dov'è. *Perché in
    `layout`:* le cause sono tante (anteprima, finestra, barra laterale, barra dei tempi) e passano
    tutte da lì.
  - *Perché un livello di zoom e non una vista più una misura:* Ctrl+rotellina attraversa le viste
    in un solo gesto (Dettagli → Elenco → Icone), e la cartella si ricorda con un numero.
  - *Misurato:* la cartella di prova da 904 file in Elenco, frame 0,05–0,10 ms, come Dettagli.
- **Selezione multipla:** la selezione è un flag per voce, quindi resiste a ordinamento, filtro e
  ricariche automatiche, che la ricostruiscono per nome. Il cursore è separato dalla selezione, con
  un'ancora per gli intervalli. Il filtro tiene le voci selezionate che restano visibili; se la
  selezione era di una sola voce, passa al primo risultato.
- **Selezione col rettangolo** (`listmouse.cpp`; comportamento in DESIGN §7, "Rettangolo di
  selezione"):
  - **Selezione:** ogni movimento la ricalcola dalla copia fatta al clic (memset/memcpy più le
    righe toccate). *Misurato:* al massimo 0,01 ms a movimento con 30.734 voci (WinSxS).
  - **Ricarica della stessa cartella** (`listReload`, anche nell'anteprima): `mqReload`, col
    Listing vecchio ancora vivo, rifà per nome la copia e l'ancora, e il rettangolo continua.
  - **`remapByName`** (`app.cpp`), la sola rimappatura per nome (flag di selezione e indici di
    voce), usata da `listReload` (selezione, ancora, cursore, voce in rinomina) e da `mqReload`:
    - le due letture hanno le voci nello stesso ordine e si scorrono insieme: una voce si riconosce
      dal nome che nel Listing vecchio viene al suo posto; le poche fuori posto (aggiunte, o dopo
      voci tolte) si cercano scorrendo il Listing vecchio (indietro solo se qualche voce è stata
      saltata); oltre 8 si usa la tabella dei nomi selezionati, con viste sul Listing vecchio e
      senza copie;
    - *perché:* copiare un nome in una `std::wstring` per ogni voce selezionata e letta costava
      22–28 ms sul thread UI a ogni F5 in WinSxS (il "messaggio lento 0x8001"), e la sola tabella
      per le voci fuori posto 9–12 ms;
    - *misurato* (2/12, `build.bat z-f dev`, misura temporanea intorno a `remapByName`): WinSxS tutta
      selezionata, F5, 1,2–1,3 ms (il messaggio intero 1,9–2,0; lettura 29–31 ms, chiavi 9–9,6,
      ordinamento 4); cartella di prova da 30.000 file tutta selezionata, F5 e file aggiunti in
      testa e in mezzo, uno tolto in mezzo, tre tolti in testa, 20 aggiunti e tolti in fondo
      insieme: 0,7–1,2 ms ognuna.
  - **Punto di partenza:** in coordinate del contenuto, ma segue la sua voce (`MQ.start`, sullo
    spazio vuoto la più vicina, `cellAt`). `mqFollow` lo sposta quanto la sua cella (`itemRect`) a
    ogni `applyFilter` (ricarica, filtro, gruppi, un totale di cartella arrivato:
    `refilterQuiet`) e a ogni `layoutItems` (zoom, finestra, anteprima; cioè a ogni frame, in O(1)
    con l'indice di vista `MQ.startVi`, ricercato solo da `applyFilter` e `mqReload`, che cambiano
    la vista);
    - da una voce su tutti e due gli assi, dallo spazio vuoto solo lungo l'asse delle linee (in
      Icone la voce più vicina che va a capo porterebbe il punto di là dalla riga). Nella ricarica
      `applyFilter` la salta (`MQ.cur` è ancora il Listing vecchio) e la chiama `mqReload` dopo la
      rimappatura;
    - *perché:* con il punto fermo, un file nuovo in cima fa partire il rettangolo dalla voce sopra.
  - **`MQ.cur` è il `Listing::id`** (un numero unico per processo, dato alla creazione), non
    l'indirizzo: un Listing liberato fuori dalla ricarica (navigazione, schede, anteprima) può
    lasciare il suo indirizzo alla cartella dopo, che sarebbe presa per quella del rettangolo. Lo
    stesso per il clic sulla destinazione di un collegamento (`A.linkPressFor`): una ricarica tra
    pressione e rilascio (Download che riceve file) lo porta al Listing nuovo e ritrova la voce
    premuta per nome (`listReload`, con `remapByName`).
  - **Cambio d'asse** (`mqAxisLost`): dallo spazio vuoto, una vista con le linee sull'altro asse
    chiude il rettangolo partito, tenendo la selezione fatta: sull'asse che non segue, l'inizio
    resterebbe nella coordinata della vista di prima, anche fuori dalla lista. Lo controllano
    anche `mqUpdate` e `mqStart`, perché nell'anteprima la vista cambia subito e la geometria al
    frame dopo (`previewZoom`). Il rettangolo solo armato resta armato, così il clic
    sull'intestazione di un gruppo vale ancora, ma non parte più (`mqStart`): riprendere il punto
    premuto nella vista nuova non va, perché `layoutItems` gira prima che `viewRelayout` e
    `pvPaneLayout` fissino lo scorrimento.
  - **Chiuso col tasto premuto:** `MQ.lost` tiene fermi hover e tooltip fino al rilascio.
- **Colonne** (`core/table-cols.cpp` per le colonne qualsiasi, `columns.cpp` per quelle dei
  file): una tabella (`kColDefs`, una `TableColDef` per `COL_*`) dice titolo, tooltip
  dell'ordinamento e dell'imbuto, chiave in `impostazioni.txt`, allineamento, verso del primo
  ordinamento, larghezza predefinita; `kColOrder` l'ordine sullo schermo, `kColYield` quello in cui
  cedono con la finestra stretta; insieme sono `kCols` (`TableCols`), che le funzioni `tableCol*`
  del motore ricevono. Layout, intestazione, celle, bordi, tooltip e menu delle colonne girano su
  queste tabelle: una colonna nuova è una riga lì più il suo testo in `colText`.
  - **Dove stanno i dati:** la geometria è un array per colonna (`colX`, `colWd`, 0 = nascosta) in
    `TableLayout`, che `ListPane` eredita: si scambia con l'anteprima in `paneSwap`. Larghezze
    scelte, colonne mostrate, bordo sotto il mouse e trascinato, imbuto e misure di F12 sono della
    finestra, in `TableWin`, che `App` eredita. Così [z]f continua a scrivere `A.colX`, `A.colW`.
  - **Lo spazio tra due testi** sta nella colonna di sinistra, tranne dopo una allineata a destra
    (Dimensione), dove sta in quella di destra (`tableColStart`, `tableColEnd`).
  - **Restano di [z]f:** quali colonne si vedono (`colWanted`: Questo PC, l'anteprima, Destinazione
    solo con collegamenti), Destinazione che non supera Nome e cede lo spazio quando un'altra
    colonna si allarga (`linkMax`, `colSetWidth`), i bordi dei pannelli con lo stesso gesto
    (`EDGE_SIDE`, `EDGE_PREVIEW`, in `FileEdges`), le etichette per ordinare di Elenco e Icone
    (`sortX`, `sortC`), e dove sta l'intestazione (`colHead`, una `TableHead`).
  - **L'intestazione di Dettagli** la disegna il motore (`tableHeadDraw`): titoli con la freccia,
    imbuto del filtro (sotto il mouse, col suo menu aperto, sulle colonne filtrate), bordo sotto il
    mouse o trascinato. I tre menu (colonne, "Raggruppa per…", filtro) li riempie il motore con il
    tipo di menu e gli id di [z]f (`MENU_HEADER`, `M_COLUMN`…), e [z]f fa ciò che le voci
    cambiano (`menuRun`, `rebuildView`).
  - **Dalla lettura:** Tipo, Data creazione e Attributi: `FindFirstFileExW` dà già la creazione, e
    l'inizio dell'estensione (`Entry::extOff`) si trova sul thread di lettura, nello spazio di
    allineamento della voce; la data di creazione porta la voce da 40 a 48 byte. Le estensioni
    nascoste accorciano solo il testo disegnato (`shownLen`): nomi, filtro e percorsi restano
    interi.
  - **Misurato** con `prove\tabella-misura.cpp` (`confronto.sh`, 5 giri; Ryzen 9 7900, dicembre
    2026): disporre le colonne 0,063 ms ogni 1000 disposizioni, cioè 63 ns l'una; rispetto al
    codice in [z]f, misurato insieme, 6 ns in più, solo quando la lista si ridispone. Adattare una
    colonna e aprire il menu del filtro: uguali entro il rumore.
- **La tabella** (`core/table.h`; le colonne in `core/table-cols.cpp`, voce "Colonne"; le righe
  in `core/table-rows.cpp`, qui sotto):
  ordine, filtro per testo e per colonna, valori di una colonna con i conteggi e gruppi lavorano su
  righe qualsiasi, indicate con il loro indice. Lo stato è `TableState` (ordine, vista, selezione,
  scorrimento, filtri, gruppi, ordinamento), che `TabList` eredita: il codice di [z]f scrive
  `A.view`, `A.colFilter`, e una scheda la scambia intera (`tabSwap`).
  - **La sorgente delle righe è un parametro di template:** `tableSort`, `tableFilterInto`,
    `tableValues`, `tableGroupsBuild` e `tableFilterText` chiedono a una struttura dell'app il
    confronto (`less`), il valore di una riga in una colonna (`bucket`, una `TableBucket`: chiave e
    testo), il testo e l'ordine dei valori, se una colonna è di bit (Attributi: la riga sta in ogni
    suo bit) e quali si raggruppano. In [z]f è `FileRows` (`columns.cpp`), con le voci di un
    `Listing` e il `ColCtx` preparato per le colonne che le si chiedono.
  - *Perché un template e non una funzione per colonna dietro un puntatore:* ordinare 100.000 voci
    chiama il confronto circa 1,7 milioni di volte, e il compilatore lo espande dentro `std::sort`
    come un confronto scritto sul posto; l'alternativa è in `idee.md`.
  - **`FileRows` tiene il puntatore alle voci** (`E`): passando ogni volta da `Listing::e`,
    ordinare 100.000 voci costava circa 2 ms in più. Senza colonne da preparare non legge niente di
    `App`: `sortListing` la usa anche sul thread di lettura.
  - **Misurato** (`prove\tabella-misura.cpp`: la unity build vera, un `Listing` finto di 100.000
    voci, mediana di 20 giri, poi di 5 esecuzioni; Ryzen 9 7900, dicembre 2026): ordinare (`resort`,
    con la vista) per Nome 43,3 ms, Data 20,9, Dimensione 26,6, Tipo 50,4; filtro per nome 1,21, di
    Tipo 2,29, di Data 2,72; valori di Tipo 3,6, di Data 2,69; gruppi per Tipo 3,81, Data 2,93,
    Dimensione 1,72. Rispetto al confronto scritto dentro `sortListing`, misurato insieme: uguale
    entro il rumore, tranne Data (+3%, 0,6 ms).
  - **Le righe** (`core/table-rows.cpp`): selezione, gruppi nella geometria, scorrimento, cursore,
    tastiera per linee, fondo delle voci, cursore che scivola, intestazioni dei gruppi e campo del
    filtro lavorano su `TableState` e su `TableLines`, la geometria a linee di una lista (celle,
    voci per linea, `across`, hover, cursore), che `ListPane` eredita insieme a `TableFilterBar`.
    [z]f le chiama con i nomi di sempre (`lineStep`, `selOnly`, `ensureVisible`… in `app.cpp`,
    una riga ciascuno con `A` e `lines()`), e le usa in tutte e tre le viste: una geometria sola,
    con `perLine` voci per linea ([z]t ne ha sempre una).
    - **`across`** (le linee sono colonne: Elenco) lo rimette `lines()` (`app.h`) dalla vista a
      ogni chiamata, come le parti di [z]f che leggono `listView()`: la vista è della scheda e
      cambia in molti posti (cambio di scheda, `viste.txt`, Ctrl+rotellina, `PaneScope`), mentre
      `TableLines` non passa da `tabSwap`. Le misure delle celle restano quelle di `layoutItems`.
    - **Restano di [z]f:** le parti di una voce (`itemRect`, `itemBg`, `itemAt`, `gridParts`,
      `listParts`), la rinomina, icone e miniature, la rotellina (`listWheel`) e la barra di
      scorrimento. La voce in rinomina più alta della lista (Icone grandi) il motore la porta in
      vista dal fondo chiedendolo con `appRowShowEnd`.
    - **Misurato** con `prove\tabella-misura.cpp` (`confronto.sh`, 7 giri, dicembre 2026), 100.000
      voci e la lista larga 1900 px: Giù da cima a fondo 0,43 ms in Dettagli, 1,19 con i gruppi
      per Tipo; PagGiù 0,68 e 2,5 ms; il cursore portato in vista 17–45 ns; le voci di un frame
      0,09–2,5 µs. Uguali al codice di prima entro il rumore (±7%, come le righe che non
      cambiano). I frame con `--prova-avvio` nelle tre viste, con e senza gruppi per Tipo, 0,05–0,07
      ms.
  - **`TABLE_COLS` è 24** (per le colonne di [z]t); misurato insieme a 16 con `confronto.sh` (7
    giri, dicembre 2026) su 100.000 voci: gruppi per Tipo 2,8 → 3,3 ms, ordinare per Tipo 36,8 →
    39,8, valori di Tipo 2,5 → 2,9, PagGiù da cima a fondo in Dettagli con i gruppi per Tipo 1,31 →
    1,53; il resto entro il rumore, la verifica dà le stesse 163 righe. Con `TABLE_COLS` a 16 lo
    stesso codice è tutto entro il rumore: il costo è delle 8 colonne in più, il punto del codice
    non è cercato.
  - **`tabella-misura.exe verifica`** scrive un'impronta di 163 risultati (ordini in tutte le
    colonne e nei due versi, filtri, valori, testi del filtro, gruppi aperti e chiusi, Questo PC;
    le colonne: geometria, bordi, intestazione, imbuto, larghezze impostate, trascinate e adattate,
    i tre menu; le righe in Dettagli, Elenco e Icone, senza e con gruppi: geometria, voci e
    intestazioni sotto il mouse, frecce e pagine, cursore in vista, selezione con Maiusc e Ctrl):
    due versioni del codice danno le stesse righe se si comportano allo stesso modo.
- **Filtro per colonna** (`columns.cpp` per le chiavi, `core/table.h` per il filtro):
  - **Chiavi:** `colBucket(col, voce, ctx)` dice in quale valore di una colonna sta una voce, con
    una chiave che non dipende dalla lettura (un periodo, un anno, una fascia, un bit d'attributo;
    per Tipo l'estensione come testo, puntata dentro `Listing::lower`). *Perché le chiavi e non le
    etichette:* il confronto per voce resta un bit o un `wcscmp`, e il filtro sopravvive a una
    rilettura della stessa cartella.
  - **Il filtro** (`TableFilter`: le chiavi scelte per colonna e, per ogni colonna, i testi scelti
    in ordine con la loro chiave; in [z]f solo Tipo ha testi, le estensioni) è della lista come
    quello per nome: sta in `App`, si scambia con `TabState` (`tabSwap`) e con `ListPane`
    (`paneSwap`), si azzera in `onListing` e resta con le ricariche, che passano da `applyFilter`.
  - **`tableFilterInto`** applica il filtro per nome e poi quelli delle colonne (`tableMatchInit`
    una volta, `tableMatches` per voce: le chiavi sotto 64 come bit, i testi con la ricerca
    binaria); saltando una colonna dà le voci da contare nel suo menu (`tableValues`), così i
    numeri non cambiano mentre si spunta. Il menu prepara una `FileRows` sola per gli altri filtri
    e per i valori della colonna.
  - **`ColCtx`** prepara una volta per applicazione ciò che serve oltre alla voce: gli inizi dei
    periodi in ora locale come FILETIME UTC (`TzSpecificLocalTimeToSystemTime`, e una tabella
    degli inizi d'anno dal 1980; prima del 1980 si calcola voce per voce) e i totali delle cartelle
    già contati (`dirSizeTotals`);
    - `applyFilter` ne prepara uno solo per filtro e gruppi (`viewCtxCols`: le colonne filtrate e
      quella dei gruppi), nella `FileRows` passata a `tableFilterInto` e a `tableGroupsBuild`: con
      filtro e gruppi per Dimensione i totali si leggono una volta, cioè una presa di `DS.lock` e
      30.732 ricerche in WinSxS invece di due.
  - **Totali che arrivano:** con il filtro per Dimensione un totale può cambiare la vista:
    `onDirSize` arma un timer (al più una volta ogni `DS_REFILTER`, 250 ms) e `refilterQuiet`
    rifiltra senza far scorrere la lista (`viewUsesDirTotals`: anche con i gruppi per Dimensione);
    - le cartelle non ancora contate stanno in "Cartelle", spesso fuori dalla vista:
      `dirSizeQueueCurrent` mette in coda, dopo quelle visibili, anche le cartelle che passano gli
      altri filtri (`tableFilterInto` senza Dimensione), altrimenti non entrerebbero mai;
      accendere o spegnere la dimensione delle cartelle rifiltra prima di rifare la coda;
    - *perché 250 ms e non `WATCH_BATCH`:* in WinSxS un rifiltro con filtro e gruppi per Dimensione
      costa circa 6,4 ms (le ricerche di 30.732 cartelle nella cache dei totali); ogni 50 ms, per
      tutto il conto, sarebbe più del 10% del thread UI, ogni 250 ms circa il 3%. Se non bastasse: i
      totali tenuti per voce nel `Listing`, aggiornati solo per le cartelle arrivate.
  - **Il giorno:** "Oggi", "Ieri"… valgono fino a mezzanotte. Con un filtro o i gruppi per una data
    (`viewUsesDates`) `applyFilter` arma il timer 19 alla prossima mezzanotte locale
    (`dayTimerUpdate`), che rifà la vista con `refilterQuiet` e si riarma; anche `WM_TIMECHANGE` e
    il ritorno dalla sospensione (`WM_POWERBROADCAST`) passano da `onDayChange`. Senza date nella
    vista il timer è spento: a riposo nessun lavoro. Vale per la lista di App (non per l'anteprima
    di una cartella); le altre schede si ricaricano, e quindi si rifiltrano, quando tornano attive.
  - **Il menu resta aperto:** `MenuItem::keep` (voce a spunta): `appMenuExec` cambia la spunta e non
    chiude; il doppio clic su un menu aperto conta come un clic in più (`WM_LBUTTONDBLCLK`).
- **Gruppi** (`core/table.h` per la tabella dei gruppi, `core/table-rows.cpp` per la geometria;
  comportamento in `docs/core/DESIGN.md`, "La tabella"):
  - **Stato:** `A.groupCol` è della cartella (`viste.txt`, terza colonna con la chiave di `kCols`;
    `FolderView::group`), `A.groupClosed` (i valori chiusi, come `TableValue`) della scheda; tutti e
    due si scambiano con `TabState` e `ListPane`, e l'anteprima di una cartella non ha gruppi.
  - **`tableGroupsBuild`**, chiamata da `applyFilter` dopo `tableFilterInto`: `colBucket` per ogni
    voce della vista, i valori contati con `TableTally` (lo stesso contatore del menu del filtro,
    `tableValues`), ordinati con `colValueBefore` (rovesciato se la lista è ordinata per la stessa
    colonna nel verso opposto a quello dei valori, `FileRows::valueDesc`: le date vanno dal più
    recente), poi la vista riordinata per gruppo con un ordinamento stabile per rango in O(n):
    dentro un gruppo resta l'ordinamento della lista;
    - ogni `Group` dice valore, `first` e `n` nella vista (0 se chiuso: le sue voci escono dalla
      vista come col filtro, quindi selezione, Ctrl+A e contatori non le vedono senza codice in
      più), `total` e `at`, l'inizio lungo l'asse.
  - **`A.view` resta di sole voci:** le intestazioni stanno solo nella geometria. *Perché:* indici
    di vista, selezione, cursore, rettangolo, trascinamento e anteprima non cambiano; una voce
    finta per l'intestazione avrebbe chiesto un controllo in ognuno.
  - **Geometria:** `groupsPlace` (in `layoutItems` e dopo `applyFilter`) calcola `at`: in Dettagli e
    Icone un'intestazione alta una riga e le linee del gruppo, in Elenco la prima riga in alto è
    delle intestazioni (`perLine` - 1 voci per colonna) e ogni gruppo comincia una colonna;
    `GROUP_GAP` tra i gruppi. Senza gruppi `A.groups` è vuota e i conti sono quelli della lista
    semplice;
    - le funzioni della lista virtualizzata passano da lì: `itemAlong` (inizio della linea di una
      voce), `itemRect`, `itemAt`, `itemsInSpan` (le voci tra due posizioni lungo
      l'asse, per il disegno e il rettangolo), `groupHeadAt` (intestazione sotto il mouse),
      `cursorInView`, `ensureVisible`, `scrollToItem`; la tastiera per linee con `lineStep` (linea
      accanto, attraverso i gruppi aperti) e `pageStep` (PagSu/PagGiù in pixel).
  - **Clic sull'intestazione** (`groupToggle`): vale al rilascio, come la destinazione di un
    collegamento, e rifiltra con `refilterQuiet`, così la lista non scorre. `A.groupClickAt`: un
    doppio clic non apre la voce che, chiudendo un gruppo in fondo, finisce sotto il mouse.
  - **Misura:** il tempo di `tableGroupsBuild` più `groupsPlace` è `A.groupMs`: riga "gruppi" di F12
    (con il numero di gruppi) e "gruppi lenti" nel registro oltre `LOG_MSG`.
- **Colonne ridimensionabili** (il gesto e l'adattamento in `core/table-cols.cpp`, le parti di
  [z]f in `listmouse.cpp`):
  - **Doppio clic su un bordo:** la colonna si adatta (`tableColFit`) ai testi che la sorgente dà
    (`FileRows::fitTexts`), senza formattare ogni voce: le date hanno tutte la stessa forma, per
    le dimensioni basta il valore più grande di ogni unità (misurato con le cifre più larghe,
    `digitsWidth`), Tipo e Attributi si misurano una volta per estensione e per combinazione di
    lettere.
  - *Perché i testi da misurare e non il testo di ogni riga:* con 100.000 voci sarebbero 100.000
    date da formattare; [z]t, con qualche centinaio di righe, li darà tutti.
  - **Trascinamento:** le larghezze valgono per tutte le cartelle e si salvano al rilascio in
    `impostazioni.txt`. Dallo stesso gesto (`tableDragStart`/`Move`/`End`, template su
    `FileEdges`) passano i bordi della barra laterale e dell'anteprima.
- **Aggiornamento in tempo reale** (`watch.cpp`):
  - **Osservatore:** un thread osserva la cartella con `ReadDirectoryChangesW`. Le notifiche si
    raggruppano (al massimo una ricarica ogni `WATCH_BATCH`, 50 ms) e la cartella si rilegge in
    background, conservando selezione, scroll e filtro. Lo stesso thread osserva anche la cartella
    superiore: se la cartella corrente viene rinominata o spostata la segue
    (`GetFinalPathNameByHandleW`); se viene eliminata o finisce nel Cestino, risale di un livello.
    Aprire e chiudere le cartelle osservate lo fa il thread.
  - **Timer dei riquadri:** il 3 (lista) e il 17 (anteprima) sono uno per la finestra: una notifica
    li arma solo se nessun altro riquadro aspetta già (`panesWatchPending`), così nessuno aspetta
    più di `WATCH_BATCH`. Su NTFS locale la cartella sopra non si rinomina finché gli handle sono
    aperti: il suo percorso vero non cambia sotto l'osservatore.
  - **Sottocartelle appena scritte:** NTFS tiene nella cartella sopra una copia delle date di ogni
    sottocartella e la aggiorna solo al primo accesso dopo una scrittura dentro. Aprendo una
    cartella, la lettura delle sottocartelle (dimensioni, anteprima) fa quell'accesso e arriva
    "modificato": di solito la rilettura porta la data vera, che la lettura aveva indietro; a volte
    era già giusta. L'ora dell'ultimo accesso da sola non dà notifiche (`prove\accesso-prova.cpp`).
    - Non si filtra: un filtro sull'ora perde la compressione, che cambia un attributo senza
      spostare l'ora di cambio; il confronto con la lista risparmierebbe solo le date già giuste.
    - *Misurato* (4/12): cartella di `prove\cartella.sh`, 2 notifiche su 2 con la data indietro;
      nella prova, 1 su 3 uguale.
  - **Unità collegate e subst:** `GetFinalPathNameByHandleW` dà il percorso vero
    (`\\server\condivisione\…` per una `Z:` collegata, la cartella sostituita per una `subst`). Il
    thread ricava le due radici, quella vera e quella mostrata, dalle cartelle uguali in fondo ai
    due percorsi della cartella sopra (`pathRoots`, dopo aver armato le letture: in rete è una
    domanda al server), e il percorso dopo uno spostamento riprende la radice mostrata
    (`pathShown`). *Perché:* altrimenti la lista passerebbe a `\\server\…` e una rinomina di sole
    maiuscole avrebbe l'avviso di uno spostamento.
  - **Radici incerte:** se gli ultimi nomi dei due percorsi della cartella sopra differiscono (una
    radice collegata, una giunzione, o la cartella sopra rinominata in quell'istante) si controlla
    che il percorso mostrato apra ancora la stessa cartella (`sameDir`, id del file; se il server
    non lo dà, le radici restano); se no niente radici.
  - **Giunzioni:** aperta una giunzione (`…\Documenti` → `D:\Documenti`), l'handle è della
    destinazione, che rinominando la giunzione non si muove. Se dopo una rinomina nella cartella
    sopra il percorso vero non sta più lì, la lista segue il nome nuovo nella cartella sopra. Si
    guarda la cartella, non il nome: il nome nuovo può essere quello della destinazione, e una
    notifica può dare il nome breve (8.3). Non coperta: una giunzione verso una cartella della
    stessa cartella sopra.
  - **Sole maiuscole:** una rinomina che cambia solo le maiuscole si segue allo stesso modo (i
    confronti di `onDirMoved` e del titolo distinguono le maiuscole), ma senza avviso; l'avviso
    confronta il percorso nuovo con l'ultimo seguito (`A.watchPath`), non con `A.cur`, che con A →
    A0 → A prima della rilettura è ancora A.
  - **Eventi:** quelli degli osservatori (stop, e per la lista il confronto) nascono in coppia da
    `eventPair`, una copia al thread e una alla finestra.
  - **Rete che cade:** una rilettura che fallisce perché la condivisione non si apre (`netBlocked`:
    il thread perde la cartella e chiede la rilettura) non vuol dire che la cartella non c'è: la
    lista resta, la voce di rete lo dice (`listErrNotice` → `sideNetResult`) e F5 riprova; gli
    altri errori passano da `folderGone`.
  - **Durante l'apertura di un'altra cartella** (`A.loading`) la cartella aperta non si rilegge, ma
    lo segnano (`refreshAgain`) un cambiamento arrivato intanto, una ricarica scartata dalla
    navigazione, una voce attesa chiesta intanto (`listSelectNow`) o una scheda tornata attiva a
    metà caricamento (non osservata mentre non lo era);
    - se la cartella nuova non si apre (`onListing`, ramo d'errore) si rilegge quella in cui si
      resta, salvo che fosse proprio lei a non aprirsi per la rete (un secondo avviso uguale). La
      scheda tornata attiva a metà caricamento riprende a osservare la cartella in cui è, come ogni
      navigazione;
    - *perché:* senza, quei cambiamenti andrebbero persi, e con loro la voce attesa di una Nuova
      cartella, che aprirebbe la rinomina a un cambiamento molto più tardi.
  - **Timer 3 dopo un'apertura riuscita:** `onListing` spegne il timer 3 (`WATCH_BATCH`) armato da
    un cambiamento della cartella lasciata, che scattando dopo rileggerebbe quella appena arrivata
    (una lettura in più per navigazione, in quella finestra di 50 ms), e azzera `refreshAgain`;
    - non se l'ultima notifica (`A.changeLast`) è arrivata dopo la partenza della lettura
      (`A.loadStart`) e la cartella aperta è legata a quella osservata (la stessa riaperta, quella
      spostata `A.movedTo`, una sua sottocartella, la cartella sopra): la notifica può dire un
      cambiamento che la lettura non ha visto. Allora il timer resta e, se è già scattato durante la
      lettura (`refreshAgain`), si rilegge dopo `startWatch`, insieme alla rilettura della voce
      attesa (una sola);
    - una cartella che non c'entra non si rilegge anche se quella lasciata cambia di continuo. Lo
      stesso timer lo spengono (`watchTimerStop`) il cambio di scheda e il ramo d'errore, che
      rileggono subito: altrimenti leggerebbero due volte.
  - **La cartella osservata spostata o eliminata durante un'apertura** (`onDirMoved`):
    - conta come una notifica (`changeLast`, `refreshAgain`): se si stava aprendo la cartella sopra
      (Backspace), la sua lettura poteva avere il nome vecchio e si rilegge. Non se si apre proprio
      lei o una cartella dentro di lei: lì `onListing` cambia solo il percorso (sotto);
    - non fa partire una navigazione, che cambierebbe `A.gen` e scarterebbe la lettura in corso
      ("caricamento…" senza fine), o sostituirebbe la cartella chiesta con quella sopra. Il
      percorso nuovo si segna (`A.movedTo`, nel guscio della scheda se la si lascia a metà
      caricamento: `TabState::pendingMoved`) e, se si resta qui, il ramo d'errore di `onListing`
      la rilegge lì con "Cartella spostata in …" se l'errore non ha già un suo avviso (se l'altra
      si apre, è il percorso che va in Indietro); se è sparita, la rilettura (`refreshAgain`)
      porta a `folderGone`;
    - a ogni spostamento seguito l'osservatore riparte subito dove è andata la cartella
      (`startWatch(n)` in `onDirMoved`, durante un'apertura e no): guardando il nome vecchio nella
      cartella sopra di prima, un secondo spostamento non arriverebbe;
    - se si apriva proprio la cartella spostata o una cartella dentro di lei e la lettura è
      riuscita (finita prima dello spostamento), le voci valgono ancora: `onListing` cambia solo il
      percorso della lettura (anche `zipLen`) prima che diventi `A.cur`, con "Cartella spostata in
      …", così titolo, "Vai a", F5 e le schede usano quello nuovo; i cambiamenti dopo la lettura li
      dice il confronto della data dell'osservatore (sotto). Di solito non succede: con la
      cartella aperta da una lettura, o osservata dall'anteprima, Windows rifiuta di rinominare
      quelle che la contengono;
    - finita nel Cestino, ferma l'osservatore: riaprendo lo stesso percorso, ricreato intanto,
      l'osservatore guarderebbe la cartella nel Cestino (`watchingPath`, sotto).
  - **Avvisi durante un'apertura:** un `notice` ricorda la sua generazione (`A.noticeGen`) e resta
    quando quella cartella arriva (DESIGN §7, "Avvisi").
- **Cambiamenti tra la lettura e l'osservatore:**
  - **Il buco:** l'osservatore della cartella nuova parte in `onListing`, dopo la lettura, e il suo
    primo `ReadDirectoryChangesW` arriva dopo l'apertura della cartella sul suo thread (in rete
    anche secondi). Una voce creata, rinominata o tolta in quel buco, o durante la lettura dopo la
    prima voce, non arriverebbe finché non cambia altro.
  - **Il confronto delle date:** la lettura ricorda la data di modifica della cartella dalla voce
    "." (`Listing::dirTime`, gratis: è la prima voce di `FindFirstFileExW`; 0 nella radice di
    un'unità, che non ha ".", e negli zip), e la passa all'osservatore (`watchCheck`): appena
    pronto, l'osservatore la confronta con quella del suo handle (`GetFileInformationByHandleEx`,
    `FileBasicInfo`); diverse, manda `WATCH_MISSED`, che vale come una notifica (una rilettura);
    - il confronto si chiede con un evento dell'osservatore (come lo stop, ognuno chiude la sua
      copia), con data e generazione in due `LONG64` scritti con `Interlocked`: così vale anche per
      un osservatore già avviato, senza riavviarlo. Non vede i file che cambiano solo dentro
      (dimensione, data), che di solito continuano a cambiare e avvisano.
  - **File system:** `prove\osservatore-prova.cpp` controlla che "." e handle diano la stessa data
    e che creare, rinominare (anche solo le maiuscole) ed eliminare la cambino; passa su NTFS, la
    rete e FAT sono in `prove\da-verificare.md`. Se su un file system le due date non coincidono,
    costa una rilettura per apertura: F12 conta i `WATCH_MISSED` ("cambiamenti prima
    dell'osservatore").
  - **`watchingPath`:** un osservatore che guarda già la cartella letta non riparte mai, né in
    `onListing` né nella rilettura: riavviarlo scarterebbe le sue notifiche in coda (un file appena
    creato, un secondo spostamento appena visto) e riaprirebbe la cartella. Se era partito senza
    una lettura (cambio di scheda, F5 dopo un osservatore perso, spostamento seguito: `startWatch`
    senza `from`), la lettura che arriva gli chiede il confronto (`A.watchChecked`); se era partito
    da una lettura, ha visto tutto da allora.
  - *Misurato:* il confronto, sul thread dell'osservatore, 1,38 µs (media di 1000 letture della
    data dall'handle, `prove\osservatore-prova.cpp`, NTFS, 3/12); dal `WATCH_MISSED` allo schermo è
    una rilettura come le altre (F12, "ultima ricarica").
- **`ZF_LETTURA_LENTA`** (solo z-f-dev): la variabile d'ambiente `ZF_LETTURA_LENTA=<ms>` allunga ogni
  lettura di una cartella dopo l'ultima voce (`enumFindFirst`), come una rete lenta, per provare
  ciò che succede tra la lettura e `onListing`.
- **Una voce attesa durante un'apertura** (`listSelectNow`) segna anche `A.changeLast`, come una
  notifica: se arriva la stessa cartella la si rilegge (`late`). *Perché:* in una cartella senza
  osservatore, una rinomina che cambia solo le maiuscole durante una riapertura lascerebbe il nome
  vecchio: la voce attesa si trova senza badare alle maiuscole, e nessuna notifica chiederebbe la
  rilettura.

**Perché così.**

- Provata anche `GetFileInformationByHandleEx` con un buffer da 1 MB: nessun guadagno misurabile,
  quindi è stata tolta.
- Il filtro non usa `StrStrIW`: su 30.000 nomi lunghi costava circa 100 ms a ogni tasto.
- Il watcher apre e chiude le cartelle sul suo thread perché `CreateFileW` e la chiusura possono
  aspettare fino a 2 s su una condivisione di rete.

**Misurato:**

- filtro 0,4 ms su 30.000 nomi; ordinamento di 30.000 nomi 4,3 ms (MSVC);
- con le colonne nuove (WinSxS, 30.734 voci, tutte le colonne visibili): lettura 19,2 ms, chiavi
  8,9 ms, ordinamento per Attributi 5,7 ms e per Data creazione 5,3 ms; preparazione del frame
  0,49 ms (peggiore 0,64); adattamento di Tipo al contenuto 0,22 ms;
- adattamento di una colonna 0,11 ms con 30.734 voci (WinSxS);
- filtro per colonna su WinSxS (30.734 voci, 30.732 cartelle), MSVC, prima apertura del menu con i
  conteggi e filtro applicato (F12: "menu del filtro di una colonna", "filtro"): Tipo 0,3 e
  0,1 ms; Data modifica 0,7 e 0,5 ms; Dimensione, con i totali delle cartelle, 8,0 e 6,6 ms (quasi
  tutto ricerche nella cache dei totali: `dsEachDir` continua l'hash della cartella invece di
  costruire ogni percorso);
- con filtro e gruppi per Dimensione insieme, mentre si contano le cartelle (tutte le fasce scelte,
  vista intera, mediana di circa 13 rifiltri per giro, due giri alternati, copie strumentate col
  registro): filtro 6,1–6,5 ms e gruppi 0,2 ms;
- gruppi su WinSxS (30.734 voci), MSVC, finestra ingrandita (F12, "gruppi": tabella,
  riordino della vista e `groupsPlace`): Tipo 0,79 ms (3 gruppi), Data modifica 0,95, Data creazione
  0,69–1,02 (5 gruppi); Dimensione, con i totali delle cartelle, 7,6 ms, per le stesse ricerche
  nella cache dei totali del filtro: ora le fa `applyFilter` una volta, quindi in F12 stanno nella
  riga "filtro". Preparazione del frame mentre si scorre, raggruppata per Data
  creazione: Dettagli 0,23 ms, Elenco 0,58 (0,44 senza gruppi), Icone medie 0,23 (0,28 senza);
- aggiornamento in tempo reale: circa 54 ms dalla notifica allo schermo; con 1000 file spostati in
  12 s, 272 ricariche e nessun file perso.

## Schede

**Come funziona** (`tabs.cpp`).

- Ogni scheda conserva cartella, selezione, scroll, filtro, ordinamento e cronologia avanti e
  indietro. Un passo della cronologia (`HistStep`) è la cartella e il nome della voce sotto il
  cursore lasciandola (`onListing`); Indietro e Avanti lo passano a `navigate` come voce da
  ritrovare per nome, come la sottocartella da cui si sale. Lo stato della scheda attiva vive nei campi di sempre, quindi il resto del codice non
  sa nulla delle schede: cambiare scheda scambia quei campi con quelli salvati (O(1), nessuna
  copia).
- I 16 campi della lista che sono anche della scheda (cartella, voci, selezione, scorrimento,
  filtri, gruppi, ordinamento, vista) stanno in una base comune, `TabList`, di `ListPane` e di
  `TabState`: `tabSwap` scambia la base in una riga, più la cronologia (`back`, `fwd`), che in `App`
  è della navigazione (`ListNav`). Un campo nuovo della scheda va in `TabList` e si scambia da solo.
- Solo la scheda attiva di ogni riquadro è osservata dal suo watcher; quando una scheda torna attiva
  si ricarica in background, e una scheda lasciata a metà caricamento riprende quando ci si torna.
  Le schede aperte in background dalla stessa scheda si accodano in ordine, come nei browser.
- **Riapertura all'avvio** (opzione `riapri_schede`, spenta di solito):
  - **Il file** (la sessione; comportamento in DESIGN §7, "Finestre riaperte"): il processo
    principale tiene in `%APPDATA%\z-f\schede.txt` tutte le sue finestre mentre si lavora, con
    l'opzione accesa o spenta. Formato (`winsSerialize`, lo stesso di `riavvio-<pid>.txt`): le
    schede della prima finestra (la principale, se è ancora aperta), poi ogni altra dopo la sua riga
    `finestra=<posto>` (`placeText`). Per finestra: `profilo=<nome>` se c'è un profilo in uso, la
    scheda attiva e, per ogni scheda, cartella e voce selezionata (`tabsSerialize`), anche delle
    schede mai aperte. Finché il processo vive la prima riga è `aperto=<pid>,<nascita>` (l'ora di
    creazione del processo, `procCreated`: un PID si riusa).
  - **Più riquadri** (formato in testa alla sezione di `tabs.cpp`, "riapertura delle schede"): una
    finestra con più riquadri scrive al posto delle sole schede `riquadri=<albero>` (pre-ordine: `R`
    un riquadro, `A<n>` due affiancati, `S<n>` uno sopra l'altro, `n` per mille per il primo figlio:
    `paneTreeText`), `riquadro_attivo=<n>` e un blocco `riquadro=<n>` per riquadro, nell'ordine in
    cui si leggono, ognuno con le quattro righe della sua anteprima (`panePrevText`, in
    `settings.cpp`, le stesse chiavi di `impostazioni.txt`), `attiva=` e `scheda=`. Un riquadro solo
    si scrive come prima, così una versione di prima legge il file.
    - **Lettura** (`layoutParse`, `savedTreeParse`): produce un `SavedLayout` (`app.h`). Un albero
      che non torna con i blocchi (foglie e blocchi diversi, un blocco senza schede, token che non
      si capiscono, più di `kSavedPanesMax` = 64 riquadri) non perde le schede, dei blocchi fino a
      `kSavedBlocksMax` = 256: vanno in un riquadro solo, e il riquadro attivo conta ancora per la
      scheda attiva. Le righe prima di ogni `riquadro=` sono del primo riquadro, quindi un file di
      prima è un riquadro solo.
    - **Riaprire** (`panesRestore`, `panes.cpp`, con `PR_REPLACE`: finestra appena nata senza
      cartella; `PR_ADD`: con una cartella in arrivo, che resta nel riquadro attivo salvato dopo le
      sue schede; `PR_APPLY`: un profilo in una finestra che c'è): il riquadro che c'è prende schede
      (`tabsRestore`/`tabsReplace`) e anteprima del riquadro attivo salvato, gli altri nascono con
      `paneNewFrom` e l'anteprima dei loro blocchi, l'albero si ricostruisce dai nodi (`PaneNode`),
      `panesFit` allarga la finestra non ingrandita ai minimi dei riquadri, e le schede di ogni
      altro riquadro si aprono dentro un suo `PaneOn` (`tabsRestore` con le schede in attesa e la
      scheda attiva che naviga).
    - **L'anteprima del riquadro che c'è** va nelle righe di `impostazioni.txt`, in fondo, sul
      thread veloce dell'avvio (`startPrev`, `sideFastRun`): sono quelle che `onSideLoaded`
      applica, e così coprono quelle del file. Con `PR_APPLY` la applica `profilePreview`, che apre
      e chiude con i suoi effetti.
    - **Il ripiego sulla cartella utente** (`onListing`, cartella iniziale che non si apre) è del
      riquadro (`PaneState::fellBack`, che una lettura riuscita azzera): ognuno dei riquadri
      riaperti, e ogni scheda in attesa aperta dopo, può avere la sua cartella sparita.
    - **Quando si scrive** anche per il bordo trascinato (`paneDragEnd`, doppio clic sul bordo) e
      per ogni `settingsSave` (apertura, posizione e misure dell'anteprima, che sta nel blocco di
      ogni riquadro).
    - *Misurato* (9/12/2026, z-f-dev MSVC): il testo di una finestra con 3 riquadri (`tabsSaveText`)
      0,02–0,03 ms; ricreare 3 riquadri (`panesRestore`, "riquadri: riaperti" nel registro) 0,21 ms
      sul thread UI, senza le letture, che partono su thread come una cartella aperta. Nel registro
      il testo solo se supera `LOG_MSG` ("sessione: testo lento").
  - **Quando si scrive:** `sessionTouch` (cartella o scheda attiva cambiata in `updateTitle`, scheda
    aperta o chiusa, schede riaperte, profilo salvato o tolto, finestra spostata anche con la
    tastiera, ridimensionata, ingrandita) arma il timer 23 (`SESSION_SAVE_DELAY`, 1 s): una serie di
    cambi fa una scrittura sola, e il testo uguale all'ultimo non si scrive.
  - **Chi aspetta:** una finestra entra nel file solo dopo aver creato il suo device (`A.sessionOn`,
    `winRun`): una che non parte non lascia un falso crash. Finché la principale non ha letto il
    file (`g_sessionStartWait`, da `sideStartFast` a `onStartTabs`, o finché il messaggio non
    arriva) il timer non scrive: resta e riprova. Le chiusure (`sessionLeave`, `sessionEnd`)
    scrivono comunque.
  - **Le parti del processo:** la tabella delle finestre (`g_session`) con `g_sessionLock`;
    `saveDataAsync` si chiama dentro il lock, così le versioni di due finestre vanno in coda
    nell'ordine giusto. Salva solo il processo principale (`g_sessionProc`): non quelli aperti con
    un'opzione `--` o diventati un processo a sé per la risposta 2 di una versione di prima
    (`FWD_NEW`), salvo il principale riaperto dopo un aggiornamento (`--principale`).
  - **Chiusura** (`sessionLeave`, in `WM_DESTROY` dopo `winsClosing`): una finestra che chiude esce
    dal file; l'ultima che si vedeva ci resta e lo riscrive senza `aperto=` (lo scrive `saveFlush`
    prima di liberare il mutex); una che chiude insieme a lei ne esce dopo, sempre senza la riga.
  - **Finestre nascoste in attesa** (`closeDeferred`, `winHidden`, `SessionWin::hidden`): non
    contano come visibili; la sessione finisce con l'ultima che si vedeva, e con più nascoste resta
    l'ultima chiusa (`hideSeq`), non la prima che finisce. Quella che finisce dopo non cambia il
    file. Se una nascosta torna visibile (una cartella da fuori, `sessionReshown`) o ne parte una
    nuova (`sessionOnTimer`, quando `sessionUpdateLocked` aggiunge la voce) il file torna con
    `aperto=` e senza le finestre già finite (`sessionDropDeadLocked`).
  - **Una finestra che parte mentre un'altra chiude:** quella che esce senza altre nel file resta
    come `gone` finché una nuova non entra (`sessionUpdateLocked` la toglie): se la nuova non parte
    (Direct3D, `CreateWindowEx`: `sessionAbandon`) il file ha ancora le finestre di prima, con
    l'uscita pulita; una prima finestra che non è mai partita non riscrive il file.
  - **`WM_ENDSESSION`** (`sessionEnd`): Windows si spegne, il file resta con tutte le finestre e
    senza la riga, non è un crash. Se il processo continua (`ENDSESSION_CLOSEAPP`) un salvataggio
    dopo `SESSION_END_GRACE` rimette la riga (`sessionOnTimer`).
  - **Finestre del riavvio non ancora aperte:** sono nel file dall'avvio (`sessionAddRest`, voci con
    `hwnd` nullo); la prima finestra nuova non principale ne prende il posto. Il primo salvataggio
    dopo un aggiornamento o un crash non perde le altre finestre mentre aspettano la GPU.
  - **Lettura che non riesce:** un `schede.txt` che c'è ma non si apre (antivirus, un altro processo
    che lo rinomina) si riprova `SAVE_TRIES` volte (`sideFastRun`, come `profili.txt`); senza il
    file non si aspetta.
  - **Riavvio dopo un aggiornamento** (`A.restartOnExit`): nessuna finestra esce e la riga resta. Il
    processo nuovo legge `riavvio-<pid>.txt` e riscrive `schede.txt` al primo salvataggio; se non
    parte, l'avvio dopo riapre tutte le finestre come dopo un crash.
  - **Lettura:** all'avvio senza cartella la prima lettura aspetta il thread veloce della barra
    laterale, che subito dopo `impostazioni.txt` legge sempre `schede.txt` (nella finestra
    principale) e lo consegna (`WM_APP_START`), con le righe solo se sono da riaprire
    (`sessionStartLines`, sotto) o se `riapri_schede` è acceso.
  - **`sessionStartLines`** guarda il processo della prima riga (vivo: `GetExitCodeProcess` dà
    `STILL_ACTIVE` e l'ora di nascita è la stessa; un processo finito di cui la segnalazione degli
    errori di Windows tiene un handle non conta):
    - `aperto=` di un processo che non c'è più: crash (`StartTabs::crashed`), si riaprono tutte, con
      l'avviso;
    - `riaperto=` di un processo che non c'è più: è caduto riaprendole (una cartella che fa cadere
      [z]f), non si riaprono, con un altro avviso;
    - un processo ancora vivo: una sessione in corso (un secondo processo principale, quando la
      consegna della cartella non è riuscita), non si riapre niente e questo processo non salva
      (`StartTabs::otherLive`, che spegne `g_sessionProc`).
  - **Dopo un crash** `onStartTabs`, prima di aprire le cartelle e solo con il device, scrive
    `riaperto=` con le finestre di prima, e ogni finestra del processo lo tiene fino a
    `SESSION_REOPEN_GRACE` (10 s, `g_sessionReopenUntil`); ognuna aperta in quel tempo arma il timer
    24 (`sessionReopenArm`) e allora salva subito (non dopo il secondo di `sessionTouch`), così il
    file torna `aperto=` anche se la principale è stata chiusa prima.
  - **Riapertura:** `onStartTabs` toglie i blocchi `finestra=` (le altre finestre, aperte dopo il
    primo frame da `restartOpenRest`, come dopo un aggiornamento) e `tabsRestore` apre la scheda
    attiva; le altre restano in attesa come quelle aperte in background. Avviando [z]f su una
    cartella, le schede riaperte vanno prima e quella cartella resta attiva (senza doppioni). Lo
    `schede.txt` di prima (una finestra, senza segno) si legge uguale.
  - *Misurato* (5/12/2026, z-f-dev MSVC): una sessione con due finestre riaperte dopo una chiusura
    forzata, una chiusa e poi l'altra, 4 scritture; avvio e chiusura di una finestra sola, 2. Il
    numero va nel registro alla chiusura ("sessione: scritture", nel codice). Non misurato: la
    lettura di `schede.txt` all'avvio con l'opzione spenta (`--prova-avvio` è un processo a sé, che
    non lo legge).
- **Profili** (`profiles.cpp`; comportamento in DESIGN §7, "Profili"): per ogni finestra del
  processo il suo posto (`finestra=<posto>`, `placeText`), le righe dell'anteprima di
  `impostazioni.txt` (`anteprima`, `anteprima_posizione`, `anteprima_larghezza`,
  `anteprima_altezza`), le cinque della finestra (`winPrevText`: `barra_laterale`,
  `barra_laterale_larghezza`, `preferiti_aperti`, `unita_aperte`, `anteprima_vista`, scritte nel
  blocco del riquadro attivo e lette da `panePrevLine`/`winPrevKey`, che per profili, `schede.txt` e
  riavvio sono le stesse righe dell'anteprima) e quelle di `tabsSerialize`, salvate con un nome.
  Senza le cinque righe (file di prima) restano quelle della finestra, all'avvio `impostazioni.txt`;
  `startPrev` le mette dopo di esso anche per un riquadro solo.
  - In `impostazioni.txt` le due della barra le scrive e le legge il motore: `appSettingsText`
    scrive le altre tre con `winPrevText(false)`.
  - **Il file** `profili.txt`: un blocco per profilo che comincia con `profilo=<nome>`, poi le
    finestre (`profWins`), ognuna dalla sua riga `finestra=`: prima quella che ha salvato, poi le
    altre dall'alto in basso (`profOthers`, `FindWindowExW` le dà nell'ordine dello schermo). Le
    righe prima di ogni `finestra=` sono una finestra senza posto: così si leggono i profili fino
    alla 1.0.0-beta.12. Un blocco senza nome, senza schede o con un nome già visto si salta;
    - le righe di una finestra sono quelle di `tabsSerialize(true)` (`profileCapture`): con più
      riquadri `riquadri=`, `riquadro_attivo=` e un blocco per riquadro, ognuno con la sua anteprima
      (`profilesParse` le tiene con `profPaneLine`); con un riquadro solo l'anteprima e le schede
      come prima. `profSplitPrev` separa le righe di anteprima della prima finestra solo se stanno
      prima di `riquadri=`: quelle dei blocchi restano ai loro riquadri (`startPrev`,
      `panesRestore`);
    - una versione fino alla 1.0.0-beta.12 ancora aperta in un altro processo salta le righe
      `finestra=`: se salva o elimina un profilo, riscrive quelli a più finestre come una finestra
      sola con le schede di tutte. Accettato: due versioni aperte insieme durano fino al riavvio
      dell'aggiornamento.
  - **Le finestre di un profilo** (`profOthers`): quelle vive del processo, senza quelle nascoste
    (chiuse in attesa della fine di una copia, `closeDeferred`) e senza quelle che aspettano ancora
    le schede da riaprire (`WinLive::starting`, da `winRun` a `onStartTabs`). I messaggi alle altre
    finestre partono con il lock delle finestre (`profPost`, con `winsEach`): una che chiude o li
    rifiuta o li trova in coda e li libera `workDrain`.
  - **Salvare** (`profileSave`): la finestra prende la sua parte (`profileCapture`) e la chiede alle
    altre con `WM_APP_PROFGATHER` (un `ProfGather` comune, con un posto per parte e il contatore
    `left`); ognuna la prepara sul suo thread e scala il contatore (`profGatherPart`); l'ultima
    manda l'esito a chi salva (`PROF_GATHERED`), che scrive (`profileSaveDone`) e solo allora manda
    il nome alle finestre che hanno risposto (`PROF_NAMED`, `profileShow`). Nessuna attesa: il
    thread UI non aspetta le altre finestre;
    - una finestra che chiude prima di rispondere scala il contatore da `workDrain`, senza la
      sua parte; se chiude chi salva, il salvataggio si perde e nessuna mostra il nome.
  - **Lettura:** il thread veloce dell'avvio (un file in più, piccolo o assente) e un thread a ogni
    apertura della tendina (`profilesRefresh`). La rilettura tiene `g_writeLock` e lascia la
    memoria com'è se un salvataggio di questa finestra è ancora in coda; un contatore di scritture
    scarta quella partita prima di una scrittura, e uno delle riletture (`PF.reads`) quella partita
    prima di un'altra rilettura;
    - un file che c'è ma non si apre (un'altra finestra lo sta sostituendo, un antivirus) non vale
      "nessun profilo" (`profilesReadFile`): la memoria resta com'è e, se non si è letto all'avvio,
      un salvataggio lo dice invece di scrivere un elenco parziale;
    - *perché a ogni apertura:* un altro processo (una copia di prova, una finestra aperta con
      `--new-window`) può averlo cambiato.
  - **Scrittura:** intero con `saveDataAsync`, ma il testo lo prepara il thread di scrittura
    (`PendingWrite::merge`, `MergeWrite`: `profilesMake` e `profilesDone`): con `g_writeLock` e un
    mutex con nome (`Local\z-f-profili`, le altre finestre sono altri processi), tenuto fino alla
    rinomina, rilegge il file e ci applica solo le modifiche di questa finestra (`ProfOp`, salva o
    elimina). *Perché:* un profilo salvato intanto da un'altra finestra resta.
  - **Errori di scrittura:** le modifiche escono da `g_profOps` solo a file scritto, e l'elenco
    scritto torna alla finestra. Se il file non si rilegge (riprovato `SAVE_TRIES` volte) o non si
    scrive, restano in coda e si riprova dopo `PROFILE_RETRY` (timer 22, `profilesRetry`), o prima
    con un altro salvataggio, al più tardi all'uscita; intanto nessuna rilettura le toglie dalla
    memoria;
    - dopo `PROFILE_RETRY_MAX` tentativi di fila (disco pieno, cartella non scrivibile) il timer si
      ferma e un avviso lo dice, una volta. Alla chiusura (`WinLive::profClosing`, da `WM_DESTROY` e
      `WM_ENDSESSION`) nessun messaggio alla finestra; `profili.txt` resta in coda per il
      `saveFlush` di fine processo.
  - **Al posto delle schede** (`profileOpen`): la finestra prende la prima parte, le altre finestre
    dall'alto le parti dopo (`WM_APP_PROFAPPLY`, `ProfApply`); quelle che mancano si aprono
    (`winOpenPlaced`), quelle in più ricevono `WM_CLOSE` (che aspetta le operazioni sui file in
    corso, `closeDeferred`).
  - **Una parte in una finestra** (`profileApply`): prima il posto (`winPlaceSet`,
    `SetWindowPlacement`; Windows riporta sullo schermo un posto che non c'è più), poi i riquadri di
    prima che se ne vanno (`panesCollapse`: `paneClose` per ognuno tranne l'attivo), poi l'anteprima
    del riquadro attivo del profilo (`profilePreview`: `settingsApply` sulle righe del profilo, poi
    `previewPlace` e `previewToggle`, che sanno cosa liberare e ridisporre), poi `panesRestore` con
    `PR_APPLY` (sezione "Riquadri", "Salvare e riaprire");
    - le schede del riquadro che c'è (`tabsReplace`): quelle del profilo entrano in attesa in fondo,
      la sua scheda attiva diventa quella della finestra con `tabActivate` (che rimette la vecchia
      nel suo guscio), poi le vecchie si chiudono con `tabClose`: nessuna lettura in più, nessuno
      stato da rifare a mano; gli altri riquadri del profilo si creano dopo.
  - **Chi resta davanti** (`winPutBehind`, `core/windows.cpp`): le finestre applicate o create vanno
    sotto quella che apre il profilo. `SW_SHOWNOACTIVATE` non attiva ma mette in cima, e ingrandire
    attiva (Windows non ha un "ingrandisci senza attivare"): la finestra si mette sotto con
    `SetWindowPos` e, se ha preso il primo piano, lo restituisce con `SetForegroundWindow` (riesce:
    il processo è quello in primo piano). Lo stesso per le altre finestre di un riavvio o di un
    crash (`winRun`, `WinStart::behind`).
  - **In una finestra nuova** (`profileOpenNew`): una finestra nello stesso processo
    (`winOpenPlaced`, `main.cpp`, con `winLaunch` come "Nuova finestra") al posto della prima parte,
    con tutte le righe del profilo in `A.startLines` (`profStartLines`): le altre parti dopo le loro
    righe `finestra=`. Si aprono a catena, come dopo un aggiornamento (`onStartTabs`,
    `restartOpenRest`): ogni finestra, dopo il suo primo frame, apre solo la successiva, sotto di
    sé, con le righe che restano;
    - *perché a catena:* così l'ordine è certo; il costo è una finestra alla volta, più lento con
      molte finestre;
    - il thread veloce di ognuna toglie le righe della sua anteprima (`profSplitPrev`) e le mette in
      fondo a quelle di `impostazioni.txt` (valgono loro, senza riscrivere il file);
    - le righe vengono dalla memoria, anche di un salvataggio non ancora scritto: nessuna attesa del
      file. Un avviso se non parte il thread, la finestra o Direct3D (`startFailed`,
      `winStartFailed`). `procStart` (`CreateProcessW` su un thread, `WM_APP_STARTFAIL`,
      `onStartFail`) resta per Esplora file su uno zip.
  - **`--profilo=<nome>`** sulla riga di comando: il thread veloce cerca il profilo (`profileFind`)
    e lo consegna come le righe di una finestra nuova (`profStartLines`); la prima resta dove la
    mette Windows. Un nome che non c'è: la cartella utente e un avviso. Se `profili.txt` non si
    legge (riprovato `SAVE_TRIES` volte) l'avviso dice "profili.txt non si legge", non "profilo non
    trovato".
  - **Il nome sul pulsante** lo misura `titleLayout` (`app.cpp`, la barra del titolo: `layout()`
    la chiama a ogni frame, e da sola `tabNew`, `tabClose`, `tabsRestore` e `tabsReplace`, perché i
    clic tra un cambio di schede e il frame dopo trovino la geometria giusta). Il nome prende lo spazio
    che resta della larghezza che la barra laterale ha (o avrebbe, nascosta: `min(UI.sidebar.width,
    sidebarMaxW(sideKeep()))`), così ▯ non si sposta nel mostrarla e nasconderla; con la barra nascosta prende
    al più quello che resta dopo le schede aperte, ognuna larga `TAB_MIN`. Un `textWidth` per
    chiamata, solo con un profilo in uso.
  - **Le schede del primo riquadro** cominciano a `max(paneX, fine del blocco) + GAP_S`
    (`tabStripX`), quindi a `paneX + GAP_S` come negli altri riquadri. ▯ è `CH_SIDEBAR` in
    `chromeRect`, della barra del titolo come ⚙. `panesMinSize` conta la barra laterale al suo
    minimo (`SIDE_MIN`) anche con un riquadro solo, senza dipendere dalla larghezza di adesso;
    `sidebarMaxW` la ferma prima che stringa il riquadro sotto `PANE_MIN_W` (`sideKeep`, in
    `app.cpp`, gli dà i minimi dei riquadri); `sidebarToggle` chiama `panesFit` mostrandola; `g_dpiTo` dà i minimi con la scala di arrivo durante `WM_DPICHANGED`.
  - *Misurato* (1/12/2026, `--prova-avvio`, 8 giri alternati, mediane di "contenuto" e "icone"):
    con `profili.txt` (2 profili) 41,1 e 68,0 ms, senza 49,9 e 76,7 (la variazione da un avvio
    all'altro è 36–112 ms); un profilo in una finestra nuova (`--profilo=Lavoro`: 2 schede,
    anteprima in basso su un file di testo) 55,9 e 81,2 ms. Rilettura e unione (F12, "profili:
    rilettura e unione") 0,24 ms con 7 profili in locale. Aprire un profilo al posto delle schede
    costa quanto aprire la sua cartella attiva: le altre schede non si leggono finché non diventano
    attive (non misurato a parte).
  - *Misurato* (8/12/2026, z-f-dev MSVC): salvare con 3 finestre, dalla richiesta alla raccolta di
    tutte le parti ("profilo: finestre raccolte" nel registro), 0,41 ms.
- **Schede chiuse col mouse sulla barra** (comportamento in DESIGN §7, "Barra del titolo"):
  - **Tenuta:** `A.tabHoldW` e `A.profHoldW` tengono la larghezza delle schede e del nome di prima
    (`tabClose`, `titleMouseOver` con `GetCursorPos` e `WindowFromPoint`, così la finestra di
    un'altra app sopra la barra non conta). `titleHoldCheck` la lascia andare quando il mouse esce
    dalla barra (`WM_MOUSEMOVE`, `WM_MOUSELEAVE`, `WM_NCMOUSEMOVE`, `WM_NCMOUSELEAVE`);
    `titleHoldRelease` subito, e solo lei azzera i due valori, con una scheda nuova, un profilo
    aperto o salvato, `WM_SIZE`, un cambio di scala (`appDpiChanged`) o di testo (`fontSizeStep`) e
    `WM_ACTIVATEAPP` verso un'altra app. *Perché:* senza, chiudendo una scheda il nome cresce, la
    barra scivola a destra e il clic dopo chiude la scheda di sinistra.
  - **Hover:** `tabHoverAt` (da `WM_MOUSEMOVE` e da `hoverFollowList` a ogni frame, con le sue
    esclusioni: trascinamenti, menu, pannelli, tasto premuto), così con una scheda nuova, la fine
    della tenuta, il testo o la scala la × evidenziata resta quella sotto il mouse fermo. Chiusa una
    scheda col clic il tasto è ancora premuto, e `tabClose` lo rifà subito con `tabHoverAtCursor`
    (solo col mouse sulla barra). `tabHit` scarta la y sotto zero (il mouse sopra la finestra).
    `WM_LBUTTONUP` rifà l'hover: dopo un clic sul +, che si sposta, un frame può non arrivare più.
  - **Clic rapidi:** con la tenuta il secondo clic rapido (`WM_LBUTTONDBLCLK` sulla ×,
    `WM_MBUTTONDBLCLK` su una scheda) chiude come il primo;
    - i clic chiudono con `tabClickClose`: l'ultima scheda solo se dal clic precedente sulla barra
      delle schede è passato più del tempo del doppio clic, perché il terzo clic rapido arriva come
      `WM_LBUTTONDOWN`. `tabBarPress`, in testa ai quattro gestori (giù e doppio, sinistro e
      centrale), registra ogni pressione sulla barra (`A.tabClickAt`, `A.tabClickPrev`), anche
      quella che chiude solo un menu o "Vai a";
    - il clic centrale con un menu aperto lo chiude e basta (`g_menuClickAt`), con "Vai a" aperto lo
      stesso (`gotoMouseDown`), e il secondo clic rapido allora non chiude la scheda (`GT.closedAt`,
      `g_menuClickAt`, come `gotoDblClk`).

**Perché così.** La barra delle schede è sempre visibile: se comparisse alla seconda scheda, il
contenuto salterebbe in basso proprio mentre si clicca. I profili tengono tutte le finestre
(scelta di Zyruel): con il processo unico le finestre sono tutte qui, e raccoglierle è un
messaggio a ognuna, senza attese.

## Riquadri

La finestra si divide in riquadri affiancati (DESIGN §7, "Riquadri").
Ogni riquadro ha i suoi osservatori e le sue miniature, anche se non è quello attivo (sotto).

**Come funziona** (`panes.cpp`, tipi in `app.h`).

- **Un riquadro** è la lista con la sua navigazione e le sue schede, la riga del percorso e
  l'anteprima, con aperta, posizione e misure sue. La parte che il codice usa con `A.` è `PaneState`
  (`ListPane`, `ListNav`, `tabs`/`tab`/`tabOpenAfter`, `prevOpen`, `prevBottom`, `prevWidth`,
  `prevHeight`, il rettangolo `prevX`…`prevH`), base di `App`; il resto è la riga del percorso
  (`CrumbBar`, `CB`), l'anteprima (`Preview`, `PV`) e la texture del contenuto dell'anteprima
  (`G.prevTex`, `G.prevSrv`). Della finestra restano barra laterale, menu, mouse (hover delle schede
  compreso), vista delle cartelle dell'anteprima (`prevZoom`) e anteprima formattata (`prevFormat`),
  misure di F12.
- **Il riquadro attivo vive nei campi della finestra** (la base di `App`, `*t_cb`, `*t_pv`, la
  texture in `G`), così il codice resta scritto con `A.`, `CB` e `PV`. `A.panes` è l'elenco dei
  riquadri (`Pane`: `id`, `PaneState st`, i puntatori `cb`, `pv` e la texture), `A.pane` l'indice di
  quello attivo, il cui `Pane` è un guscio vuoto, come le schede.
- **`PaneOn`** (lo scope, come `PaneScope` per la lista dell'anteprima) rende attivo per un momento
  un altro riquadro: `paneExchange` scambia `PaneState` (una riga), i puntatori `t_cb` e `t_pv` e la
  texture, prima con il guscio di quello attivo e poi con il riquadro chiesto (`paneEnter`);
  all'uscita il contrario, ritrovando quello attivo per `id`. Dentro (`g_paneOther`):
  - `layout` si rimanda all'uscita (`g_paneLayout`) e si fa per la finestra, col riquadro attivo;
    `updateTitle` scrive solo `schede.txt` (il titolo è del riquadro attivo);
  - le code delle dimensioni (`dirSizeQueueCurrent`) e dei collegamenti (`linksQueueCurrent`) non
    girano: la coda è una per finestra e segue il riquadro attivo, come la finestra attiva se la
    prende; `paneActivate` la rifà per il riquadro nuovo. Gli osservatori invece girano (sotto);
  - la navigazione invece gira: la lettura parte con la generazione del riquadro e torna a lui;
  - dentro un `PaneScope` non si entra (`App` è la lista dell'anteprima): chi consegna lo rimanda
    con `g_paneAfter`.
- **I risultati tornano al riquadro che li ha chiesti.** Le generazioni della lista (`A.gen`),
  dell'osservatore (`A.watchGen`), dell'anteprima (`PV.gen`) e del menu del percorso (`CB.gen`)
  vengono da `workGen` (un contatore del processo), quindi sono uniche tra i riquadri:
  - una lettura (`onListing`) con la generazione di un riquadro non attivo gli si consegna in un
    `PaneOn` (`paneOfListGen`); con un riquadro solo non ce n'è mai, e `onListing` fa il suo solito;
  - l'anteprima: ogni `Preview` ha un `id` e la sua generazione più recente in un `shared_ptr`
    (`Preview::latest`, copiato in `PvReq::latest`): le richieste di un'anteprima non superano
    quelle di un'altra. Il risultato riporta l'`id` (`PvRes::owner`) e `onPreviewResult` lo consegna
    al suo riquadro (`paneOfPreview`); di un riquadro chiuso si scarta;
  - il menu del percorso è solo del riquadro attivo: un menu di un altro riquadro ha una generazione
    che non è la sua e si scarta;
  - **gli osservatori** sono di ogni riquadro (`ListNav`: `watchStop`, `watchThread`,
    `watchCheckEv`, `watchPath`, `watchChk`; per l'anteprima `Preview::watch`, `PvWatch`): la lista
    osserva la cartella della sua scheda attiva (con la superiore, per lo spostamento) e l'anteprima
    la cartella che mostra (solo locali);
    - le notifiche (`WM_APP_DIRCHANGED`, `WM_APP_DIRMOVED`, `WM_APP_PVCHANGED`) portano la
      generazione, e `watchDeliver` le consegna al riquadro che la riconosce, in un suo `PaneOn`
      (dentro un `PaneScope` all'uscita, con `g_paneAfter`; senza un riquadro si scartano, liberando
      il percorso di `DIRMOVED`);
    - i timer 3 (liste) e 17 (anteprime) sono uno per finestra: restano armati finché un riquadro
      aspetta una rilettura (`panesWatchPending`) e scattando le fanno tutte (`panesWatchTimer`); il
      confronto della data dopo la lettura (`WatchCheck`) è di ogni osservatore;
    - si fermano chiudendo un riquadro (`paneCloseLast`) o la finestra (`panesWatchStop`), e
      disconnettendo un'unità di rete (`netStart`: ogni riquadro sull'unità va a Questo PC e i
      thread degli osservatori si aspettano tutti);
    - uno perso (`WATCH_LOST`, unità tolta: `A.watching` falso) riparte con la rilettura
      (`watchRetry`, come F5) quando si attiva il riquadro e quando Windows segnala unità arrivate
      (`WM_DEVICECHANGE`, `DBT_DEVICEARRIVAL` con `DEV_BROADCAST_VOLUME`, lo stesso che rilegge la
      barra laterale; anche `subst`, togliendo e rimettendo la lettera);
    - `panesDriveArrived` lo fa in tutti i riquadri, per la lista e per l'anteprima persa
      (`previewWatchRetry`, `PvWatch::off`), solo sulle unità della maschera (`dbcv_unitmask`,
      `driveBit`): una cartella su un'unità che manca ancora, riletta all'arrivo di un'altra,
      ridarebbe i suoi avvisi d'errore;
    - una condivisione che torna raggiungibile non lo segnala (documentazione Microsoft,
      `DEV_BROADCAST_VOLUME`: i messaggi delle unità di rete partono per un evento hardware, non per
      i comandi di rete; del ritorno di un server non dice niente): lì resta l'attivazione, o F5.
- **Avvisi:** testo, tipo, scadenza, icona, `noticeKeep` e `noticeGen` sono in `PaneState`, quindi di ogni
  riquadro: un `notice` dentro il `PaneOn` di un riquadro non attivo (cartella sparita, spostata)
  resta suo e si disegna nella sua barra in fondo (DESIGN §7, "Avvisi dei riquadri"). Non sono in
  `ListPane`, così uno scritto nel `PaneScope` dell'anteprima resta del riquadro.
  - Il timer 1 è uno per finestra: `panesNoticeTimer` toglie gli avvisi scaduti di tutti i riquadri
    (`PaneState::note`, un `Notice` del motore) e si riarma per il primo che resta; "Estrazione
    dall'archivio…" finito si toglie in tutti (`onZipJob`), perché si rinnova nel riquadro attivo di
    quel momento.
- **Chiusura e device:** `panesFree` (in `winStateFree`, prima del device) libera texture, riga del
  percorso e anteprima dei riquadri non attivi; `panesDeviceChanged` (in `appDeviceChanged`, `main.cpp`, dopo
  `previewUpload`) rifà le loro texture sul device nuovo.
- **L'albero delle divisioni** (`A.paneTree`, `PaneNode`): ogni nodo è una foglia (un riquadro, per
  `id`) o una divisione in due (`a`, `b`, `down`, `frac`); la radice è il nodo 0, l'albero è vuoto
  con un riquadro solo. I minimi di un nodo (`paneMinW`/`paneMinH`) sommano quelli dei figli
  affiancati; `panesMinSize` dà a `WM_GETMINMAXINFO` la misura minima della finestra, e
  `sidebarMaxW` (con `sideKeep`) ferma la barra laterale prima che stringa i riquadri.
- **Layout:** `panesLayout` (da `layout`, dopo le misure della finestra) dà a ogni foglia il suo
  rettangolo (`paneX`…`paneH`, con 1 px di bordo tra i due figli e ognuno almeno al suo minimo), poi
  le sue righe in alto (`rowX0`, `rowX1`, `topRow`, `firstPane`, `lastPane`) e il suo `paneLayout`
  (schede, percorso, lista, anteprima, barra in fondo, tutti in `PaneState`), in un `PaneOn` per gli
  altri riquadri.
- **Disegno** (`panesDraw`, da `render`): prima gli altri riquadri, ognuno in un `PaneOn` con
  `previewSync` (la sua anteprima segue la lista arrivata mentre non era attivo) e il suo ritaglio
  (`clipOuterBegin`: le forbici dell'anteprima e degli elenchi si intersecano con quelle del
  riquadro) e la texture della sua anteprima rimessa nello slot 2 dopo `flushQuads`; poi quello
  attivo, poi barra laterale, bordi tra i riquadri e pulsanti della barra del titolo.
- **Nei riquadri non attivi** (`g_paneOther`) non si disegnano hover, gruppo sotto il mouse,
  rettangolo, menu aperti, cursore né la barra `C_ACCENT`; le miniature invece sì: ognuno ha i suoi
  client (sezione "Miniature e vista a icone").
- **Attivare:** clic, tasto destro, centrale e laterali su un riquadro non attivo prima lo attivano
  (`paneClickActivate` → `paneActivate`), poi fanno il loro solito; la serie di clic sulle schede
  riparte dalla fila del nuovo (`tabBarRestart`). `paneActivate` chiude il menu, conferma le
  rinomine, ferma i gesti in corso (bordi, pressione sulla selezione con `dragDisarm`, barra di
  scorrimento; il resto lo ferma il mouse rilasciato, `WM_CAPTURECHANGED`) e, come `tabActivate`,
  rifà le code delle dimensioni e dei collegamenti per il riquadro nuovo.
  - Gli osservatori non si fermano (sono di tutti i riquadri): solo uno perso, o mai partito,
    riparte con la rilettura (`watchRetry`), e l'anteprima di una cartella non osservata (rete) si
    rilegge. `watchRetry` salta Questo PC e gli zip, che non si osservano apposta: Questo PC si
    rilegge in tutti i riquadri quando cambiano le unità (`panesDrivesChanged`, da `onSideLoaded`).
  - I timer della finestra (12 e 20) non si spengono dentro un `PaneOn`.
- **Mouse e tastiera:** la rotellina (anche Maiusc e di lato) scorre un riquadro non attivo in un
  `PaneOn` senza attivarlo. F6 e Shift+F6 (`paneNext`) girano le foglie in ordine. `WM_NCHITTEST`
  dice `HTCAPTION` sullo spazio vuoto della fila di schede in alto di qualunque riquadro (`tabHit`
  in un `PaneOn`) e `HTCLIENT` sui bordi tra i riquadri.
- **Dividere e chiudere:** `paneSplit` crea il `Pane` nuovo (riga del percorso e anteprima nuove,
  scelte dell'anteprima copiate), divide la foglia, attiva il nuovo e ci naviga con la stessa
  cartella e voce; sotto il minimo, `notice`.
- **Chiudere un riquadro:** `paneCloseLast` (da `tabClose` con l'ultima scheda) attiva il riquadro
  accanto, mette il fratello al posto del padre, ricompatta l'albero (vuoto con un riquadro solo) e
  libera letture, anteprima (`pvClear` nel suo `PaneOn`, che non tocca il timer 12 dell'attivo),
  texture, `cb` e `pv` del chiuso. Un bordo trascinato si chiude prima. `paneClose(id)` è il corpo,
  anche per un riquadro non attivo (se è l'attivo, attiva il primo del fratello).
- **Dividere da una scheda trascinata:** `paneSplitWith` (sotto, "Scheda trascinata"), e
  `paneSplitOk` dice se una metà starebbe sopra il minimo. La divisione dei due modi è in un posto
  solo: `paneTreeCanSplit` (prima di costruire il riquadro nuovo, così chi chiama non ha niente da
  disfare), `paneNewFrom` (le scelte dell'anteprima ereditate) e `paneTreeSplit` (i nodi
  dell'albero).
- **Scheda trascinata** (`tabdrag.cpp`, stato in `App::tdrag`, `TabDragState`). La pressione su una
  scheda la attiva e arma il gesto (`tabDragArm`, mouse catturato); oltre `SM_CXDRAG` parte, e a
  ogni movimento `tabDragTarget` decide dove cadrebbe, senza toccare stato: `TDK_SLOT` tra due schede della fila di un riquadro (con `PaneOn` per la sua
  `tabWidth`) o, sopra "sposta qui", in fondo alla fila di un altro riquadro (lo stesso codice);
  `TDK_SPLIT` sopra una guida di lato; `TDK_HOME` dove già sta. Sotto un menu, le opzioni, "Vai a"
  o il pannello F12 non c'è bersaglio; nel corpo di un riquadro fuori dalle guide nemmeno.
- **Le guide** (`tabdrag.cpp`): la croce di cinque riquadretti (`TDG_*`) al centro del corpo di ogni
  riquadro. `guideRect` ne dà la posizione (`GUIDE_SIDE` e `GUIDE_GAP` in `theme.h`) e la toglie se
  la croce non ci sta nel corpo o se il pannello F12 la copre; `guideOk` dice se la guida si può
  usare (`paneSplitOk`, `paneTreeCanSplit`, la scheda unica, "sposta qui" mai nel riquadro della
  scheda). Il bersaglio (`tabDragTarget`) e il disegno (`drawTabDrag`) usano le stesse due funzioni:
  quello che si vede è quello che si può usare.
- **Il disegno delle guide:** entrano con `panelEnter` da `TabDragState::guidesAt`; il colore della
  guida scelta (`C_ACCENT_60`) entra e quello della lasciata esce con `hoverFadeUpdate`
  (`guideHover`, chiave riquadro × `TDG_COUNT` + guida). Un `drawPanel` per guida, niente
  allocazioni.
- **Il rilascio** (`tabDragCommit`) lavora su una copia dello stato (`tabDragEnd` azzera `A.tdrag`
  prima), perciò `tabDragIndex` prende lo stato da guardare. `tabMove` fa il rotate dei gusci
  (quello vuoto della scheda attiva si sposta con lei, `A.tab` la segue).
- **Tra riquadri:** `tabTake` fa uscire la scheda con tutto lo stato (quella attiva lascia il posto
  a una vicina con `tabActivate`; l'unica del riquadro mette il suo stato vivo nel guscio con
  `tabSwap`) e poi `tabPut` la mette nel `PaneOn` del riquadro di arrivo, dove diventa attiva, o
  `paneSplitWith` la mette da sola nel riquadro nuovo. Il riquadro d'arrivo diventa attivo, e se la
  scheda era l'ultima quello di partenza si chiude (`paneClose`).
- **Cosa viaggia con la scheda:** l'id (`TabState::id`) è del guscio e la accompagna; la cartella
  (`Listing`) passa col guscio, mai copiata né liberata (salvo nel caso della finestra nuova).
- **Annullare:** Esc (anche con la scheda solo premuta, sotto la soglia: `tabDragEnd(false)` dà vero
  e Esc non continua nella catena) e `WM_CAPTURECHANGED` annullano; fuori da ogni destinazione non
  succede niente.
- **Input ignorato:** col gesto armato (`TabDragState::busy`) il tasto destro, il centrale e la
  rotellina (anche di lato), i tasti laterali e `WM_APPCOMMAND` non rispondono (`input.cpp`); con la
  scheda in mano (`tdrag.on`) `onKey` e `onChar` ignorano tutto tranne Esc. Il rilascio non fa
  niente se un menu, "Vai a", le opzioni o F12 sono aperti sotto, e `tabDragCommit` controlla
  `paneTreeCanSplit` prima di `tabTake`: la scheda non esce se la divisione non può riuscire.
- **Misura:** il rilascio oltre `LOG_MSG` va nel registro ("scheda trascinata: rilascio lento", col
  tipo di bersaglio), e così il calcolo del bersaglio ("bersaglio lento"). *Misurato* il 9/12
  (z-f-dev MSVC, 100%, 2 e 3 riquadri, trascinamenti con i messaggi del mouse): nessuna riga
  "scheda trascinata" nel registro, frame al 99° percentile 0,3–0,4 ms (0,97 in una prova);
  `tabDragTarget` è un ciclo sui riquadri e sulle cinque guide, senza disco né allocazioni.
- **Fuori dalla finestra:** col mouse catturato le coordinate escono dall'area client; fuori da
  `GetClientRect` il bersaglio è `TDK_WINDOW` (non se è l'unica scheda dell'unico riquadro). Il
  rilascio fa `tabTake`, libera la cartella (`delete t.cur`: la finestra nuova la rilegge), chiude
  il riquadro se era l'ultima scheda e apre `winOpenNew(percorso, "", &posto, pc)` (`pc`: il
  percorso vuoto è Questo PC, non la cartella utente).
- **Il posto della finestra nuova** (`WinStart::place`, `placeState` 0, in primo piano) è il
  rettangolo normale della finestra di partenza, col mouse sulla sua fila di schede a
  `TAB_WINDOW_GRAB` dal bordo sinistro. Il mouse è in coordinate dello schermo e
  `SetWindowPlacement` vuole quelle dell'area di lavoro: si toglie lo scarto tra `rcWork` e
  `rcMonitor` dello schermo principale (barra delle applicazioni in alto o a sinistra).
- **Il disegno:** le guide sono `drawPanel` e `drawUiIcon`, il cartellino col titolo
  `drawCursorLabel` (`core/draw.cpp`), lo stesso dell'azione del trascinamento dei file.
- **Salvare e riaprire** (il formato è in "Riapertura all'avvio" e in "Profili"): i riquadri entrano
  nella sessione (`schede.txt`, `riavvio-<pid>.txt`, crash) e nei profili con `tabsSerialize`
  (albero, riquadro attivo, un blocco per riquadro). `panesRestore(lay, how)` li ricrea:
  `PR_REPLACE` per una finestra appena nata, `PR_ADD` se all'avvio c'è una cartella data (le schede
  salvate vanno prima, la cartella resta attiva), `PR_APPLY` per un profilo in una finestra viva,
  dove `panesCollapse` chiude prima gli altri riquadri.
  - Il riquadro che c'è prende il suo blocco (schede e anteprima); gli altri nascono con
    `paneNewFrom` e `panePrevApply` (anteprima dalle righe salvate), l'albero si rifà dai
    `SavedNode` e le schede di ognuno si aprono in un suo `PaneOn` (`tabsRestore`).
  - **Misura minima:** `panesFit` allarga una finestra non ingrandita fino ai minimi dei riquadri
    salvati (`panesMinSize`, più la cornice di Windows), ma non oltre l'area di lavoro dello
    schermo, e si sposta indietro se crescendo uscirebbe; anche `WM_GETMINMAXINFO` non dà un minimo
    più grande dell'area. A finestra ingrandita, o quando l'area non basta, le divisioni si
    stringono in proporzione (`paneSplitLen`) come per un ridimensionamento.
  - Un file di prima è un riquadro solo; un albero che non torna con i blocchi non perde le schede
    (vanno in un riquadro solo). Il bordo trascinato (`paneDragEnd`) e il doppio clic sul bordo
    scrivono la sessione (`sessionTouch`).
  - *Misurato* (9/12/2026, z-f-dev MSVC, 3 riquadri): testo della sessione (`tabsSaveText`)
    0,02–0,03 ms; ricreare i riquadri (`panesRestore`, voce "riquadri: riaperti" nel registro) 0,21
    ms sul thread UI, le letture partono sui thread come per una cartella aperta.
- **Timer:** l'1 (avvisi) si riarma finché un riquadro ha un avviso (`panesNoticeTimer`, sopra); il
  2 ("caricamento…") finché un riquadro qualsiasi carica (`panesLoadingTimer`); l'11 (coda delle
  anteprime) fa `pvPump` per tutti (`panesOthers`); il 12 ridisegna e basta.
- *Misurato* (8/12/2026, z-f-dev MSVC, un riquadro, `avvio-confronto.sh`, due volte 10 giri con
  l'ordine invertito): contenuto 53,8 e 51,8 ms, icone 85,6 e 80,1, frame 0,11 ms.
- *Misurato, memoria di più riquadri* (8/12/2026, z-f-dev MSVC, 16 immagini in Icone in ogni
  riquadro, `prove\memoria.ps1`, un processo nuovo che divide fino a 4 riquadri), con 1 · 2 · 4
  riquadri:
  - memoria privata 143,9 · 145,7 · 146,3 MB (circa 0,8 MB per riquadro), working set 75,6 · 76,7 ·
    77,2 MB;
  - scheda video 112,5 · 112,8 · 113,3 MB (circa 0,3 MB: gli atlanti sono due per finestra), handle
    695 · 706 · 721, thread 66 · 67 · 67;
  - frame con 4 riquadri in Icone: mediana 0,09 ms, 90% 0,16, 99% 0,70.
- *Misurato* (8/12/2026, z-f-dev MSVC, 100%, finestra 2300 × 1250, una finestra dopo l'altra con le
  stesse azioni: rotellina, mouse, frecce): con un riquadro (481 frame) frame (CPU) mediana 0,15 ms,
  90% 0,22, 99% 1,23; con 4 riquadri con lista e anteprima (640 frame) mediana 0,21 ms, 90% 0,29,
  99% 0,48. In F12, con 4 riquadri: preparazione 0,32 ms (peggiore 0,63), lavoro GPU 0,06.

**Perché così.** Come per le schede e per la lista dell'anteprima: il riquadro attivo nei campi di
sempre lascia intatte le circa 4000 righe scritte con `A.` (circa 1550 a campi di `ListPane`, 310
alla navigazione, 170 alle schede; un puntatore al riquadro attivo in ogni accesso ne avrebbe
cambiate circa 1900), e uno scambio costa qualche spostamento di vettori.

## Icone

**Come funziona** (`core/icons.cpp`: thread, code, atlante, `drawIcon`; `icons.cpp` di [z]f: da
dove viene l'icona di una voce, `iconSource`, `iconFor`, `iconDrive`).

- Tre thread chiedono le icone alla shell (`SHGetFileInfo`):
  - `IQ_EXT`, partito da `iconInit` all'avvio: quasi tutte le icone si risolvono per estensione,
    senza toccare il disco;
  - `IQ_FILE`, partito alla prima richiesta: i tipi con un'icona propria per ogni file (exe, lnk,
    ico, url…) e le unità usano il percorso reale;
  - `IQ_SLOW`, partito alla prima richiesta: gli stessi, su un'unità di rete o ottica (`slowPath`;
    per le unità di Questo PC il tipo letto con la lista; l'app lo dice a `iconForKey` con `slow`), come i thread della rete delle miniature.
    Elenco, barra laterale e menu di elenco passano tutti da `iconForKey`, che sceglie la coda.
- Da dove viene l'icona (percorso vero, cartella o estensione) lo decide una funzione sola,
  `iconSource`, usata anche dalle miniature e dall'anteprima. I percorsi di rete di Questo PC hanno
  l'icona di cartella senza chiedere niente alla rete (`iconDrive`).
- Un file solo online ha l'icona del tipo (`iconSource`), anche se il tipo avrebbe un'icona per
  file: la shell gli darebbe comunque quella generica, come in Explorer. Quando il file si scarica
  (aprendolo) cambiano gli attributi e con loro la chiave della cache, e l'icona vera arriva da
  sola, senza riavviare. Costa anche meno: una richiesta per tipo invece di una per file (15–40 ms
  l'una).
- Il secondo e il terzo thread aspettano che il primo abbia preparato le icone di sistema della
  shell (`shellReady`). Lo stesso aspetta l'icona grande dell'anteprima e delle miniature
  (`pvBigIcon`), che usa le stesse icone di sistema su un altro thread.
- L'alfa si ricava disegnando l'icona due volte, su nero e su bianco. Le icone vanno nell'atlante
  BGRA sulla GPU; finché un'icona non è pronta si vede un segnaposto (`render.cpp`, linguetta e
  corpo di una cartella o un foglio, con le proporzioni `PH_*` di `theme.h`), che l'icona
  sostituisce con una dissolvenza incrociata, e il thread UI non aspetta mai. Per la cache c'è
  anche una copia sulla CPU, così le icone si ricaricano quando si passa da WARP alla GPU.
- **Icona grande** (`iconBigForKey`, `drawIconBig`, `ui::BIG_ICON`): non cambia la misura della riga
  (`I.size`, una sola per finestra) ma ha la sua cache (`I.big`) e una fascia in cima allo stesso
  atlante, alta `I.bigSize`: una riga di tessere che girano (`I.bigNext`), con le icone della riga
  sotto (`I.bigSize` di offset). Stessa coda e stesso thread; la richiesta `big` prende l'icona
  dall'elenco extra large della shell (`SHGetImageList`, 48 px) invece di `SHGFI_ICON`. Niente
  caricato all'avvio: la prima richiesta la fa un pannello che la disegna. Misurato (`motore-minimo
  --prova-avvio`, 100%, `IconEntry::loadMs`): 5,9 ms sul thread per la prima, pronta nello stesso giro.

**Perché così.**

- Il thread a parte per i percorsi reali esiste perché un collegamento su una condivisione
  scollegata non deve fermare le icone di tutto il resto; quello per la rete e le unità ottiche,
  perché un'unità di rete che non risponde non deve fermare le icone dei .exe e .lnk locali.
- Le cartelle di rete di Questo PC non chiedono l'icona alla rete: una condivisione lenta fa
  aspettare 20 s la sua icona e quelle delle unità in coda dietro, e passa la sua icona a tutte le
  cartelle.
- I due thread insieme fallivano la prima chiamata: per questo il secondo aspetta il primo.
  Misurato con `prove\icona-grande-prova.cpp` (un processo nuovo per volta, la prima
  `SHGetFileInfo` e l'icona grande di `pvBigIcon` su due thread che partono insieme): senza
  l'attesa una delle due chiamate fallisce in 40 processi su 40; con l'attesa, l'icona grande
  arriva in 40 su 40.
- I file solo online non si leggono perché leggerne i primi 256 KB li scarica. Lo verifica
  `prove\online-prova.cpp`, che simula OneDrive con l'API Cloud Files di Windows: icona piccola,
  grande e jumbo di .exe, .ico, .lnk, .png e .jpg senza nessuno scaricamento; scaricati da fuori un
  .exe e un .lnk, elenco, griglia e anteprima mostrano la loro icona vera entro un secondo.

## Miniature e vista a icone

**Come funziona** (`thumbs.cpp`; comportamento visibile in DESIGN §7, "Viste e zoom").

- **Tante liste:** la lista e l'anteprima di una cartella di ogni riquadro possono essere in Icone
  insieme, anche quelle dei riquadri non attivi.
  - Ognuna è un `ThClient` (cartella, lato del riquadro, voci volute, contatore di generazione), in
    `TH.c` per chiave (`thClientKey`: id del riquadro × 2, più 1 per l'anteprima; `thClientGet` lo
    crea, `thClientFind` lo cerca, `thPaneClosed` lo toglie chiudendo il riquadro).
    - La generazione più recente è condivisa con i thread (`ThClient::latest`, copiata in
      `ThumbReq::latest`: `thGone`, e `PvReq::latest` per WIC): senza un array fisso, i riquadri
      sono quanti si vuole. Un risultato per un riquadro chiuso entra comunque nella mappa (la
      chiave è il file) ma non chiede altro.
    - La mappa è in comune tra tutte le liste, code e thread tra tutte le finestre (`THS`), e la
      chiave di una miniatura è percorso più lato (`thKey`), perché le liste possono avere lati
      diversi.
  - **Due atlanti per finestra**, uno per le liste e uno per le anteprime (`ThAtlas`,
    `G.thumbTex[TC_LIST]` e `[TC_PREVIEW]`), condivisi da tutti i riquadri, con posti grandi quanto
    il più grande tra i riquadri in Icone (`ThAtlas::slotPx`, `thumbsFrame`): una lista a zoom
    piccolo accanto a una a zoom grande non fa rifare l'atlante a ogni frame.
    - Solo quando quel lato cresce, o scende alla metà o meno, l'atlante si rifà, e le copie in RAM
      tornano sulla GPU senza rileggere. Nasce a metà frame: `thAtlasEnsure` disegna i quad in coda
      e lega la texture nuova. Quello delle anteprime ha i posti in più (la radice del numero di
      anteprime in Icone, fino al lato massimo) quando nasce.
    - Una voce sta nell'atlante della lista che l'ha disegnata per prima (`ThumbEntry::atlas`) e le
      altre liste la disegnano da lì (la stessa icona grande); lo shader sceglie la texture dalla U
      (+3 le liste, +4 le anteprime).
    - *Perché due e non uno per riquadro:* con un atlante solo i posti erano grandi quanto il
      riquadro più grande, e una lista al 20% a finestra ingrandita (circa 270 voci visibili, 256
      posti da 256 px a 100%) li occupava tutti: le miniature dell'anteprima restavano vuote. Uno
      per riquadro costerebbe 64 MB sulla scheda video ciascuno e un'altra texture nello shader.
    - Quello dell'anteprima resta finché lei è aperta in Icone, anche mentre per un momento mostra
      un file. *Perché:* scorrendo tra cartelle e file si rifarebbe a ogni passo, con le miniature
      di nuovo in dissolvenza.
  - **Chi fa cosa:** risultati e potature li fa `thumbsBeginFrame`, una volta per frame, da `render`
    prima dei riquadri; ogni lista chiede le sue voci in `thumbsFrame`, dentro il disegno del suo
    riquadro (un `PaneOn` per quelli non attivi), e le code di una lista si riprendono senza toccare
    quelle delle altre.
    - Le richieste del riquadro attivo vanno in cima alle code (`thPush`, `paneActiveId`: dentro un
      `PaneOn` l'attivo vero è `g_paneReal`), quelle degli altri in fondo.
    - Una voce in comune (stessa chiave: le icone per tipo, a pari lato) la chiede una lista sola:
      se quella la riprende senza volerla più, o smette di chiedere (esce da Icone, l'anteprima non
      mostra più una cartella: `thClientStop`), le altre con lo stesso lato si risincronizzano
      (`thOthersResync`), altrimenti la voce resterebbe vuota finché non si scorre.
  - **Riprendersi le richieste** (`thQueuesTakeBack`, a ogni cambio delle voci visibili, sotto
    `THS.lock`): con le code tutte di questa finestra e lista basta lo scambio; con richieste di
    altre finestre o dell'altra lista le proprie vanno in un vector riservato una volta e le altre
    si compattano sul posto. *Perché:* una deque nuova costava un'allocazione per voce (MSVC).
    - *Misurato* (4/12, `prove\coda-miniature-misura.cpp`, le due versioni a turno, mediane su tre
      giri): una finestra sola 5 µs; due finestre con 1000 richieste a testa 47–49 µs invece di 79;
      con 3000 a testa 144–147 invece di 533–539; con 6000 a testa 360–381 invece di 1164–1187; 50
      sue tra 6000 altre 70–76 invece di 251–280.
    - *Misurato con 4 riquadri* (8/12, una finestra, 4 liste che chiedono a turno, si riprende una
      lista): 1000 a lista 51 µs (massimo 103) invece di 165; 3000 a lista 332 µs (massimo 2199, il
      caso estremo) invece di 1189.
- **Fonti**, in quest'ordine, per miniatura sul thread:
  1. la cache di Windows (`IThumbnailCache`, solo quelle già pronte), creando l'elemento della
     shell dalla cartella già aperta (`IShellFolder`, una volta per thread);
  2. se manca, le immagini con WIC (`pvImage` dell'anteprima);
  3. video e documenti con la shell (`SIIGBF_THUMBNAILONLY`);
  4. altrimenti l'icona grande della shell, metà del riquadro.

  Le miniature fatte con WIC si chiedono poi alla shell a riposo e a bassa priorità (al massimo
  `kThWarmMax`): entrano nella cache di Windows, anche per Explorer. I file solo online non si
  leggono; quando si scaricano (cambiano gli attributi, non data e dimensione) la voce si rifà da
  capo e la miniatura arriva.
- **Thread**, tutti sotto la priorità normale e partiti alla prima miniatura: uno per la cache di
  Windows e le icone, metà dei core fisici per WIC (da 2 a 8; 6 sul Ryzen 9 7900), uno per la
  shell, due per le cartelle di rete. In Questo PC le icone delle unità di rete e ottiche
  (`slowPath`) vanno sui thread della rete. Le code le possiede il thread UI: prima le voci
  visibili, poi una schermata nella direzione dello scorrimento, poi una dall'altra parte; uscendo
  dalla cartella le richieste in corso smettono (`thGone`, con `ThClient::latest`).
- **Memoria:** sulla GPU l'atlante della lista, 4096×4096 (64 MB), e quello dell'anteprima, di
  almeno 8 × 8 posti e 2048 px (`kThPreviewPer`, `kThPreviewMin`: 16 MB fino a 100%, con 1024 posti
  al 20%; 3584×3584 e 49 MB a 175%; al massimo `kThAtlasMax`), ognuno creato al primo uso della sua
  lista in Icone e liberato quando non lo è più. *Perché 64 posti:* con un lato fisso di 2048, a
  175% sarebbero 16, meno delle voci di un'anteprima larga metà finestra (circa 20, stimate dal
  layout).
- **Copie in RAM:** fino a `kThRamMax` (96 MB); se ne vanno le meno usate di recente. Quando nessuna
  lista è più in griglia si liberano tutte; tornando in griglia le miniature arrivano dalla cache di
  Windows. Al massimo `kThUploadMs` (0,25 ms) di caricamenti sulla GPU per frame.
- **Zoom per cartella** in `%APPDATA%\z-f\viste.txt`, le `kViewsMax` (500) più recenti: una riga
  "percorso<TAB>elenco" o "percorso<TAB>icone 40" per ogni cartella non in Dettagli. Le righe
  "griglia" delle versioni di prima valgono la misura che aveva la griglia: la vecchia
  `griglia_dimensione` di `impostazioni.txt` (piccole, medie, grandi → 40, 70, 100%; senza, 70%)
  si legge ancora in `settingsApply`, che arriva prima di `viewsLoaded`, e non si riscrive più; il
  file delle viste si riscrive subito nella forma nuova.
  - ogni livello di Icone ha la sua misura delle miniature: cambiando zoom le miniature si rifanno
    alla misura nuova (dalla cache di Windows, meno di 1 ms l'una), e l'atlante della lista si rifà
    se i posti non vanno più bene (sopra, "Due atlanti").
- F12 mostra fonti, texture, memoria, il tempo di creazione dell'atlante e la prima schermata
  completa.

**Perché così.**

- L'elemento della shell si crea dalla cartella già aperta: dal percorso intero costa 2,6 ms, di
  cui 2,3 per risolverlo.
- Le miniature WIC si rimandano alla shell perché la volta dopo costano 0,3 ms invece di una
  decodifica.
- I thread di WIC: la prima schermata di foto da 12 MP passa da 1080 ms con un thread a 294 con 4
  e 175 con 8.
- Le unità lente sui thread della rete: un'unità scollegata non ferma le miniature delle cartelle
  aperte dopo.
- `drawThumb` ricostruisce chiave e percorso di ogni cella a ogni frame e resta così: non pesa
  (misura sotto).

**Misurato** (Ryzen 9 7900, NVMe), per miniatura sul thread:

- cache di Windows 0,3–0,8 ms; WIC: foto da 12 MP 15–27 ms, JPEG 1080p 5 ms, PNG 4,5 ms; shell
  100–400 ms la prima volta;
- 400 foto mai viste: prima schermata (66) in 306–332 ms; riaperte in un processo nuovo, tutte
  dalla cache, in 103 ms; dopo che l'atlante è stato liberato, meno di 1 ms l'una;
- frame scorrendo veloce mentre arrivano le foto 0,19 ms (peggiore 0,76); WinSxS (30.734 voci) in
  griglia piccola 0,32 ms (peggiore 0,91), di cui risultati e richieste al massimo 0,04 e disegno
  delle voci 0,23;
- `drawThumb` (1.0.0-beta.8, F12, "griglia: disegno delle voci"; RTX 5070 Ti, 2560×1392 a 175%,
  WinSxS in Icone a finestra intera scorrendo): 0,24 ms con tutte le voci, peggiore 0,59; frame
  0,39 (peggiore 0,90).

## Tooltip e anteprima

**Come funziona: tooltip** (`tooltip.cpp`; comportamento in DESIGN §7, "Tooltip").

- Compare dopo `TIP_DELAY` (500 ms) fermi, `TIP_DELAY_NEAR` (60 ms) passando tra elementi vicini.
  Solo a finestra attiva (`tipAllowed` del motore guarda `GetForegroundWindow`): il movimento che Windows
  manda al cambio di finestra attiva, col mouse ancora sopra [z]f, lo riaccenderebbe subito dopo
  il `tipHide` di `WM_ACTIVATEAPP`.
- Le informazioni dal disco le legge `readInfo` su un thread, e il tooltip le aspetta al massimo
  `TIP_INFO_WAIT` (150 ms), così compare già completo. `fileRows` e `driveRows` le mettono in
  righe, anche per l'anteprima.
  - **File:** nome completo, tipo, dimensione in byte, risoluzione delle immagini (dall'intestazione
    PNG/JPEG/GIF/BMP), date di modifica e creazione con il tempo trascorso, attributi, totale della
    selezione.
  - **Cartelle:** il contenuto (al massimo 200 ms di lettura) e la dimensione totale con il numero
    di file, che cresce mentre si conta (`dirsize.cpp`).
  - **Unità file system:** capacità, usato e libero.
  - **Schede, pulsanti, intestazioni e barra dei tempi:** cosa fanno.
- `readInfo` guarda `onlineOnly` prima di aprire un file: dei file solo online non legge né
  l'intestazione delle immagini né la destinazione di un collegamento.

**Come funziona: anteprima** (`preview.cpp`; aspetto in DESIGN §7, "Pannello di anteprima").
Mostra la voce sotto il cursore e la segue mentre ci si muove con le frecce.

- **Immagini** (PNG, JPEG, GIF, BMP, TIFF, ICO; WebP, HEIF, AVIF e JPEG XR se c'è il codec di
  Windows) con WIC (`pvImage`), già ridotte alla misura del pannello e disegnate 1:1, mai
  ingrandite, raddrizzate con l'orientamento EXIF. I JPEG si riducono già in decodifica (1/2, 1/4,
  1/8). Sopra `kPvImgMaxPx` (50 megapixel) da decodificare interi si mostrano solo le
  informazioni.
- **Testo** (`pvText`; codice, log, json, ini, md… e i file senza estensione nota che sembrano
  testo): codifica riconosciuta (BOM, UTF-16 anche senza BOM, UTF-8 valido, altrimenti ANSI), al
  massimo 256 KB.
  - **Il testo resta com'è:** `PvRes::text` è il testo decodificato, spostato (non copiato) da
    `pvLines`, con a capo, tabulazioni e caratteri di controllo; `lines` dà gli inizi di riga e
    `pvLineEnd` la fine prima dell'a capo (le righe spezzate a `kPvLineMax` non ne hanno). Le
    tabulazioni (ogni `ui::PREVIEW_TAB` spazi) e i caratteri di controllo (uno spazio) li
    trasforma solo `monoAdv` (`text.cpp`), usato da `pvWrap` per andare a capo e da `drawMono`
    per disegnare. *Perché:* la copia è uguale al file.
  - **U+FEFF in mezzo** (due file con BOM uniti) resta nel testo e non si vede: GDI lo misura
    largo 0 e non accende pixel in Cascadia Mono, Consolas, Segoe UI e Segoe UI Semibold (con
    `GetTextExtentPoint32W` ed `ExtTextOutW`, come `glyphRaster`). Nel Markdown una riga che
    comincia con U+FEFF non è un titolo, come in CommonMark, che toglie solo quello in cima.
  - **Selezione:** due offset in `PvRes::text` (`PV.selAnchor`, `PV.selCaret`). `pvEachRow` è il
    giro delle righe visive da `PV.top`/`PV.topSub` (`pvTopClamp` li tiene dentro le righe: nel
    disegno e all'arrivo dello stesso file riletto, che può essere più corto, prima che il mouse li
    usi), lo stesso per `drawPvText` (fondo della selezione sotto ogni riga, poi il testo) e per
    `pvTextHit` (dal punto all'offset, a metà carattere; per il doppio clic, con `under`, il
    carattere sotto il mouse, perché col confine più vicino sulla metà destra dell'ultima lettera
    di una parola si prenderebbero gli spazi dopo);
    - doppio clic `pvSelectWord`, triplo clic (un clic entro il tempo del doppio clic, nello stesso
      punto) `pvSelectLine`, la riga del file col suo a capo. Un'altra voce toglie selezione e
      tastiera; lo stesso testo riletto le tiene (offset limitati alla lunghezza nuova).
  - **Scorrimento trascinando** oltre il bordo alto o basso: timer 20 (`pvSelTick`, ogni
    `DRAG_TICK`, con la velocità del rettangolo della lista, `dragScrollRows` in `app.cpp`:
    `DRAG_SCROLL` righe per passo, fino a `MARQUEE_SCROLL_MAX` volte più il mouse è lontano; le
    righe intere da `pvDragSteps`). *Perché un timer:* niente frame continui mentre il mouse sta
    fermo dentro il testo.
  - **Copia e tasti:** Ctrl+C manda la parte selezionata a `clipSetText` (sul suo thread):
    `previewTextCopy`, come "Seleziona tutto" (`previewTextAll`), è lo stesso codice per i tasti e
    per il menu del testo (`menuOpenText`, `MENU_TEXT`, voci `M_TEXT_COPY` e `M_TEXT_ALL`, con le
    scorciatoie scritte in `kShortcuts`); Ctrl+A ed Esc in `previewTextKey`, chiamato da `onKey`
    prima delle scorciatoie quando `PV.keys` e un testo è disegnato (`PV.textShown`). Il Markdown
    letto ha la sua strada per il punto, la parola, il paragrafo e la copia (sotto, "Markdown,
    selezione").
  - *Misurato* (1.0.0-beta.10, F12, RTX 5070 Ti, 2560×1392 a 175%, anteprima larga metà
    finestra): decodifica di 256 KB a righe corte (UTF-8, con lettere accentate) 0,4 ms, di 256 KB
    di un JS minimizzato su una riga 0,3 ms; preparazione del frame col minimizzato a schermo
    0,31–0,35 ms; trascinando la selezione con lo scorrimento automatico 0,43 ms (peggiore 0,60).
    Memoria privata con lo stesso file a schermo 84,6–85,6 MB; oggetti GDI 65. Ctrl+A e Ctrl+C sul
    minimizzato: 262 144 caratteri, senza a capo dove la riga è spezzata a `kPvLineMax`.
- **Testo formattato** (JSON e JSONC, XML, Markdown, con `A.prevFormat`, opzione "Anteprima
  formattata"; aspetto in DESIGN §7, "Pannello di anteprima", voci "testo formattato" e
  "Markdown letto").
  - **Tokenizer:** lo stesso testo, con due vettori in più in `PvRes`, fatti sul thread dopo
    `pvText`, se intanto la richiesta non è stata superata (la richiesta porta `PvReq::format`):
    `pvJson` per le estensioni di `kJsonExt`, `pvXml` per quelle di `kXmlExt` (le tabelle accanto
    a `kTextExt`, e anche loro testo per `pvTextKind`: decide l'estensione, non il contenuto). I
    due tokenizer scrivono con `PvSynOut` (`mark` per gli intervalli, `lineOf` per la riga di un
    offset, `done` per ordinare i nodi); il resto (disegno, nodi, clic, selezione) non sa da quale
    formato vengono, tranne il tooltip (`PvRes::xml`: "Elemento").
  - **XML (`pvXml`):** un passaggio, senza validare. Tag, attributi e valori (anche su più righe;
    un valore senza la virgoletta finisce al primo `<`, che nell'XML non può contenere),
    commenti, CDATA, dichiarazioni (`<?…?>`, `<!…>` come un tag, senza nodo), entità. Una pila
    degli elementi aperti: un tag che chiude chiude il più vicino con lo stesso nome, e quelli
    aperti dentro e mai chiusi non diventano nodi; uno senza elemento aperto si colora e basta;
    - il nodo comincia nella riga del `<`; `PvNode::open` è il `>` del tag (o l'ultimo carattere
      della sua prima riga, se il tag va a capo: il testo di un nodo chiuso sta in una riga),
      `close` il `<` del tag che chiude. Gli a capo veri si contano a parte (`nlTo`, che avanza con
      gli offset), non nel ciclo come in `pvJson`, perché valori, commenti, CDATA e testo ne
      contengono;
    - le classi sono quelle del JSON con un altro nome (`SYN_TAG`, `SYN_ATTR`, `SYN_ENTITY`): i
      colori restano in un posto solo.
  - **Sintassi:** `PvRes::syn`, intervalli `(inizio << 3) | classe` in ordine, ognuno fino al
    successivo (non un byte per carattere); due vicini della stessa classe sono uno, gli spazi
    restano della classe di prima. `pvDrawRun` disegna un pezzo di riga a pezzi con `drawMono`,
    che riceve `tab0` (il testo prima, per le tabulazioni) e restituisce la larghezza. Vuoto:
    `C_TEXT`.
  - **Nodi:** `PvRes::nodes` (`PvNode`: riga e offset delle due parentesi, voci dirette), solo per
    gli oggetti e gli array chiusi che contengono un a capo vero (non le righe spezzate a
    `kPvLineMax`), uno per riga (il primo che comincia), in ordine di riga. Uno non chiuso (file
    tagliato o sbagliato) non c'è;
    - `PvNode::closed` lo cambia il thread UI; `PV.closed` tiene gli indici dei chiusi, così
      `pvShownLine` (la riga che si vede al posto di una nascosta: il nodo chiuso più esterno),
      `pvNextLine` e `pvHiddenBefore` (per la barra di scorrimento) guardano solo quelli.
      `pvEachRow` passa il nodo chiuso della riga (`cn`): una riga sola, poi la riga dopo il nodo;
      `pvRows`, `pvStepUp`/`pvStepDown` e `pvTextScroll` saltano le righe nascoste. Un risultato
      dello stesso file (`same` in `onPreviewResult`) riprende i nodi chiusi per riga.
  - **Riga di un nodo chiuso:** `pvClosedRow` ne dà le tre parti, le stesse per disegno, clic
    (`pvTextHit`, `pvNodeHit`) e selezione; se la riga non ci sta in `PV.wrapW` taglia il testo
    prima della parentesi con "…" (`cut`, `cutW`, `ell`), così "… N voci" resta dentro. Nell'XML il
    tag che chiude può essere lui più largo del pannello: allora si taglia anche lui (`postCut`,
    `postW`, `ell2`) e i due tag si dividono lo spazio a metà, o il più corto resta intero e
    l'altro prende il resto;
    - *misurato* (2/12, F12, z-f-dev a 100%, anteprima in basso larga 1880 px, un XML col nodo
      chiuso e i due tag di 340 caratteri tagliati, mouse mosso sull'anteprima): preparazione del
      frame 0,16 ms, peggiore 0,35; lavoro GPU 0,06 ms.
  - **Quadratini:** il testo comincia a `pvTextX`, dopo la colonna dei quadratini se ci sono nodi.
    Il clic sul quadratino passa prima della selezione (`previewTextDown`; in `previewTextDblClk`
    il secondo clic si ignora, come per i gruppi); l'hover da `previewNodeHover` (`WM_MOUSEMOVE`,
    e a ogni frame `hoverFollowList`, così segue il testo che scorre sotto il mouse fermo), in
    dissolvenza con `PV.nodeFade`; il tooltip `TIP_NODE` da `previewNodeTip`, con `PvRes` come
    proprietario (un altro contenuto non usa l'indice di prima). *Misurato* (30/11, F12, scorrendo
    `json_252k.json` col mouse sui quadratini): preparazione del frame 0,16 ms, peggiore 0,24.
  - **Interruttore:** `previewFormatChanged` rifà la richiesta del file mostrato come una
    rilettura (`pvRequest(true)`: resta dov'era). Durante un caricamento la richiesta che aspetta
    un thread prende l'opzione nuova (`PvReq::format`); quella già sul thread si rifà
    (`pvRequest(false)`);
    - JSON e XML hanno le stesse righe nei due modi, e `PV.top` vale per tutti e due; il Markdown
      letto scorre in pixel (`PV.mdY`) e il testo semplice a righe, quindi la posizione passa come
      il punto del file in cima (`pvTopOffset` → `PV.fmtAt`): all'arrivo `onPreviewResult` lo porta
      alla riga del testo semplice che lo contiene, o in `PV.mdAt`, che `drawPvMd` ritrova dopo
      l'impaginazione (la riga impaginata che lo contiene, col suo `s0`).
  - *Misurato, JSON* (1.0.0-beta.10, F12, RTX 5070 Ti, 2560×1392, finestra ingrandita, anteprima
    a destra): decodifica di un JSON da 10 KB 0,1 ms, da 252 KB (12 279 righe, 805 voci)
    0,7–0,8 ms, sul thread; preparazione del frame col JSON da 252 KB a schermo scorrendo 0,16 ms
    (peggiore 0,40); oggetti GDI 64 (picco 76), USER 28; memoria privata 72,9 MB, working set 61,8.
    Stima, non misurata: per quel file circa 0,2 MB tra intervalli (4 byte l'uno) e nodi (24 byte
    l'uno), liberati cambiando voce.
  - *Misurato, XML* (1.0.0-beta.10, stesso PC, finestra ingrandita, anteprima a destra, file finti
    di `prove\formattata-prova.py`): decodifica (F12, lettura del testo e tokenizer) di un XML da
    10 KB 0,1 ms, da 251 KB (10 236 righe, 2 275 nodi, 45 496 intervalli) 1,0 ms, sul thread;
    - il tokenizer da solo (`pvXml` con `prove\formattata-tokenizer.py`, mediana di 21 giri): 0,02
      ms sui 10 KB, 0,75 ms sui 251 KB, 0,74 su quello tagliato a 256 KB, 0,50 ms su un minimizzato
      di 93 KB (48 righe spezzate, nessun nodo); `pvJson` sui 252 KB dello stesso script 0,52 ms;
    - preparazione del frame col file da 251 KB a schermo scorrendo 0,23 ms (peggiore 0,42: i pezzi
      colorati di ogni riga sono più `drawMono`). Memoria privata 74,6 MB, working set 63,0; oggetti
      GDI 64 (picco 76) e USER 29 (picco 33). Stima, non misurata: per quel file circa 0,23 MB tra
      intervalli e nodi.
  - **Peso nell'exe** (1.0.0-beta.10, build MSVC di prova): JSON 17 KB, XML 5,5 KB, Markdown 56 KB
    (selezione 8 KB), più le tabelle del Markdown 16,5 KB e il loro scorrimento 4,5 KB.
- **Markdown letto** (`pvMd`, `drawPvMd`):
  - **Blocchi e pezzi:** per le estensioni di `kMdExt` (`.md`, `.markdown`, fuori da `kTextExt`).
    Non usa `syn` e `nodes`: scrive `PvRes::md`, i blocchi in ordine (`MdBlock`: tipo, livello del
    titolo, livello di elenco e di citazione, spazio sopra, segno della voce), e `PvRes::mdRuns`, i
    pezzi di testo visibile di ogni blocco (`MdRun`: intervallo del file e stile `MS_*`). I segni
    (`#`, `**`, `` ` ``, `[](url)`, i `>`) restano fuori dai pezzi, quindi selezione e copia
    restano offset nel file; l'a capo dentro un paragrafo è un pezzo `MS_SOFT` (uno spazio), quello
    che resta `MS_HARD`.
  - **Due passaggi in `MdParse`:** le righe vere (non quelle spezzate a `kPvLineMax`) in blocchi,
    con le regole di CommonMark semplificate (citazioni e elenchi come contenitori, righe "pigre",
    titoli `#` e sottolineati, codice recintato e rientrato, linee, tabelle, intestazione YAML come
    nel file, HTML a blocchi; prima si raccolgono le definizioni dei riferimenti);
    - poi gli stili in linea di paragrafi e titoli, sulle righe unite: `\`, codice, `<indirizzo>`,
      link e immagini con una pila delle `[` (un'immagine dentro un link, come i badge, è l'una e
      l'altro), indirizzi scritti per intero, e `*` `_` `~` con le regole di CommonMark (chi apre e
      chi chiude, la regola del 3, `bottom` contro i testi pieni di segni, riportato dentro la pila
      quando la pila cala: senza, `_a* b_ *c*` lascerebbe `*c*` coi segni);
    - i vettori di lavoro si riusano da un paragrafo all'altro. Le colonne del rientro vengono da
      due regole di CommonMark, `kMdTab` (la tabulazione arriva al multiplo di 4) e `kMdCode` (4
      colonne oltre il contenitore sono un codice), in `mdIndent`, che con un limite fa anche
      `mdSkipCols`.
  - **Definizioni dei riferimenti:** si raccolgono riga per riga prima dei blocchi
    (`MdParse::defs`: un riferimento può venire prima), e una riga così può stare in un codice,
    nell'intestazione YAML o dentro un paragrafo, dove non vale. I blocchi segnano quelle vere
    (`found`, dove una definizione comincia un paragrafo): sono tra quelle raccolte, quindi se sono
    tante quante i link sono giusti; se no `pvMd` rilegge il file con quelle vere (i blocchi non
    dipendono dalle definizioni). Il costo raddoppia solo per i file con una definizione finta.
  - **Testi fatti apposta:** tre limiti tolgono i tempi quadratici (tokenizer da solo, 120–240
    mila caratteri in un paragrafo; tra parentesi il tempo senza il limite e con):
    - un'etichetta (`[testo][]`, `[etichetta]`) si confronta solo fino a `kMdLabelMax` (999)
      caratteri, come in CommonMark (`[` e `]` annidati con una definizione nel file: oltre 14 s,
      3,9 ms);
    - dopo un link le `[` ancora aperte non fanno link, segnate con l'altezza della pila (`linkOff`)
      invece di rigirarla (`[[[…[a](b)[a](b)…`: 135 ms, 2,0 ms);
    - le destinazioni (`dest`) di un paragrafo guardano in tutto al più `kMdDestScan` (16) caratteri
      per carattere del paragrafo, poi i link sono testo (`[a](` ripetuto: 9,0 s, 7,0 ms; `[a](u (`
      ripetuto: 1,2 s, 3,9 ms). In un testo vero ogni destinazione si chiude presto;
    - costano 0,16 ms (6%) su `md_252k.md` (tokenizer da solo), quasi tutti da come il compilatore
      dispone `inl` (`dest` divisa in due funzioni costava altri 0,1 ms); tenuti da Zyruel
      (CLAUDE.md, principio 2): 0,16 ms su un thread, solo per i Markdown, contro secondi sul thread
      con i file fatti apposta.
  - **Tabelle (`MD_TABLE`):** una riga con `|` e sotto la riga `| --- |` con le stesse celle
    (`mdTableSep`, che dà l'allineamento di ogni colonna; `mdCells` divide una riga come GitHub:
    `|` ai lati facoltative, `\|` non divide). `tableRow` scrive per ogni colonna un pezzo vuoto
    `MS_CELL` con l'allineamento (`MS_LEFT`, `MS_CENTER`, `MS_RIGHT`) dove sta la `|` prima della
    cella;
    - poi il contenuto con gli stili in linea (`inl` su una sola riga; `inCell` nasconde il `\` di
      `\|` anche nel codice); l'intestazione con `MS_BOLD`; tra due righe `MS_HARD`, e la riga `|
      --- |` resta fuori dai pezzi;
    - ogni riga ha le celle dell'intestazione (quelle che mancano vuote, quelle in più non scritte).
      La tabella finisce a una riga vuota o a un altro blocco (`starts`, in comune con `interrupts`,
      o una voce di elenco).
  - *Misurato, tokenizer* (1.0.0-beta.10, `prove\formattata-tokenizer.py`, mediana di 21 giri,
    file finti di `prove\formattata-prova.py`): 0,11 ms su 10 KB, 2,8 ms su 252 KB (7 484 blocchi,
    21 381 pezzi), 2,9 sul tagliato a 256 KB, 3,1 ms su 170 KB pieni di segni senza chiusura;
    `md_tabelle_252k.md` (941 tabelle, 45 591 pezzi) 2,7 ms; sulla stessa macchina
    `pvJson` 0,56 ms e `pvXml` 0,73 sui loro 252 KB;
    - più caro perché passa il testo più volte (0,74 ms i blocchi, il resto gli stili e i pezzi).
      Stima, non misurata: circa 0,4 MB tra blocchi (24 byte l'uno) e pezzi (12 byte) per il file da
      252 KB.
  - **Disegno (`drawPvMd`):** `mdLayout` impagina sul thread UI tutto il documento in righe visive
    (`MdLine`: y, altezza, linea di base) fatte di pezzi (`MdPiece`: un tratto di `MdRun` con la x
    e il carattere), più un `MdBox` per blocco (righe, rientro, alto e basso). A capo sulle parole
    col carattere di ogni pezzo (`MS_SOFT` è uno spazio, `MS_HARD` va a capo); si rifà solo quando
    cambiano contenuto, larghezza o caratteri (`F.fontGen`);
    - il disegno cerca con due ricerche binarie la prima riga visibile e il primo blocco che finisce
      sotto il bordo alto (non quello della prima riga: il margine in fondo a un codice, o lo spazio
      della barra di una tabella, si vede anche con le righe del blocco tutte sopra), parte da lì e
      ritaglia il corpo (`clipBegin`);
    - lo scorrimento è in pixel (`PV.mdY`, `mdScroll`). Il ciclo che manda a capo è `mdWrap` (pezzi
      di un intervallo di `MdRun` tra due x, una funzione per ogni riga), usato per i blocchi e per
      le celle. Misura e disegno passano da `mdAdv`: i caratteri di controllo (`monoBlank`) sono
      spazi anche fuori dal carattere dell'anteprima, e non si disegnano.
  - **Caratteri:** quelli del Markdown (`FS`, `SF_*` in `text.cpp`: Semibold, corsivo, Semibold
    corsivo, titoli 1 e 2) si creano al primo uso e si liberano con `styleReset` quando
    l'anteprima passa ad altro; nell'atlante ogni glifo è alto quanto il suo carattere
    (`glyphRaster` con l'altezza), così i titoli non ingrandiscono gli altri.
  - **Tabelle, impaginazione (`mdTableLayout`):** ogni riga della tabella è una `MdLine` coi pezzi
    di tutte le sue celle in ordine di file, così ricerca binaria, selezione, triplo clic (`brk`) e
    copia restano quelli dei blocchi; `MdPiece::y` porta la riga di testo dentro la cella (0 fuori
    dalle tabelle, e il disegno usa sempre `ly + p.y + ln.base`);
    - le colonne: per ogni cella la parola più lunga e il testo su una riga (con i margini del
      codice in linea, come `mdWrap`); larghe quanto il testo se la tabella ci sta, altrimenti tra
      le due misure in proporzione a quanto possono cedere; se non bastano neanche le parole, ognuna
      alla sua parola più lunga e la tabella scorre di lato;
    - le x delle linee verticali in `PV.mdC` (`MdBox::c0`, `nc`), l'altezza di una riga di testo in
      `MdBox::sub` (dai caratteri usati in tutta la tabella). Il pezzo `MS_CELL` ha la x dell'inizio
      della cella: da lì contano le tabulazioni nel disegno, nel clic e nella selezione. Due pezzi
      di codice di seguito (il `\` nascosto di `\|`) hanno un fondo solo: in `mdWrap` il secondo
      riprende il margine del primo.
  - **Tabelle, mouse e copia:** `mdCellHit` cerca la colonna tra le linee, poi la riga di testo
    più vicina, poi il carattere (`mdPieceHit`, lo stesso di `mdHit`); il doppio clic si ferma alla
    cella (un `MS_CELL` proprio sull'offset vuol dire la cella vuota solo se lo è: `a|b` a destra di
    "a" prende "a"); `mdCopy` mette `\t` per ogni `MS_CELL` tranne il primo di una riga.
  - **Tabelle, memoria:** i vettori di lavoro (celle, righe, misure delle colonne: `MdTableWork`)
    si riusano da una tabella all'altra in `PV.mdTW` e si liberano con l'impaginazione quando
    l'anteprima passa a un altro contenuto (`pvSetResult`). *Perché non `static`:* terrebbero per
    sempre la capacità della tabella più grande vista.
  - **Tabelle che scorrono:** `mdTableLayout` scrive in `MdBox::sxMax` quanto la tabella è più
    larga della parte che si vede (dal rientro al bordo destro del testo; 0 se ci sta) e in
    `MdBox::grid` dove finisce la griglia; sotto, `GAP_S` + `EDGE` per la barra. Lo scorrimento è
    in `PV.mdSX`, uno per blocco: `mdLayout` lo tiene e lo limita al massimo nuovo (cambio di
    larghezza), `onPreviewResult` lo svuota per un altro file; `mdSetX` lo sposta, sempre a pixel
    interi;
    - il disegno sposta i pezzi, la griglia e la selezione della tabella di `mdSx` (`ox` in
      `drawPvMd`) dentro un `clipBegin` suo (due draw call in più per tabella tagliata a schermo),
      salta i pezzi fuori dalla parte che si vede, poi rimette il ritaglio del corpo e disegna ombra
      e barra (`drawMdTableEdges`: l'ombra a strisce di 1 px con alfa crescente, perché non c'è una
      primitiva per le sfumature; la barra con `drawPanelScrollH`, `core/draw.cpp`).
  - **Tabelle che scorrono, mouse:** `mdHit` porta la x dentro la parte che si vede e aggiunge lo
    scorrimento prima di `mdCellHit`; `mdTableAt` trova la tabella sotto il punto (ricerca binaria
    sui `MdBox`), `mdBarAt` la sua barra; la geometria del cursore è `panelThumb` (`render.cpp`),
    la stessa del disegno, attraverso `mdBar`. La tabella sotto il mouse è `PV.mdHot`
    (`previewTableHover`, da `WM_MOUSEMOVE` e dopo la rotellina), con la dissolvenza
    `PV.mdBarFade` aggiornata in `drawPreviewBody`; trascinando la selezione è quella della riga
    sotto il mouse (`mdLineTable`, in `pvDragCaret`, anche quando è il testo a scorrere sotto il
    mouse fermo, da `pvSelTick`);
    - `WM_MOUSEHWHEEL` e Maiusc+`WM_MOUSEWHEEL` vanno a `previewHWheel` (frazioni dei touchpad
      sommate in `PV.hwheelAcc`); la barra si trascina con `PV.barDrag` (cattura del mouse, chiusa
      da `pvSelDragStop` come la selezione); `pvSelTick` fa scorrere di lato con `mdSelTickX`, con
      la velocità del verticale.
  - **Selezione:** due offset in `PvRes::text`, come nel testo semplice. `mdLayout` scrive in ogni
    `MdLine` dove comincia e finisce nel file il testo che si vede (`s0`, `s1`; una riga vuota dove
    sta: l'a capo del codice, o il pezzo vuoto che il tokenizer dà a una linea) e se finisce con un
    a capo vero (`brk`: `MS_HARD` o la fine del blocco) e non perché il testo va a capo da solo. Gli
    offset delle righe crescono: copia e disegno trovano la prima riga con una ricerca binaria;
    - `mdHit` porta il punto all'offset (la riga con una ricerca binaria sulle y, nel vuoto tra due
      righe la più vicina; poi i pezzi, che i segni nascosti non hanno; `under` per il carattere
      sotto il mouse del doppio clic); `mdSelectWord` allarga la parola sui pezzi del blocco
      (`MdRun`) attraversando i segni nascosti ma non `MS_SOFT` e `MS_HARD`; `mdSelectPara` va fino
      ai `brk`; `mdCopy` mette i pezzi com'è nel file, `MS_SOFT` come spazio e `\r\n` dopo una riga
      `brk` se la selezione va oltre il suo `s1`;
    - `pvTextHit`, `previewTextDown`, `previewTextDblClk`, `pvSelTick` (scorrimento in pixel con
      `mdScroll`, a righe di testo normale come la rotellina) e `previewTextCopy` scelgono con
      `pvIsMd`.
  - **Selezione, disegno** (`lineSel` in `drawPvMd`): un rettangolo per riga, dal primo all'ultimo
    punto selezionato (i margini del codice in linea e i segni nascosti in mezzo non lasciano
    buchi), alto fino alla riga dopo dello stesso blocco; prima il fondo del codice in linea, poi la
    selezione, poi i glifi. L'a capo largo uno spazio si disegna con la stessa condizione con cui
    si copia (`brk`, `s1`): quello che si vede è quello che si copia.
  - *Misurato, finestra* (1.0.0-beta.10, build MSVC di prova, RTX 5070 Ti, 2560×1392 a 175%,
    finestra ingrandita, anteprima a destra, file di `prove\formattata-prova.py`):
    - `md_252k.md`: decodifica (F12, lettura e tokenizer, sul thread) 3,2–3,7 ms, contro 0,4 dello
      stesso file come testo semplice; impaginazione la prima volta 2,4–2,7 ms (comprende la
      rasterizzazione dei glifi dei caratteri nuovi), dopo un cambio di larghezza 0,92–1,06 ms;
      preparazione del frame scorrendo con la rotellina 0,18 ms (peggiore 0,45), con tutto
      selezionato 0,19 (peggiore 0,34), trascinando la selezione con lo scorrimento automatico 0,16
      (peggiore 0,45); oggetti GDI 68 col `.md` aperto, 64 dopo su un altro file (i caratteri si
      liberano);
    - `md_tabelle_252k.md`: decodifica 3,1 ms; impaginazione la prima volta 2,96 ms (con i glifi),
      dopo un cambio di larghezza 1,56 ms (circa 10 400 righe di tabella); preparazione del frame
      scorrendo con la rotellina tra le tabelle 0,13–0,20 ms;
    - `md_tabelle_larghe_252k.md` (184 tabelle da 16 colonne, 7 tagliate a schermo, anteprima
      larga circa 1290 px): impaginazione 1,61–1,76 ms dopo un cambio di larghezza; preparazione
      del frame scorrendo di lato con la rotellina 0,31–0,36 ms (peggiore 0,48), in verticale
      nella stessa finestra 0,24–0,32: lo scorrimento di lato non costa di più; lavoro della GPU
      0,09 ms; `WM_MOUSEHWHEEL` 0,31 ms il più lento;
    - memoria privata in finestre nuove (`prove\memoria.ps1`, il file selezionato all'avvio):
      88,1 MB col Markdown letto, 75,8 con lo stesso file come testo semplice, 84,1 col Markdown da
      10 KB, 83,9 con l'anteprima di una cartella; circa 4 MB tra il file da 10 KB e quello da
      252 KB crescono col file. Stima, non misurata: la selezione aggiunge 12 byte per riga visiva
      (`s0`, `s1`, `brk`).
  - *Misurato, atlante dei glifi* (29/11, build MSVC di prova, schermo a 100%, una finestra nuova:
    `md_252k.md` fatto scorrere per 400 scatti, poi `md_10k.md`, `md_tabelle_252k.md` e
    `md_tabelle_larghe_252k.md`): svuotato 0 volte; impaginazione di `md_252k.md` 2,22 ms la prima
    volta (coi glifi da rasterizzare), oggetti GDI 68. Rifatto il 4/12, sempre a 100%, con
    l'anteprima in basso (finestra 1684 × 1142): svuotato 0 volte, oggetti GDI 68 (picco 81). A
    175% è in `prove\da-verificare.md`.
  - *Misurato, copia* (30/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%, finestra ingrandita
    2560×1392, Ctrl+A e tre volte Ctrl+C; F12 "anteprima: copia del testo (UI)", coi caratteri: il
    testo da copiare, `mdCopy` o il pezzo del testo semplice, e la partenza del thread degli
    appunti, `clipSetText`): `md_252k.md` (249 KB, 194.403 caratteri) 0,23–0,34 ms;
    `md_tabelle_252k.md` (247 KB, 174.968 caratteri, negli appunti con 10.340 tabulazioni)
    0,45–0,53 ms. È anche il messaggio più lento (`WM_KEYDOWN`, 0,34 e 0,53 ms). La scrittura negli
    appunti, sul suo thread, non è misurata.
- **Cartelle:** il contenuto ordinato come la lista, al massimo `kPvDirMax` (5000) voci o
  `PREVIEW_DIR_READ` (300 ms, `theme.h`) di lettura. Il `Listing` letto passa alla **lista
  dell'anteprima** (`PV.pane`, un `ListPane`), che è una seconda lista vera (sotto).
- **La lista dell'anteprima: lo stato scambiato.** Tutto il codice della lista (geometria delle
  voci, disegno, selezione, rettangolo, menu, comandi, trascinamento, rinomina, tastiera) lavora
  sui campi di `App` (`A.cur`, `A.view`, `A.sel`, la geometria). Come le schede (`TabState`),
  l'anteprima tiene i suoi in un `ListPane` e li **scambia** con quelli di `App` per la durata di
  un `PaneScope` (`paneSwap`, O(1): vettori e stringhe si spostano). Così `drawListItems`,
  `layoutItems`, `itemAt`, `menuOpen`, `mqPress`, `dragPrepare`, `beginRename`, `onKey`… valgono
  anche per l'anteprima senza saperlo.
  - **Le due basi della lista:** `ListPane` (la lista) e `ListNav` (la sua navigazione: cronologia,
    caricamento, osservatore, voce attesa alla rilettura), tutte e due in `PaneState`, la base di
    `App` (il riquadro attivo, sezione "Riquadri"). `paneSwap` scambia la base `ListPane` intera, in
    una riga; `ListNav` non si scambia, quindi nello scope `A.loading` e `A.gen` restano della
    principale (`notice`, `hereNow`, `selMark` li leggono da lì). Gli stati del mouse (gruppo e
    destinazione premuti, `groupHover`) restano in `App`: la pressione si scrive nello scope e il
    rilascio si legge fuori.
  - *Misurato* (8/12/2026, z-f-dev MSVC, monitor a 175%): avvio (`avvio-confronto.sh`, 10 giri)
    contenuto 49,2 ms, icone 79,8, frame 0,09 ms; memoria privata di una finestra nuova sulla
    cartella di prova 75,6 MB. Uguali alla build con lo scambio campo per campo, entro il rumore.
  - **Regola:** fuori da un `PaneScope` `App` è sempre la lista principale. Quello che riguarda
    solo lei (`navigate`, `requestRefresh`, `layout`) chiesto da dentro uno scope non si fa lì:
    `navigate` mette il lavoro in `g_paneAfter`, eseguito all'uscita dallo scope (e aprire una
    cartella o uno zip dell'anteprima diventa `tabNew` in background: nell'anteprima non si
    scende); `requestRefresh` e F5 rileggono l'anteprima (`previewRefresh`).
  - **Stati che durano oltre un messaggio:** ricordano a chi appartengono e rientrano nello scope
    quando riprendono: menu (`PopupMenu::preview`, `forPath`: se intanto la cartella è cambiata non
    si esegue, tranne il menu della vista, che è del pannello), rettangolo (`MQ.preview`),
    trascinamento (`DD.preview`, e `DD.targetPreview` per la destinazione), tooltip (`T.preview`),
    rinomina e nuova cartella (`onFsDone` guarda in quale cartella è successo: `PV.selectAfter`,
    `PV.renameAfter`), menu della shell (`onShellMenu`, Aggiorna e Rinomina).
  - *Perché lo scambio:* passare la lista come parametro a ogni funzione avrebbe toccato centinaia
    di righe in una dozzina di moduli, col rischio di rompere la lista; lo scambio riusa ogni riga
    (principio 4) e il costo è di un paio di scambi per frame.
  - **Cicli modali:** niente che pompi messaggi gira dentro uno scope. Il trascinamento prepara
    l'oggetto nello scope (`dragPrepare`) e chiama `SHDoDragDrop` dopo averlo chiuso: nel ciclo
    arrivano timer, risultati dell'anteprima e la molla delle schede, che devono trovare `App`
    com'è sempre. Per sicurezza `render`, `layout`, `tabActivate` e `onPreviewResult` dentro uno
    scope rimandano all'uscita. *Perché:* il disegno nel ciclo, con lo stato scambiato, cancellerebbe
    il `Listing` della lista principale.
  - **Disegno:** `pvPaneLayout` calcola la geometria nello scope (`layoutItems(!A.prevBottom, …)`:
    in Dettagli niente Destinazione, perché i collegamenti dell'anteprima non si leggono, e a
    destra nemmeno Data), poi `drawListItems` disegna dentro un **ritaglio** (`clipBegin`/`clipEnd`
    in `gfx.cpp`: uno stato del rasterizzatore con lo scissor, due draw call in più) perché le voci
    che scorrono, in Elenco anche in orizzontale, non sconfinino.
  - **Tastiera:** `PV.keys` (clic nel pannello, Tab). `onKey` apre lo scope tranne che per i tasti
    della finestra (schede, cronologia, pannelli, Vai a, annulla, F12); `onChar` scrive nel filtro
    di chi ha la tastiera. Il campo del filtro (`fltX`, `fltW`, la ×, `fltLayout`; sotto il mouse `tableFilterFieldAt`),
    la sua misura per F12 (`filterMs`) e i contatori della barra (`ViewCounts`, `viewDirs`) sono
    nello stato scambiato, e `drawBarFilter` (`render.cpp`, con `tableFilterBarDraw` del motore)
    lo disegna per la lista e, nello scope, per l'anteprima.
  - **Osservatore:** un secondo osservatore (`previewWatch` in `watch.cpp`, messaggio
    `WM_APP_PVCHANGED`, timer 17 per raggruppare le notifiche) segue la cartella mostrata, solo
    sulle unità locali e non dentro uno zip (lo dice `zipLen` del `Listing`, non il nome: una vera
    cartella "Backup.zip" si osserva);
    - in rete si rilegge dopo le operazioni di [z]f (`onFileJob`, anche annulla e ripeti,
      `onFsDone`) e dopo i comandi della shell e i rilasci passati a lei (`onShellMenu` con
      `SmRes::invoked`, `onShellDrop`);
    - un osservatore perso (`WATCH_LOST`) non riparte da solo, come quello della lista: su un file
      system che lo perde subito rileggerebbe ogni `WATCH_BATCH`; riparte con un'altra cartella o
      con F5, dato nell'anteprima o nella lista (`refreshNow`: F5 è "rileggi tutto").
  - **Rilettura:** `pvPaneSet` rilegge con lo stesso codice della ricarica della lista
    (`listReload`, nel suo PaneScope): selezione per nome, cursore, scorrimento, filtro e la
    rinomina in corso. `previewRefresh` non supera una richiesta in corso: se il cursore è già su
    un'altra voce non fa niente (rifare la richiesta di un'immagine grande la annullerebbe a ogni
    notifica), e se una rilettura è ancora in corso la prossima parte quando arriva
    (`PV.refreshGen`, `PV.refreshAgain`), come `refreshAgain` della lista. Il trascinamento premuto
    nell'anteprima confronta il percorso della cartella, non il `Listing`: una rilettura della
    stessa cartella non lo ferma.
  - **F12** mostra l'osservatore ("anteprima: aggiornamento automatico", notifiche e riletture) e
    l'ultima rilettura, dalla prima notifica al risultato applicato; una notifica a cui
    `previewRefresh` non dà seguito (cursore già altrove) si dimentica, così la rilettura dopo non
    si misura da lì. *Misurato* (1.0.0-beta.8, cartella locale di 34 file, file creati da fuori uno
    alla volta): ultima rilettura 58–71 ms, di cui 50 il raggruppamento `WATCH_BATCH` e 0,1–0,2 la
    lettura sul thread; il resto è il timer e il frame. Come la ricarica della lista (62 ms nella
    stessa prova).
  - *Misurato, disegno* (F12, "anteprima: voci di una cartella"; RTX 5070 Ti, 2560×1392 a 175%):
    lista in Icone medie e anteprima in Icone grandi insieme, frame 0,12 ms (peggiore 0,24
    scorrendo l'anteprima mentre arrivano le icone), voci dell'anteprima 0,01 ms. Avvio
    (`prove\avvio.bat`, 1.0.0-beta.6, anteprima aperta): contenuto visibile in mediana a 78 ms,
    prima icona a 105, primo fuoco 11.
- **Tutto il resto** e le unità: l'icona grande della shell (`pvBigIcon`) e le righe del tooltip.
  I file solo online non si leggono.
- **Thread:** lettura e decodifica su un thread per richiesta, con un contatore di generazione. Un
  thread alla volta: delle richieste in attesa vale solo l'ultima, quindi tenendo premuta una
  freccia non si accoda niente; dopo `PREVIEW_SLOW` (300 ms) una lettura lenta, per esempio in
  rete, non trattiene la successiva, che parte su un altro thread. WIC si carica solo alla prima
  immagine, sul thread. Sul thread dell'interfaccia resta solo la texture, una per immagine, grande
  al massimo quanto il pannello.
- F12 mostra lettura, decodifica e texture dell'ultima anteprima.
- **Posizione: a destra o in basso** (`A.prevBottom`).
  - **Rettangolo:** `layout` calcola una volta il rettangolo del pannello (`prevX`, `prevY`,
    `prevW`, `prevH`; `prevW` 0 se non si vede, in tutte e due le posizioni) e `footY`, il fondo
    della barra di stato della lista (la finestra, o l'inizio dell'anteprima in basso);
    - il resto chiede a loro: `inPreview` per i punti nel pannello, `barTop` per la barra in
      fondo della lista di `App` (quella principale a `footY`, nel `PaneScope` la banda
      dell'anteprima in fondo alla finestra), `inListFoot` per barra dei tempi e di stato; `pvGeom`
      e `pvPaneLayout` partono dal rettangolo;
    - *perché un rettangolo:* la posizione sta in `layout`, e una terza posizione toccherebbe solo
      lì.
  - **Bordo:** lo stesso `EDGE_PREVIEW`: `edgeVertical` dice se si trascina in verticale
    (cursore ↕), `colChosen` dà `prevHeight` o `prevWidth`, ognuna salvata a parte. In basso il
    pannello riempie il suo fondo di `C_BG`: le voci della lista non sono ritagliate, e una cella di
    Icone che scorre oltre la barra di stato verrebbe vista sotto.
  - **La scelta:** `CH_PREVIEW_POS` (˅ accanto a ◨, `chrome.cpp`) apre `menuOpenPreview`; le
    voci, il selettore delle opzioni e Alt+Shift+P (`M_PREVIEW_SWAP`, che alterna le due
    posizioni) chiamano `previewPlace`, che salva e rifà il layout.
  - *Misurato* (F12; RTX 5070 Ti, 2560×1392 a 175%, anteprima in basso in Icone medie scorrendo
    una cartella da 2000 file): frame 0,12 ms (peggiore 0,28), voci dell'anteprima 0,02 ms
    (peggiore 0,07): come a destra.

**Perché così.** Leggere l'inizio di un file solo online lo scarica: con `prove\online-prova.cpp`
in una cartella di segnaposto (anteprima aperta e cursore su ogni voce, tooltip su un JPEG)
nessun file si scarica.

**Misurato:**

- una foto da 24 MP in 13–15 ms, un PNG 4000×3000 in 11 ms; 256 KB di UTF-8 in 1,5 ms; una
  cartella di 3.001 voci in 2 ms;
- creazione di WIC 1,8 ms; il codec WebP la prima volta 80 ms;
- frame con il pannello aperto su un testo lungo 0,11 ms; texture di un'immagine 0,08 ms.

## Dimensione delle cartelle

**Come funziona** (`dirsize.cpp`; opzione "Dimensione delle cartelle nella colonna",
`dimensione_cartelle`).

- Un thread somma i file sotto una cartella senza seguire junction e collegamenti, come Explorer.
  Parte dopo il primo frame.
- Il tooltip lo chiede subito (`DS_TIP`): il totale si aggiorna ogni `DS_PROGRESS` (100 ms,
  `theme.h`) mentre cresce, e si ferma se il mouse va altrove.
- La colonna Dimensione conta in background, con priorità di I/O bassa, le sottocartelle della
  cartella aperta nell'ordine della vista; con il filtro o i gruppi per Dimensione, dopo di loro,
  anche quelle che la vista non mostra perché non ancora contate (filtro per colonna, sopra). Il
  thread UI tiene gli indici delle voci e passa al thread i percorsi a pezzi di `kDsChunk` (256):
  finito un pezzo, il thread lo dice con `WM_APP_DIRSIZE` e `dirSizeRefill` gli dà il successivo.
  *Perché a pezzi:* i percorsi tutti insieme sono 8 MB in WinSxS.
- I risultati restano in memoria per `DS_FRESH` (un minuto), con le sottocartelle dirette, così
  entrando ci sono già; una copia, uno spostamento, un'eliminazione o una ricarica li dimenticano
  prima. Una ricarica dimentica la cartella aperta e quelle sopra (`dirSizeForget`).
- F5 fa anche scadere le sottocartelle dirette (`dirSizeExpireSubs`), perché l'osservatore non vede
  un file messo dentro di loro. Scadute e non tolte: colonna, ordine per Dimensione (`dirSizeFill`,
  alla rilettura) e gruppi tengono il vecchio totale finché la coda, o in rete e nell'anteprima il
  tooltip, non dà il nuovo; un conto in corso della cartella o di una sottocartella diretta si rifà
  (`runStale`). Si segna solo la cartella (`DS.staleBefore`): `dsFresh` confronta l'ora del totale
  con quella della sua cartella (`DirSize::parent`). *Perché:* toccare ogni voce costava 5–6 ms a F5
  in WinSxS. Misurato (WinSxS, 30.734 voci, 4 volte F5): 0,01 ms.
- La cache ha per chiave un hash a 64 bit del percorso in minuscolo (`dsHash`), non il percorso:
  circa 100–150 byte a voce invece di 350. Due percorsi con lo stesso hash si confonderebbero, con
  una probabilità di circa 3·10⁻¹⁰ su 100.000 cartelle. Oltre `kDsCacheMax` (50.000) voci il
  thread, quando non ha altro da fare, toglie le scadute (`dsTrim`, al massimo ogni
  `DS_TRIM_EVERY`, 15 s), tranne le sottocartelle della cartella aperta, che la colonna mostra. Lo
  fa a blocchi di bucket, quindi il thread UI non aspetta il lock più di un blocco.
- Le unità di rete e ottiche (`slowPath`) si contano solo a richiesta (tooltip).

**Misurato:** tutto C:\ (18 cartelle) in 14,4 s sul thread, con i frame a 0,12 ms (peggiore
0,35). WinSxS (30.734 cartelle): contate in 6 s, 41.000 voci in cache, da 4 a 6 MB. La pulizia,
con soglie più basse, toglie 2.842 voci su 10.266 in 0,6 ms, con il lock tenuto al massimo 0,17 ms
per blocco.

## Barra laterale

**Come funziona** (`sidebar.cpp`; aspetto, menu e comportamento in `DESIGN.md`, "Barra laterale").

- **Il componente del motore** (`core/sidebar.cpp`; regole in `docs/core/DESIGN.md` §7, "Barra
  laterale"). Il contenuto e l'hit test restano dell'app, perché il contenuto è suo:
  - lo stato è in `UI.sidebar` (`Sidebar`: aperta, larghezza scelta e mostrata, scorrimento, elemento
    sotto il mouse con la sua `HoverFade`); `barra_laterale` e `barra_laterale_larghezza` sono
    chiavi del motore in `impostazioni.txt`, della finestra e non mandate alle altre;
  - layout e geometria: `sidebarLayout` (con `sidebarMaxW`: lo spazio che l'app deve tenere),
    `sidebarShow`, `sidebarContentY`, `sidebarSectionH`, `sidebarChevronX`, `sidebarIn`; lo
    scorrimento con `sidebarWheel` e `sidebarScrollClamp`, con l'altezza del contenuto data dall'app;
    `sidebarHoverSet`;
  - il bordo: `sidebarEdgeAt`; per il gesto dei bordi (`tableDragStart/Move/End`) l'E dell'app chiama
    `sidebarChosen`, `sidebarShown`, `sidebarWidthSet`; `sidebarEdgeReset` per il doppio clic;
  - il disegno, con una penna che scende: `sidebarDrawBegin`, `sidebarSection`, `sidebarNote`,
    `sidebarChevron`, `sidebarRow` con `SidebarRow` e un lambda per ciò che l'app mette sulla voce
    prima del nome (`SidebarRowAt`);
  - prova: `prove/motore-minimo.cpp`. Misurato (`--prova-avvio`, 100%, con la barra): frame 0,05 ms
    (mediana), 0,07 ms (90%).
- **In [z]f** (`sidebar.cpp`) restano il contenuto e ciò che è solo suo: le voci (`SideItem`) e la
  loro geometria (`sideFavY`, `sidePcY`, `sideItemY`, `sideContentH` per lo scorrimento del
  motore), l'hit test (`sideHit`, dentro `sidebarIn`) con gli indici di hover (voci da 0, -3 il
  titolo "Preferiti", -2 la freccia di Questo PC), e in `drawSidebar` cosa mostra ogni voce
  (`SidebarRow`: corrente, unità che la contiene, icona attenuata di un preferito nascosto, spazio
  libero e barra d'uso, " (C:)" che resta) con il lambda per cestino, "Togli?", glifo e anello.
  - La larghezza massima lascia i minimi dei riquadri (`sideKeep`, `app.cpp`); il bordo è
    `EDGE_SIDE` dei bordi di [z]f (`FileEdges`), che passa alle funzioni `sidebar*`.
  - Misurato (12/12/2026, 100%, `build\z-f-dev.exe` contro la build senza il componente, stessi
    dati, `prove\finestra-prova.py`): nella barra 0 pixel diversi su 17 foto (scorsa, sezioni
    chiuse, bordo trascinato e rimesso, voce corrente, riordino, nascosta e riaperta, nascosta da
    `schede.txt`), in 15 tutta la finestra uguale; frame 0,14–0,16 ms di mediana nelle due build.

- **All'avvio**, `sideFastRun` (solo kernel32) legge i file di [z]f (vedi "File di [z]f e
  impostazioni") e le lettere delle unità, così il primo frame mostra già la barra. Nomi
  localizzati ("Documenti"), etichette e spazio libero arrivano dopo il primo frame, in due tempi:
  - `sideRun` legge le voci locali: unità fisse, rimovibili e RAM e i preferiti su di esse;
  - `sideSlowRun` legge le voci lente secondo `slowPath` (unità di rete e ottiche, percorsi di
    rete e preferiti su di loro), una voce alla volta, consegnata appena pronta e abbinata per
    percorso e tipo alle voci attuali. Ne gira uno alla volta: le richieste arrivate intanto ne
    fanno uno alla fine. Una lettura che fallisce (disco tolto, server spento) azzera nome e
    spazio, come un'unità vuota. I nomi dei preferiti cambiati si salvano una volta, a fine giro;
  - F12 mostra i due tempi ("barra laterale: voci locali", "rete e ottiche" con il numero di voci).
- **Voci non raggiungibili** (`SideItem::offErr`, `sideOff`, `sideNetResult`): l'errore di
  Windows dell'ultima lettura di una voce di rete.
  - **Alla lettura** lo scrive `volumeRead`: una radice di rete che non si legge, per qualunque
    motivo; per un percorso di rete il percorso intero, che su una condivisione dice la cartella
    stessa (un collegamento DFS, un accesso negato lì), e la radice del volume (`volumeOf`) solo se
    Windows risponde 144, `ERROR_DIR_NOT_ROOT` (`C:\Users\` lo dà, `\\localhost\C$\Users\` no).
    *Perché:* un percorso che si apre non deve avere il glifo;
    - per i preferiti di rete lo scrive `sideSlowRun`, con un `GetFileAttributesW` prima del nome
      dalla shell, solo per gli errori di `netBlocked` (rete che non risponde, credenziali
      rifiutate): una cartella sparita o un accesso negato non dicono niente della condivisione. Un
      preferito su un'unità trovata non raggiungibile nello stesso giro non aspetta di nuovo la
      rete, e per una voce non raggiungibile il nome dalla shell si salta.
  - **A ogni navigazione e rilettura** (`onListing` → `sideNetResult`): fallita con `netBlocked`,
    segna le voci che contengono la cartella e i preferiti lì dentro; riuscita, rimette a posto le
    voci che la contengono e i preferiti sulla stessa unità o condivisione (`sameShare`, solo testo
    con `volumeOf`); un altro errore non cambia niente.
  - **L'avviso** non serve (`listErrNotice`) se una voce che contiene la cartella, con la sezione
    aperta e la riga tutta nella parte scorsa della barra (`sideRowShown`), spiega l'errore: mostra
    ora proprio questo errore di rete, o è su una lettera che non c'è.
  - **L'ora dello stato** (`SideItem::offAt`, `sideOffSet`): una lettura delle voci lente partita
    prima di una navigazione non lo cambia (`offCopy`). *Perché:* una chiamata partita a server
    spento può tornare con l'errore 20–45 s dopo, quando il server è già tornato.
  - **I codici:** 67 (`ERROR_BAD_NET_NAME`) è anche una condivisione scritta male su un server
    acceso: resta in `netDown` (la voce prende il glifo), ma avviso e tooltip dicono "condivisione
    non trovata". Un server che risponde e rifiuta l'accesso dà 1326 (`ERROR_LOGON_FAILURE`) in
    circa 2 s, non un errore di rete (lo stesso percorso da PowerShell dà 3,
    `ERROR_PATH_NOT_FOUND`). `sideOff` (solo memoria, a ogni frame) aggiunge i preferiti su una
    voce non raggiungibile o su una lettera che non c'è (`ERROR_DEV_NOT_EXIST`): nessuna lettura in
    più sul thread UI.
  - *Misurato* (29/11, F12 "barra laterale: rete e ottiche"): con un preferito su un server che
    non esiste e un percorso di rete che rifiuta l'accesso il giro dura 21.040 ms, quasi tutti
    dell'attesa di Windows sul server che non c'è. Il `GetFileAttributesW` in più per preferito su
    una condivisione raggiungibile non è misurato (nessuna sul PC di prova).
- **Ricollegare** (il glifo o il menu della voce, `sideReconnect` → `netRun`, `NET_RECONNECT`):
  - `WNetAddConnection3W` con `CONNECT_INTERACTIVE`, così se le credenziali mancano o sono
    sbagliate Windows le chiede con la sua finestra (documentazione Microsoft,
    `WNetAddConnection3W`); con `CONNECT_PROMPT` le offre anche se ne ha di salvate, solo quando
    l'errore era di credenziali (per un server spento sarebbe una finestra inutile);
  - la condivisione viene da `sideNetTarget`: quella dell'unità (`SideItem::unc`, con la lettera)
    o del percorso (`volumeOf`). Per una lettera prima si ricollega la lettera; se Windows la dà
    per già assegnata, la sola condivisione (da verificare su un'unità vera).
    `WNetRestoreSingleConnectionW`, che Explorer usa, non ha una pagina nella documentazione: non
    si usa;
  - riuscito: `sideNetResult(…, 0)` toglie subito il glifo, `sideLoad` rilegge spazio e voci, e la
    voce si apre solo se si è ancora nella scheda e nella cartella del clic (`hereNow` alla
    partenza, `stillAt` all'esito, in `tabs.cpp`: le usano anche gli zip in uno zip), altrimenti un
    avviso;
    - durante un caricamento `hereNow` ricorda anche la cartella che si sta aprendo (`A.loadPath`):
      si è ancora lì finché quel caricamento è in corso, o se fallisce e si resta nella cartella di
      prima; non se riesce. *Perché:* il clic sul preferito di una rete spenta resta appeso 20–45 s,
      e "Ricollega…" riuscito intanto deve aprire la voce;
  - senza animazioni l'anello non ha il giro minimo: nessun frame lo toglierebbe allo scadere;
  - F12 "Ricollega (dal clic, thread)": dal clic all'arrivo dell'esito, finestra delle credenziali
    compresa, poi l'esito sul thread UI (`onNetDone`) e il codice di Windows;
  - *Misurato* (30/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%): `\\127.0.0.1\nonesiste` (codice 67)
    3,5–17 ms, una volta 2.077 ms (la prima della sessione, nell'attesa di Windows sul thread); un
    server che non c'è (`\\192.0.2.1\prova`, codice 67) 42.105 ms; l'esito sul thread UI 0,01 ms.
    Riuscito non misurato: sul PC di prova non c'è una condivisione da staccare e riattaccare.
- **Elimina percorso di rete** manda nel Cestino la sua cartella in Network Shortcuts
  (`netPlacesDir`) con `recyclePaths`, quindi si annulla con Ctrl+Z; alla fine del lavoro
  `onFileJob` rilegge la barra, e così dopo Ctrl+Z e Ctrl+Y di un elemento in Network Shortcuts.
  Senza Cestino la shell lo elimina per sempre (dopo la sua conferma, `FOF_WANTNUKEWARNING`):
  `runRecycle` non ha niente da annullare e l'avviso lo dice.
- **Menu e tooltip delle voci:** il "togli" di una voce (etichetta, comando, se si può ora) è in
  `sideRemove`, per i due menu, il tooltip del glifo e il menu di un'unità nella lista di Questo
  PC; "Disconnetti" e "Connetti unità di rete…" sono spente con `g_netBusy`, come "Ricollega…"
  (`netStart` le rifiuterebbe senza dirlo).
  - il menu ricorda la voce (`PopupMenu::side`) e all'esecuzione la ritrova per percorso e tipo
    (`sideFind`, `sideSame`): una rilettura a menu aperto (`WM_DEVICECHANGE`, la fine di
    un'operazione di rete) sposta gli indici, e "Disconnetti" andrebbe all'unità che ha preso il
    posto;
  - il glifo di un preferito sta nella colonna delle frecce (`sidebarChevronX`) e il cestino entra alla
    sua sinistra (`favTrashX`), così il clic sul glifo non cambia bersaglio durante la dissolvenza.
    Il lato del cestino si decide all'ingresso del mouse (`favTrashPinAt`, per percorso, due come
    `HoverFade`: la voce sotto il mouse e quella che esce) e vale finché il cestino si vede; un
    glifo o un anello arrivati dopo vanno alla sua sinistra (`sideGlyphX`), che usano anche disegno,
    clic e menu del glifo.
- **Niente "inserire un disco":** i due thread della barra (`sideRun`, `sideSlowRun`) hanno
  `SEM_FAILCRITICALERRORS` per tutto il thread (`sideNoDiskBox`), non solo per lo spazio: anche il
  nome dalla shell e l'occhiata ai preferiti su un'unità ottica o un lettore di schede vuoto
  potrebbero mostrare la finestra di sistema (documentazione Microsoft, `SetErrorMode`; non provato:
  sul PC di prova non ci sono unità ottiche).
- **Quando si rilegge:** quando si collega o scollega un'unità e quando si torna su [z]f (al
  massimo ogni `SIDE_RELOAD`, 5 s). Un'unità ottica si rilegge solo all'avvio e a
  `WM_DEVICECHANGE` (disco inserito o tolto).
- **Unità di rete:** il nome viene da `SHGetFileInfo` (quello della condivisione o dato
  dall'utente), `\\server\condivisione` da `WNetGetConnection`. mpr.dll si carica solo se c'è
  un'unità di rete o la si usa.
- **Percorsi di rete** di Windows (quelli di "Aggiungi un percorso di rete"): cartelle in
  `%APPDATA%\Microsoft\Windows\Network Shortcuts` con un `target.lnk`, letto dal nostro lettore
  (`netPlacesRead` in `lnk.cpp`, niente shell né rete), anche nella lettura veloce dell'avvio.
  Stanno in `A.drives` con `SideItem::place`, quindi anche in "Questo PC" nella lista, nel menu
  "›" di Questo PC e in "Vai a". Lo spazio lo legge `sideSlowRun`. Il menu di Windows di una di
  queste voci si chiede alla cartella che la contiene (`\\server`), perché Questo PC non sa
  interpretare un percorso intero.
- **Connettere** un'unità di rete apre il dialogo di Windows su un thread, con la finestra di [z]f
  come proprietaria, e poi apre l'unità. **Disconnettere** gira su un thread e non forza: con file
  aperti lo dice. Se la cartella aperta è sull'unità da disconnettere si passa prima a "Questo
  PC", perché il watcher la tiene aperta.
- **Aggiungere un percorso di rete** apre la procedura di Windows ("Aggiunta guidata risorse di
  rete") con il comando che usa Explorer, letto da dove lo legge Explorer:
  `CommandStore\shell\Windows.AddNetworkLocation\command` in HKLM (oggi
  `rundll32 shwebsvc.dll,AddNetPlaceRunDll`). Un thread avvia il processo e aspetta che finisca,
  poi la barra laterale si rilegge (`sideLoad`): la procedura non dice se ha creato qualcosa, e il
  percorso nuovo è una cartella in più in `Network Shortcuts`.
- **Proprietà di Questo PC** apre Impostazioni › Sistema › Informazioni (`ms-settings:about`) su
  un thread.
- **Preferiti** in `%APPDATA%\z-f\preferiti.txt`: una riga per preferito, con il nome mostrato dopo
  un tab (facoltativo; per una cartella è la copia del nome di Windows, che serve alle unità lente,
  e la riscrittura lo rifà: non è un soprannome da scrivere a mano) e, per un file, un altro tab e
  `file` (`percorso\t\tfile` se il nome è quello del file). Una riga senza il terzo campo è una
  cartella, così i file delle versioni senza preferiti-file valgono ancora.
- **File tra i preferiti** (`SideItem::file`; comportamento in DESIGN):
  - **Riconoscerli:** che è un file lo dice `preferiti.txt`, così il primo frame ha l'icona giusta
    senza il disco; `sideRun` (voci locali) e `sideSlowRun` (rete e ottiche) lo correggono
    con un `GetFileAttributesW` per preferito, e il file si risalva se cambia (una riga scritta a
    mano, un file diventato cartella). Gli attributi letti restano in `SideItem::attr` (non si
    salvano) per l'icona;
    - uno zip è un file già dal nome (`readFavFile`, `favToggle`: anche Ctrl+D con lo zip aperto),
      perché `sideSlowStart` non tocca gli zip e su una rete nessuno lo correggerebbe. Un file tiene
      il suo nome: quello della shell perderebbe l'estensione secondo Explorer. `favPlain`
      distingue, dal solo nome, i file che si aprono con la loro app da uno zip, che si apre come
      una cartella (anche in una nuova scheda e in "Vai a").
  - **Aprirli:** `sideOpen` è l'apertura di ogni voce della barra (clic, menu, clic centrale,
    Ctrl+clic): la cartella del file in una nuova scheda con `linkReveal`; il file con
    `favOpenRun`, che prima ne legge gli attributi e poi chiama la shell (`shellOpenNow`, la
    stessa chiamata del doppio clic), e consegna l'esito (`WM_APP_FAVOPEN`);
    - un errore va a `listErrNotice` come per una cartella (il glifo se la rete non risponde,
      altrimenti l'avviso); un file dentro uno zip (solo da una riga scritta a mano) non c'è sul
      disco e finisce lì, senza la shell; riuscito toglie il glifo (`sideNetResult`); se intanto è
      diventato una cartella la corregge e la apre se la scheda è ancora dov'era
      (`hereNow`/`stillAt`), altrimenti l'avviso. Se la shell non lo apre lo dice Windows; il codice
      va solo in F12 ("preferito-file aperto (thread)", dal clic all'esito);
    - *perché un thread suo:* `shellOpenStart` (`shell.cpp`: il doppio clic, un file estratto da uno
      zip, la pagina dell'aggiornamento, le Proprietà di Questo PC) avvia la shell e basta, mentre
      qui prima si guarda il file e si consegna l'esito.
  - **Un'apertura per file** (`g_favPending`): un secondo clic sullo stesso file mentre il primo
    aspetta non lo riapre. "Ricollega…" riuscito lo riapre comunque, e l'apertura di prima diventa
    superata già al clic su "Ricollega…" (`favOpenSupersede`; `FavOpen::stale`, condiviso con la
    sua voce di `g_favPending`): la rete torna proprio con la ricollegatura, e l'attesa vecchia
    finirebbe prima che parta la nuova. L'apertura superata non chiama la shell (il file si
    aprirebbe due volte se la rete torna), il suo esito si scarta anche se arriva dopo quello
    nuovo, e non conta più per l'anello né come apertura in corso.
  - **Un clic durante la ricollegatura** apre lui, e l'esito di "Ricollega…" non riapre: né se il
    clic è ancora in corso (`favOpenLive`) né se ha già finito senza errore
    (`g_favOpenedInReconnect`, i file aperti da un clic tra `sideReconnect` e `onNetDone`);
    - ogni apertura in corso dentro la condivisione ricollegata (da "Ricollega…" sul file,
      sull'unità o sul percorso di rete; dentro con la regola dell'anello, `sideNetTarget` del
      preferito, che porta `G:\…` alla sua condivisione, o con `sameShare` se il preferito non c'è
      più) è segnata (`FavPending::reconnected`): il suo `GetFileAttributes` può essere partito
      prima della connessione, e se torna con un errore di rete (`netDown`) `onFavOpen` riprova con
      `favOpenStart(path, true)` invece di dirlo (un tentativo solo: quello nuovo non è segnato);
    - il file si apre anche se intanto la scheda è andata altrove: il clic di prima, superato, non
      lo aprirebbe più. Non provato a schermo (serve una rete che cade).
  - **L'anello** mentre aspetta (`favOpening`), dopo `LOADING_AFTER` dal clic: il frame in cui
    compare lo chiede il timer 21, armato per lo `spin` più vicino tra le aperture in corso
    (`favSpinTimer`, riarmato a ogni scatto: con più clic di fila ognuno ha il suo).
    `FavPending::spin` dice da quando si vede, e dopo l'esito la voce resta in `g_favPending`,
    finita (`end`), per almeno un giro da lì, se si è visto: per ogni file, non solo per l'ultimo
    cliccato. Un anello che si vede già (dopo "Ricollega…", `again`, o il giro finale
    dell'apertura di prima quando si riclicca) continua senza attesa.
  - **L'icona** è quella che il file ha nella lista (`iconForFile`, con `iconReal` e `iconExt`
    divise da `iconFor`): un tipo con l'icona per file (.exe, .lnk) aspetta gli attributi senza
    icona, così un file solo online non si legge (`onlineOnly`) e non si vede l'icona del tipo
    cambiare in quella vera; un file che i thread non trovano (`SideItem::attr` =
    `INVALID_FILE_ATTRIBUTES`) o su una voce non raggiungibile ha l'icona del tipo (la shell
    aspetterebbe la rete); un preferito nascosto, file o cartella, ha `C_ICON_HIDDEN`.
  - **Aggiungerli:** dal menu della lista solo fuori da uno zip (dentro andrebbe estratto per
    aprirsi) e non in Questo PC (`selectedFav`); trascinati sui preferiti, file e cartelle che ci
    sono sul disco: `favDropRun` ne legge gli attributi e consegna il primo scartato col suo
    errore e quanti sono, e `onFavDrop` lo dice come gli altri errori (testi in DESIGN). Le copie
    temporanee estratte da uno zip per il trascinamento (`zipTempRoot`) si rifiutano già mentre si
    trascina (`DD.srcZipTemp`, calcolato una volta).
  - **Limiti noti:** una versione di [z]f senza preferiti-file legge una riga `percorso\t\tfile`
    come una cartella col nome "→file" (tornare indietro non è previsto); una cartella vera
    chiamata `x.zip` tra i preferiti è segnata file dal nome e corretta da `sideRun` a ogni
    avvio (si risalva), su una rete mai (`sideSlowStart` non tocca gli zip). "Ricollega…" su un
    preferito-file lo apre con la sua app (`NetJob::openFile`).
  - *Misurato:* il primo frame ha solo il terzo campo letto da `readFavFile` (30/11,
    `prove\avvio.bat`, 20 avvii per build: mediana di "prova avvio: contenuto" 37,6–39,3 ms, nel
    rumore). Il `GetFileAttributesW` per preferito locale in `sideRun` (1/12, F12 "barra
    laterale: voci locali", primo giro di una finestra nuova): 16,7 ms con i 5 preferiti-cartella
    predefiniti, 23,6–23,8 ms con 17 preferiti, 9 dei quali file (uno cancellato), tutti nella
    stessa cartella: circa 0,6 ms a preferito, sul thread della barra laterale. Il clic su un
    preferito-file, F12 "preferito-file aperto (thread)": 22,9 ms per un .bat.
- **Nome di un'unità troncato:** `drawTextKeepTail` (`text.cpp`) mette "…" prima di " (C:)", che
  resta: due misure del testo in più, solo per le voci che non ci stanno.

**Perché così.**

- Una condivisione lenta (50–60 s per rispondere) non deve trattenere spazio e nomi delle unità
  locali: per questo le voci lente hanno il loro thread, dopo le locali.
- Chiudendo la finestra mentre `sideSlowRun` aspetta la rete (`volumeRead`), il processo resta
  vivo finché quella chiamata non torna: Windows non può fermare un thread dentro il redirector di
  rete, e la richiesta di annullarla, che fa da sé alla fine del processo, il redirector non la
  onora subito. Non si vede: la finestra sparisce subito e il mutex dell'istanza unica è già
  chiuso (`WM_DESTROY`).
  - Dopo "Aggiorna" la pulizia della versione di prima aspetta al massimo `UPD_OLD_WAIT` su un
    thread; se non basta, la copia vecchia si toglie all'avvio dopo. Non c'è rimedio leggero: queste
    chiamate non hanno una versione asincrona, e un processo a parte per leggerle andrebbe contro la
    leggerezza.
  - *Misurato* (novembre 2026, `prove\uscita-prova.cpp`, che legge le pile dei thread del
    processo finché esce, e segni temporanei nel percorso d'uscita): il nostro codice arriva in
    fondo (`atexit`) in 0,2 s, poi resta solo `sideSlowRun` dentro `volumeRead`, e il processo
    esce dopo 3–10 s con un percorso di rete raggiunto via VPN. A rete sveglia esce in 0,3–0,6 s,
    con o senza percorsi di rete; anche con `--gpu=warp` è lento, quindi non è la GPU.
- Le unità di rete hanno il nome della condivisione e non l'etichetta del disco sul server, che
  spesso è la stessa per tutte.
- Il dialogo per connettere ha [z]f come proprietaria perché alla chiusura [z]f torni davanti: un
  dialogo di un altro thread darebbe il fuoco alla finestra successiva.
- La procedura dei percorsi di rete non ha un'interfaccia documentata: il punto d'ingresso in
  shwebsvc.dll è interno a Windows. Leggendo il comando da `CommandStore` lo si segue se Windows lo
  cambia. Gira in un processo suo, che non può avere [z]f come proprietaria: è una finestra a sé,
  come in Explorer, e non blocca connetti e disconnetti (`g_netBusy` non la conta).
- Un'unità ottica non si rilegge al ritorno sulla finestra: il DVD si avvierebbe ogni volta.
- `ms-settings:about` sul thread dell'interfaccia costa 222 ms.

**Misurato:**

- voci locali: 16,6 ms al primo giro, 7 ms ai successivi; percorsi di rete (`netPlacesRead`)
  0,2–0,35 ms;
- con un server spento simulato (8 s di attesa su un'unità di rete): voci locali a 97–153 ms
  dall'avvio, l'unità di rete da sola dopo 8,1 s;
- "Aggiungi percorso di rete…" (novembre 2026): sul thread dell'interfaccia solo la creazione del
  thread; la procedura compare 30–140 ms dopo l'avvio del processo (tre giri), e quel processo
  occupa 4,9 MB di memoria privata finché resta aperta;
- `drawTextKeepTail`: non misurato da solo (servirebbe l'atlante dei glifi fuori dalla finestra);
  è dentro il tempo del frame: con la barra laterale stretta ("Disco lo… (C:)") la preparazione
  del frame è 0,31 ms di media (F12, 28/11).

## Percorso a segmenti e "Vai a"

**Come funziona: percorso** (`crumbs.cpp`; comportamento in `DESIGN.md`, "Barra del percorso").

- Il segmento dell'unità prende il nome dalla voce dell'unità in `A.drives` (`crumbsBuild`, solo
  le voci `drive`: un percorso di rete verso una cartella su C: ha la stessa lettera, e darebbe il
  suo nome al primo segmento di ogni cartella su C:). Lo stesso per le voci di Questo PC
  (`driveInfo`, nome, tooltip e anteprima): un'unità solo dalla sua radice, un percorso di rete dal
  suo percorso.
- Le sottocartelle del menu "›" le legge `readSubfolders` su un thread, ordinate come la lista; se
  la lettura supera `LOADING_AFTER` (150 ms) il menu si apre subito con "caricamento…". I menu
  lunghi scorrono (`menuAdd`, `menuPlace`).
- Lo spazio vuoto apre "Vai a" dalla cartella aperta (`gotoOpenHere`): il percorso con "\" in fondo
  è un percorso scritto, e le sottocartelle vengono dalla `Listing` già aperta
  (`gotoDirFromListing`), senza disco. Così scrivere un percorso e cercare una cartella sono un
  solo componente.

**Come funziona: "Vai a"** (`goto.cpp`; pannello in `DESIGN.md`, "Vai a").

- **Dove cerca:** cartelle recenti, preferiti, unità, cartelle aperte nelle schede e loro
  sottocartelle, e le sottocartelle dei preferiti e delle `READ_RECENTS` (20) cartelle recenti più
  usate.
- **Come:** le lettere scritte devono comparire in ordine, anche non vicine ("dl" trova
  Downloads), senza badare a maiuscole e accenti; contano l'inizio delle parole, le lettere
  consecutive e quanto una cartella è usata (visite e ultima visita). Scrivendo un percorso
  (`C:\…`, `\\server\…`, `%APPDATA%`) elenca le sottocartelle di quel livello.
- **Thread:** il thread dell'interfaccia cerca solo in memoria; le sottocartelle le legge un thread
  all'apertura del pannello (prima le unità locali, poi la rete) e restano in memoria. Una ricerca
  oltre `LOG_GOTO` (8 ms) va nel registro.
- **Recenti** in `%APPDATA%\z-f\recenti.txt` (percorso, visite, ultima visita).
- **Eseguire un file o un comando** (`runcmd.cpp`, `goto.cpp`; la riga è in `DESIGN.md`, "Vai a"):
  - a ogni cambio del testo `gotoSearch` chiama `gotoRunAsk`, che fa partire `goRunJob`
    (`WM_APP_GORUN`, `GoRun`) sul testo; una verifica alla volta (`GoExec::busy`: una rete lenta può
    far aspettare il thread), il testo scritto nel frattempo parte dopo l'esito (`gotoRunKick`). L'esito
    vale solo per il testo e la cartella aperta della richiesta (`onGotoRun`): altrimenti si scarta e il
    testo di adesso si verifica da capo (`started`), così non serve un contatore di generazione;
  - `runAnalyze` (`expandEnvVars`, poi il programma e i parametri): tra virgolette il primo elemento,
    altrimenti il testo intero e poi sempre più corto a ogni gruppo di spazi (al massimo 16 prove, il
    primo elemento sempre). Un percorso di rete (`\\server\…`), o testo e cartella aperta su un'unità
    lenta (`slowPath`, chiesto dal thread UI e passato come `slow`): il testo intero e il taglio al primo
    spazio, niente di più, perché un server spento fa aspettare a ogni prova. Il testo intero che è una
    cartella è una navigazione: niente riga;
  - ogni prova è `runResolve`: con un percorso il file deve esistere così com'è (niente ".exe"
    indovinato: "C:\x\app" può essere la cartella `app\` che si sta scrivendo); un nome senza percorso né
    spazi si cerca nella cartella aperta (com'è scritto), poi `SearchPath` con le estensioni di `PATHEXT`
    nelle sole cartelle del PATH (con il percorso nullo guarderebbe prima la cartella di z-f.exe e
    quella corrente del processo), poi App Paths (`HKCU`, `HKLM`, sola lettura);
  - la cartella di lavoro è la cartella aperta di quando il testo è cambiato (`gotoRunAsk`); in Questo PC
    e dentro uno zip il lancio usa il profilo dell'utente (`USERPROFILE`), come Esegui, e i nomi senza
    percorso si cercano solo nel PATH;
  - la riga ("Esegui:", `GoRes::dir == -3`, icona del file con le regole della lista: `iconForFile`) si
    inserisce in cima a `gotoSearch` se l'esito è per il testo scritto; arrivando dopo il tasto,
    `onGotoRun` rifà la ricerca e la rende la voce attiva, salvo che si sia già scelta un'altra voce.
    Invio, Ctrl+Invio e clic (anche centrale) la lanciano: `gotoRunLaunch` → `ShellExecuteExW` su un thread
    (`SEE_MASK_FLAG_NO_UI`; non `shellOpenNow`, che lascia alla shell la sua finestra d'errore), e un
    errore è un `notice` nostro con il perché (`errWhy`); annullato (UAC rifiutato) no;
  - con la riga `gotoSearch` toglie la voce "percorso scritto" (`dir == -2`), che ripeterebbe il comando
    con l'icona di una cartella, e `gotoNote` non dà nessuna nota ("Impossibile leggere la cartella"
    verrebbe dalla cartella dei parametri): la lista ha una voce.

**Misurato:**

- la verifica di un testo come file o comando (`runAnalyze`, sul thread, `prove\vai-a-esegue-prova.cpp`,
  PATH con 50 voci): 12 ms per una parola, 12 ms nel caso peggiore (20 parole e nessun comando,
  16 prove: solo la prima ha il PATH da cercare); il registro segna "vai a: verifica del comando lenta"
  oltre `LOG_RUN` (150 ms);
- 0,3 ms a tasto su 20.000 nomi; dal percorso (F4 in System32, 1/12, z-f-dev, 100%): apertura
  0,28 ms con 3.403 candidati, ricerca 0,36 ms a tasto (peggiore 0,37), sottocartelle lette sul
  thread in 45,1 ms (25 cartelle);
- caso peggiore (0.25, Ryzen 9 7900, `prove\vai-a-misura.cpp`: molte cartelle che arrivano dal
  thread, ognuna rifà la ricerca): 30 cartelle attive con 3.000 sottocartelle ciascuna
  (`DIR_MAX`), 90.000 nomi. Ogni ricerca costa 2,5–5,8 ms; la peggiore è una ricerca che sta tutta
  nel percorso delle cartelle, come "users\utente", perché ogni sottocartella passa al confronto
  col percorso intero;
  - con le cartelle che arrivano una alla volta la somma è 40–70 ms, ma divisa in 30 messaggi,
    ognuno sotto `LOG_GOTO`, con frame in mezzo: niente da cambiare. Con i dati veri (preferiti e 20
    recenti: 25 cartelle, 248 nomi) 0,04 ms. A campo vuoto, il caso più comune all'apertura, le
    cartelle che arrivano non entrano nemmeno nella ricerca.

## Menu e comandi della shell

**Come funziona** (regole del menu, voci disattivate o assenti, scambio con `menu_completo`:
`DESIGN.md`, "Menu contestuale").

- **Menu nostro** (`menu.cpp`), disegnato come il resto dell'interfaccia, con le voci essenziali:
  - sui file: Apri, Apri con, Taglia, Copia, Copia percorso, Nuova cartella, Nuovo file, Rinomina,
    Sposta nel Cestino, Proprietà;
  - sullo sfondo: Incolla, Annulla (e Ripeti, quando c'è), Nuova cartella e Nuovo file (che partono
    già in rinomina: `newItem` in `shell.cpp`, `fsStart` con `FS_MKDIR`/`FS_MKFILE`; il file si crea
    con `CREATE_NEW` e la sua dimensione e data vanno nella cronologia, così l'annullamento non
    tocca un file scritto dopo), Aggiorna, Copia percorso, Apri terminale qui, Proprietà; in "Questo
    PC" le voci di rete di DESIGN;
  - sulle schede: Nuova scheda, Nuova finestra, Chiudi scheda, Chiudi le altre schede.

  Non c'è un menu dell'applicazione: ⚙ apre direttamente le opzioni (`chromeExec`), dove stanno
  anche l'integrazione con Windows e la versione con l'aggiornamento. Le scorciatoie delle voci
  vengono da `kShortcuts` (`options.cpp`, data al motore con `appShortcuts`; `shortcutFor` in
  `core/shortcuts.cpp`).
- **Tasti dalla tabella** (la regola è in `CLAUDE.md`, "le scorciatoie"): `onKey` cerca il tasto in
  `kShortcuts` (`shortcutCmd`, righe `K(comando, modificatori, tasto)`) e lo esegue con lo stesso
  codice del menu (`menuRun(id, CmdCtx)`, con i `case` dei comandi senza voce: `M_BACK`, `M_FWD`,
  `M_UP`, `M_EDIT_PATH`, `M_SIDEBAR`); `WM_SYSKEYDOWN` e `WM_SYSCHAR` passano a `onKey` i tasti Alt
  della tabella, gli altri (Alt+F4) restano a Windows; il nome mostrato si ricava dal tasto
  (`keyName`).
  - i modificatori devono essere esattamente quelli della tabella: Ctrl+Shift+W, Ctrl+Shift+T,
    Ctrl+Invio, Shift+Invio e Shift+F5 non fanno niente. Alt+P con un menu aperto chiude il menu,
    come ogni tasto; con "Vai a" aperto non fa niente, come Alt+frecce.
- **Indietro e Avanti senza la tastiera normale** (`historyCmd`, `input.cpp`): i tasti laterali
  del mouse alla pressione (`WM_XBUTTONDOWN`); i tasti del browser e i gesti del touchpad
  ("Spostamento indietro/avanti" di Windows) come `WM_APPCOMMAND`. Secondo la documentazione è
  `DefWindowProc` a trasformare quei tasti in `WM_APPCOMMAND`, quindi `WM_KEYDOWN` lascia passare
  `VK_BROWSER_BACK`…`VK_LAUNCH_APP2`; con un `WM_KEYDOWN` simulato (`PostMessage`/`SendMessage`)
  non succede, nemmeno in una finestra qualsiasi: serve il tasto vero. `WM_XBUTTONUP` invece si
  ferma, altrimenti `DefWindowProc` manderebbe un secondo `WM_APPCOMMAND` e il tasto laterale
  navigherebbe due volte.
- **Menu completo della shell** ("Altre opzioni…"; `shell.cpp`): lo costruisce e lo mostra un
  thread suo, con una finestra nascosta sua, mentre l'interfaccia continua a disegnare. Elimina,
  Incolla, Rinomina, Copia e Taglia tornano a [z]f con i percorsi del momento del clic, quindi
  passano dalle operazioni sui file e si annullano come i tasti. Un clic o un tasto mentre il menu
  si costruisce lo annulla. È sempre il menu classico con tutte le voci: il menu ridotto di
  Windows 11 esiste solo dentro Explorer, quindi non serve nessuna modifica di Windows.
- **Comandi della shell sullo stesso thread** (`smSend` → `smRun`): Shift+Canc, le Proprietà, "Apri
  con…" e Copia/Taglia di unità. `shellVerb` agisce sulla selezione con i verbi "delete",
  "properties", "openas", "copy", "cut"; `shellVerbPath` su un percorso intero (Proprietà della
  cartella aperta e delle voci della barra laterale), con l'oggetto chiesto alla cartella che lo
  contiene. La finestra di "Apri con" è di OpenWith.exe, un processo a parte. Se la shell non
  trova le voci (rete che non risponde, cartella sparita) non compare niente: il motivo torna nel
  risultato (`SmRes::verbErr`) e il thread UI dà l'avviso di errore (`smVerbFailed`).
- **Da tastiera:** il tasto Menu passa da `onKey`; Maiusc+F10 da `WM_SYSKEYDOWN`, che manda
  `WM_CONTEXTMENU` a [z]f stesso, alla pressione e non quando il tasto si ripete. F10 e Alt
  rilasciato da solo (`WM_SYSKEYUP` con `VK_MENU`) non arrivano mai a `DefWindowProc`: al rilascio
  entrerebbero nella modalità menu (`SC_KEYMENU`) di una barra dei menu che non c'è, invisibile,
  fino a Esc.
  - in quella modalità i tasti non arrivano a [z]f, il menu della shell aperto da Maiusc+F10 sul suo
    thread resta a schermo senza rispondere a Esc né ai clic, e il registro ha un "messaggio lento
    0x0105" lungo quanto la modalità. Il menu di sistema resta con Alt+Spazio, che passa da
    `WM_SYSCHAR`, non dal rilascio di Alt; la strada non presa è in `idee.md`.
  - *Misurato* (29/11, z-f-dev): undici aperture e chiusure di fila del menu della shell, un Esc
    ciascuna, nessun messaggio lento; il menu del testo dell'anteprima si chiude anche lui al
    primo Esc.
- Nel registro "menu della shell lento" e "comando della shell lento" oltre `LOG_MENU` (50 ms, sul
  thread); in F12 "comando della shell: preparazione".

**Perché così.**

- Il menu completo non è quello predefinito perché costruirlo costa 200–450 ms (la prima volta di
  più).
- Proprietà e "Apri con…" non usano `SHObjectProperties` e `SHOpenWithDialog`: la prima analizza
  il percorso sul thread che la chiama (la finestra ha il suo thread, l'analisi no), la seconda è
  modale, e con la finestra aperta [z]f non si ridisegnerebbe.
- Preparare l'oggetto della shell costa circa 80 µs a voce in locale e 400 µs su una condivisione:
  con molte voci sono secondi, che sul thread del menu non fermano l'interfaccia.

**Misurato:**

- il menu nostro si apre in circa 5 µs più un frame;
- oggetto della shell: 20.000 file 1,6 s in locale, 8 s su una condivisione, sul thread; una voce
  sola 8–10 ms (Proprietà di un file 9,7 ms, "Apri con…" 8,2 ms); un percorso di rete di un NAS,
  la prima volta, 22,4 s di attesa della rete, solo sul thread del menu;
- Shift+Canc e Proprietà di più voci prima del comando, sul thread (0.25, Ryzen 9 7900, file
  vuoti; si misurano a parte, con gli stessi passi, con `prove\shell-verbi.cpp`):

  | voci | locale | `\\localhost\c$` |
  |---|---|---|
  | 20 | 8 ms (40 la prima volta) | 14 ms |
  | 500 | 38 ms | 160 ms |
  | 2.000 | 131 ms | 680 ms |
  | 20.000 | 1.620 ms (ParseDisplayName 530, QueryContextMenu 1.100) | 8.100 ms (ParseDisplayName 8.070) |

  Poi, dentro `InvokeCommand`: Shift+Canc con 20.000 voci conta gli elementi per 1,4 s prima della
  conferma (3,1 s dal tasto alla finestra) e, risposto "Sì", elimina lì dentro (21 s per 20.000
  file vuoti); Proprietà torna in 3 ms e la sua finestra arriva dopo 7 s dal suo thread. La
  condivisione era SMB verso lo stesso PC: una rete vera costa di più. Un clic durante l'attesa
  non annulla il comando (il menu sì).

## Il launcher: l'icona e il menu dei preferiti

**Come funziona** (voci, posto, chiusura, [z]f spento o acceso: `DESIGN.md` §7, "Launcher").
Qui ci sono il menu, il processo con l'icona nell'area di notifica (`--icona`), che lo apre, e
l'opzione che la accende a ogni accesso a Windows; il menu si apre anche con `--menu=x,y` dalla riga
di comando.

- **Non ancora uscito:** nella build di rilascio la riga dell'opzione non si vede (`kIconAutoShown`,
  `integration.cpp`; il `case` di `OPT_ICON_AUTO` resta, senza una riga che lo colpisca); il codice
  e `--icona`, `--menu=x,y` restano. Nella build di prova l'opzione c'è.
- **L'opzione "Icona di [z]f all'avvio di Windows"** (`integration.cpp`, in fondo): la voce `Run` di
  HKCU (`Software\Microsoft\Windows\CurrentVersion\Run`, valore `z-f`, dato `"<exe>" --icona`) è lo
  stato dell'opzione, senza niente in `impostazioni.txt`: `iconAutoState` la legge all'apertura del
  pannello (0 spenta, 1 accesa con questo exe, 2 con un altro exe: un clic la riscrive). Il percorso
  dell'exe si legge quando si accende: non c'è una riscrittura all'avvio (come per "al posto di
  Explorer", che non ne ha una), e l'aggiornamento lascia l'exe dov'è.
  - **Il thread**, come `toggleDefault`: `toggleIconAuto` prende `g_iconAutoBusy`, `iconAutoRun`
    scrive o toglie la voce (`iconAutoSet`), poi `iconStart` o `iconStop`, e manda `WM_APP_ICONAUTO` a
    tutte le finestre (l'avviso solo a quella che l'ha chiesto, bit 1 di `lParam`; bit 2: l'icona non è
    partita, la voce c'è). Il flag si libera solo dopo l'attesa: `iconStart` aspetta la finestra
    dell'icona (al massimo `ICON_WAIT_MS`; con l'icona già accesa non fa niente, il secondo avvio
    uscirebbe dal mutex), `iconStop` manda `.icona-chiudi` e aspetta l'uscita del processo, che tiene
    il mutex. Così due clic di fila non lasciano un'icona orfana.
  - **La build di prova** scrive in `HKCU\Software\z-f-dev\ProvaRun`, che Windows non legge:
    `z-f-dev.exe` si prova davvero senza toccare l'avvio di Windows (`kIconAutoTest`).
  - **Misurato** (9/12/2026, `z-f-dev.exe`, voce del registro "icona all'avvio di Windows", scrive
    sempre): accendere 23–25 ms (scrittura 6 ms più il processo che compare), spegnere 4 ms.
- **Il nuovo tentativo dell'icona** (`iconAddRetry`): se `Shell_NotifyIcon(NIM_ADD)` non riesce (partita
  dalla voce `Run`, l'area di notifica può non essere pronta; un `NIM_ADD` in timeout può aver
  aggiunto l'icona lo stesso, e `NIM_MODIFY` lo dice) un timer riprova ogni `ICON_RETRY_MS` (3 s), al
  massimo `ICON_RETRY_MAX` (20) volte, poi il processo esce; `TaskbarCreated` ricomincia da zero.

- **Il processo dell'icona** (`launcher.cpp`, `iconRun`, chiamato da `wWinMain` subito dopo la
  registrazione dei messaggi, prima di tema, Direct3D, thread di lavoro e cache): il mutex
  `Local\z-f-icona` (un secondo avvio esce subito), una finestra nascosta di classe `kIconClass`
  (`WS_POPUP` di primo livello e mai mostrata: una finestra solo messaggi non la trova `FindWindow`
  di "Chiudi" e non riceve `TaskbarCreated`), `Shell_NotifyIcon` con l'icona piccola dell'exe
  (`LoadImageW(ZF_ICON)` alla misura di `SM_CXSMICON`, dopo `enableDpiAwareness`), tooltip "[z]f"
  (`NIF_SHOWTIP`) e `NOTIFYICON_VERSION_4`. Non usa lo stato di una finestra (`A`, `G`): il menu è
  in un altro processo.
  - **Il clic** (`iconWinProc`): `NIN_SELECT` (sinistro), `WM_CONTEXTMENU` (destro) e `NIN_KEYSELECT`
    (tastiera) portano la posizione dello schermo in `wParam`; gli altri messaggi del mouse non
    contano. `iconMenu`: con un [z]f acceso `launcherPostMsg` (`AllowSetForegroundWindow` e `.menu`
    alla sua finestra, come `--menu=` che spedisce); se non c'è o non risponde,
    `launcherSpawn("--menu=x,y", &h)`, che dà il primo piano al nuovo processo e ne tiene l'handle:
    finché è vivo un altro clic (doppio clic, Invio che manda `NIN_SELECT` e `NIN_KEYSELECT`) non ne
    avvia un secondo.
  - **"Chiudi"** (`.icona-chiudi`, `g_msgIconQuit`) distrugge la finestra; `WM_DESTROY` toglie l'icona
    (`NIM_DELETE`) e il processo esce. `TaskbarCreated` (Explorer riavviato) rimette l'icona.
  - **`d3d11.dll` a caricamento ritardato:** con l'importazione normale il processo dell'icona
    caricava `d3d11.dll` e `dxgi.dll` (non il driver) senza usarle. `build.bat` ha `/DELAYLOAD:d3d11.dll`
    e `wWinMain` la carica su un thread (`d3dPreloadStart`, `core/avvio.cpp`) in ogni avvio che apre
    una finestra: né `--icona` né un processo che consegna la cartella a un [z]f acceso e esce la
    caricano. `build_zig.bat` non ha il caricamento ritardato: con zig il processo dell'icona le
    carica.
    - *Misurato:* senza quel thread l'avvio normale peggiora (`prove\avvio-confronto.sh`, mediane
      del contenuto: +6 ms con il solo caricamento ritardato, perché Windows carica le importazioni
      normali in parallelo); con il thread la differenza sta nel rumore, −0,3 ms su 30 avvii.
  - **Misurato** (9/12/2026, `z-f-dev.exe --icona`, PC fermo, `prove\memoria.ps1` e l'elenco dei
    moduli): memoria privata 1,7 MB (1,8 con `d3d11.dll`), working set 11,4 MB (quasi tutto immagini
    di sistema condivise), 4 thread, 148 handle, 25 moduli, nessuna DLL di Direct3D né del driver
    (`shell32` e `windows.storage` arrivano con `Shell_NotifyIcon`); icona nell'area di notifica
    21–26 ms dopo la creazione del processo (6 avvii).
  - **L'aggiornamento non sa dell'icona:** il processo resta sull'exe di prima (`z-f.old.exe`, che
    `updCleanRun` non cancella finché l'icona vive) e `exePath()` dà il nome dell'exe all'avvio,
    cioè il nuovo exe: un clic lancia il [z]f nuovo con l'icona di prima.

- **Una finestra popup sul suo thread** (`launcher.cpp`, `menuWinRun`): `WS_POPUP`,
  `WS_EX_TOOLWINDOW | WS_EX_TOPMOST` (niente pulsante nella barra delle applicazioni), classe
  `z-f-menu` con `CS_DROPSHADOW`, angoli e bordo di Windows 11 via DWM (`menuWinFrame`). Come le altre
  finestre ha il suo stato (`winStateNew`), la sua swapchain su una finestra figlia e `A.menuWin`; il
  suo ciclo è `loopStep` (lo stesso di `winRun`, in `core/loop.cpp`).
- **Si disegna con il menu che c'è:** `launcherBuild` riempie `A.menu` (`menuAdd`, `menuSep`,
  `MENU_LAUNCHER`, un preferito è `M_LAUNCH_FAV` e il percorso sta in `PopupMenu::paths`);
  `menuPlace` misura con `G.w`/`G.h` portati un momento all'area di lavoro dello schermo del clic, poi
  la finestra prende la misura del pannello e `m.x = m.y = 0`. `render()` con `A.menuWin` salta
  layout e anteprime e disegna solo `drawMenu` (il resto di un frame di una finestra normale è in
  `appDrawWindow`).
  - `A.rowH` si calcola con `rowHeightNow` (`core/ui.h`, la formula di `layout()`), dopo i
    preferiti, perché il corpo del testo arriva con le impostazioni; `layout()` qui non gira e senza
    `menuPlace` farebbe le voci alte zero.
- **Chiusura:** `menuClose` posta `WM_CLOSE`; Esc, il clic fuori (il mouse è catturato),
  `WM_ACTIVATE` inattivo e `WM_KILLFOCUS` la chiedono. Gli altri tasti del mouse e `WM_CONTEXTMENU`
  non passano a `DefWindowProc`, che libererebbe la cattura.
- **La scelta:** `appMenuExec` passa a `launcherExec`, che la ricorda in un `thread_local`
  (`LaunchChoice`) e chiude. Si esegue **dopo la chiusura**, sullo stesso thread (`launcherAct`), che non
  ha più niente da disegnare e può aspettare la shell o la finestra che risponde. Il processo non finisce
  prima (`g_winCount`).
- **I preferiti:** il menu non tocca il disco sul thread dell'interfaccia: li legge il thread veloce
  della barra laterale (`sideStartFast`) e la finestra li aspetta al massimo `MENU_FAV_WAIT` (100 ms, come
  la prima finestra), poi si apre con quelli che ci sono.
- **Messaggi registrati** (`RegisterWindowMessageW(ZF_ID ...)`, in `wWinMain`):
  - `.menu` (lParam: x, y dello schermo, con segno) a una finestra del processo principale apre il
    menu lì (`winOpenMenu`: un thread nuovo, che conta in `g_winCount` ma non tra le finestre di
    `schede.txt`); un menu solo per volta nel processo (`g_menuLive`);
  - `.launcher` (wParam `LA_NEW` o `LA_OPTIONS`) apre una finestra nuova, anche con le opzioni
    (`winOpenNew(..., options)`);
  - `.icona-chiudi` va alla finestra della classe dell'icona (`kIconClass`).
- **Le azioni** (`launcherAct`):
  - una cartella si consegna alla finestra più in alto (`copyDataSend`, la stessa `WM_COPYDATA` degli
    avvii da fuori); un file si apre con la sua app, come `favOpenRun` (`GetFileAttributes`, poi
    `shellOpenNow`): solo il file che non c'è dà un avviso, un errore della shell va nel registro;
  - un avviso è una `WM_COPYDATA` di tipo `ZF_COPYDATA_NOTICE` (`launcherNotice`): la finestra si porta
    davanti da sé (`openFromOutside` senza percorso, mai la finestra nuova di `finestre_separate`) e
    ridisegna; senza un [z]f acceso, nella finestra che parte per questo (`--avviso=<testo>`);
  - **Chiudi** (`iconStop`) posta `.icona-chiudi` all'icona, se c'è; senza icona non fa niente. Toglie
    l'icona fino al prossimo accesso: la voce `Run` resta.
- **[z]f spento:** le azioni che aprono una finestra avviano un `z-f.exe` normale (`launcherSpawn`:
  cartella, `--opzioni`, `--avviso=`, nessun argomento per Nuova finestra) e il processo del menu
  finisce. Parte con WARP e senza il thread dell'avvio ibrido; il principale deve avere l'avvio di
  sempre.
- **Solo menu** (`--menu=x,y`, `wWinMain`): se un [z]f è acceso gli spedisce `.menu` e finisce
  (circa 48 ms il processo che spedisce); se no, `g_gpuPref = GPU_WARP`, nessuna finestra normale,
  un solo thread. Il processo finisce con la finestra del menu (`g_winCount`).
- **Misurato** (9/12/2026, `z-f-dev.exe`, WARP, PC fermo, voce del registro "menu del launcher:
  primo frame", 15 preferiti):
  - processo spento, dall'avvio del processo al primo frame: 40–50 ms (mediana 41,8 su 5; con la cache
    fredda, 58 e 77 ms); con [z]f acceso 14–17 ms dall'arrivo del messaggio, più i circa 48 ms del
    processo che lo spedisce;
  - memoria del processo solo menu (`prove\memoria.ps1`): working set 34,5 MB, privata 20,3 MB, GPU 0,
    29 thread (quelli di WARP), 437 handle; una finestra normale sulla GPU, per confronto: 88 MB,
    141,5 MB, 86 MB sulla GPU, 77 thread;
  - il frame di una finestra normale: 0,09 ms, contenuto a 46 ms (`prove\avvio.bat`).
- **Da guardare con Zyruel a schermo:** `prove\solo-zyruel.md`, "Il menu del launcher".

## Operazioni sui file e annulla

**Come funziona** (`fileops.cpp`).

- **Copia, sposta, Cestino** passano da `foRun`: `IFileOperation`, il motore di copia di Explorer
  (stesse finestre di avanzamento, conflitti e permessi), su un thread. Un
  `IFileOperationProgressSink` dà l'esito di ogni elemento: il nome finale dopo "Mantieni
  entrambi", gli elementi saltati e, per l'eliminazione, l'elemento esatto nel Cestino (`$R…`).
  Rinomina, nuova cartella e nuovo file passano da `fsStart`. Il nome libero ("Nuovo file
  (2).txt") lo sceglie il thread UI sulla lettura che ha; se intanto è stato preso (due comandi
  prima della rilettura) il thread prova il numero dopo e rimanda il nome scelto.
- **Annulla e ripeti:** ogni operazione si registra con `undoPush`. Si annullano spostamenti
  (trascinamento, Taglia/Incolla), copie (le copie vanno nel Cestino), rinomine, cartelle e file
  nuovi, eliminazioni nel Cestino (si rimette l'elemento esatto togliendo anche il suo `$I…`) e
  collegamenti creati. Elimina e Incolla del menu completo della shell passano da [z]f come i
  tasti, quindi si annullano. Restano fuori Shift+Canc, le altre voci del menu della shell e gli
  elementi senza percorso (zip, telefoni, allegati), trascinati o incollati.
- **Cartelle e file nuovi** (`IF_EMPTYOK`): ancora vuoti, e il file non toccato, si tolgono
  direttamente, senza Cestino (in rete non c'è, e la shell chiederebbe l'eliminazione definitiva);
  Ripeti li ricrea vuoti. Una cartella riempita va nel Cestino, un file scritto dopo non si tocca.
  La creazione e la rinomina partita da sola subito dopo sono una voce sola (`renameMerge`), non una
  rinomina chiesta più tardi né confermata dopo essere passati a un'altra app con la casella aperta.
- **Prima di toccare un elemento** il thread controlla il disco: se l'elemento non c'è più, se il
  suo posto è occupato, se la cartella è sparita, se una copia è stata modificata dopo o aveva
  sostituito un file, lo salta e lo dice; non sostituisce mai niente. Se il motivo può passare
  (file in uso, Annulla nella finestra della shell, permessi), gli elementi non riusciti restano in
  cima alla cronologia e il Ctrl+Z dopo riprova. Gli avvisi dicono cosa e dove: esempi in
  `DESIGN.md`, "Avvisi".
- **Cronologia** per finestra, `UNDO_MAX` (100) operazioni, solo in memoria; con l'opzione
  `annulla_dopo_riavvio` (spenta) si salva in `%APPDATA%\z-f\annulla.txt`.
- **Chiudendo [z]f durante un'operazione** la finestra sparisce subito, ma il processo esce solo
  quando l'operazione è finita; riaprendo [z]f nel frattempo torna la stessa finestra.

**Misurato:** registrare un'operazione costa meno di un microsecondo; annullare l'eliminazione di 5
elementi 3,6 ms sul thread (mandarli nel Cestino 98 ms).

## Trascinamento

**Come funziona** (`drag.cpp`; aspetto e destinazioni in `DESIGN.md`, "Trascinamento dei file").

- **Destinazioni:** una cartella della lista, lo spazio vuoto (la cartella aperta), un preferito o
  un'unità, un segmento del percorso, una scheda (fermi `DRAG_SPRING`, la scheda si apre); tra i
  preferiti le cartelle e i file si aggiungono ai preferiti. Stessa unità sposta, altra unità
  copia; Ctrl copia, Shift sposta, Alt crea un collegamento; col tasto destro, al rilascio, il
  nostro menu.
  - **In ogni riquadro:** `dropTargetAt` guarda il riquadro sotto il mouse (`paneAt`) e, se non è
    l'attivo, ci entra con un `PaneOn`: `dropTargetIn` lavora con la sua lista, le sue schede, il
    suo percorso e la sua anteprima. `dropUpdate` (che entra nei riquadri da sé) non si chiama mai
    dentro un `PaneOn`.
    - *Stato:* `DD.pane` è l'id del riquadro (0: l'attivo o la barra laterale), `DD.hoverPane` il
      riquadro dove si è acceso l'ultimo hover (voce, anteprima, segmento, `dropHoverIn`), spento
      lasciandolo (`dropHoverOff`). `tabHover`, della finestra, resta solo per l'attivo.
    - *Timer e disegno:* lo stesso `PaneOn` in `dragTick` (scorrimento e scheda che si apre, nel suo
      riquadro, che non diventa attivo) e in `drawDrop` (in un riquadro non attivo l'hover non si
      disegna: il fondo `C_HOVER` lo dà `drawDrop`).
    - *Fine copia:* l'avviso non compare se la cartella di destinazione è aperta in un riquadro
      (`paneShowsFolder`): l'esito si vede lì.
- **Mentre il mouse si muove** l'effetto si decide senza disco né shell; il controllo "dentro sé
  stessa" si rifà solo quando cambia la destinazione. Durante il trascinamento il mouse non manda
  messaggi: quando la lista cambia sotto il mouse fermo (l'anteprima passa a un'altra cartella o la
  chiude, `applyFilter` rifà la vista per un filtro, un gruppo, una ricarica o una scheda aperta),
  `dropRetarget` segna solo che la destinazione va rifatta; la rifà `dragTick` (il timer del
  trascinamento) dopo il primo frame cominciato da quel momento, con la geometria nuova
  (`pvPaneAt` guarda l'ultimo frame), una volta sola e misurata (`dropNoteUi`). Non subito, perché
  chi cambia la lista può essere dentro `render()` o un `PaneScope`, e `dropUpdate` manda la
  descrizione dell'azione al processo sorgente (`SetData`).
- **Al rilascio** i file veri si copiano o spostano su un thread con `foRun` (`fileops.cpp`),
  e l'esito di ogni elemento entra nella cronologia di Ctrl+Z. L'elenco trascinato si legge da
  `DROPFILES` in un passaggio (`hdropPaths`).
- **Collegamenti ed elementi senza percorso** (telefoni, archivi, allegati) li riceve la shell: il
  suo `IDropTarget`, su un thread, dentro un involucro che non permette l'operazione asincrona (né
  con `IDataObjectAsyncCapability` né con il formato "AsyncFlag" degli appunti), così la chiamata
  torna solo a operazione finita. Lo stesso codice serve a Incolla senza percorsi. I collegamenti
  creati si riconoscono confrontando i .lnk della cartella prima e dopo. L'avviso dice solo quello
  che è arrivato davvero: dopo Annulla, o se l'esito non si può verificare, non dice niente.
- **Trascinare dalla lista:** sotto `kDragFastItems` (500) voci si trascina l'oggetto della shell,
  con tutti i formati di Explorer; da 500 in su un oggetto con i soli percorsi (`CF_HDROP`, come
  Copia e Taglia) e come immagine l'icona del primo elemento. L'oggetto lo prepara
  `dragObjectFor`, che serve anche al trascinamento da uno zip; in F12 "copia, taglia, trascina,
  menu (UI)", nel registro "oggetto dei file lento".
- A fine operazione, con migliaia di voci, i totali delle cartelle si dimenticano in un colpo.
- OLE per ricevere i file (`dropRegister`) si registra dopo il primo frame, non all'avvio.

**Perché così.**

- `DragQueryFileW` riparte dall'inizio a ogni voce: 20.300 voci in 10,4 s, contro 37 ms di
  `hdropPaths`.
- L'oggetto della shell costa circa 25 µs a voce (20.300 voci: 550 ms): per questo la soglia di
  500 voci.
- Dimenticare i totali delle cartelle uno a uno costerebbe 76 ms sul thread dell'interfaccia con
  20.000 file.

**Misurato:**

- sul thread dell'interfaccia la chiamata più lenta è 6 ms (la prima entrata);
- inizio di un trascinamento con l'oggetto dei soli percorsi: 20.000 file in 10,8 ms, 600 in
  1,4 ms;
- `dropRegister` 4,7 ms.

## Appunti e rinomina

**Come funziona.**

- **Copia e Taglia di file** (`clipSetFiles`, `shell.cpp`): i percorsi sono già in memoria, quindi
  negli appunti vanno `CF_HDROP` e "Preferred DropEffect" senza toccare il disco né la shell.
  Uscendo, gli appunti vengono consegnati a Windows (`OleFlushClipboard`), così un Incolla fatto
  dopo funziona ancora. Dopo Taglia e Incolla gli appunti si svuotano, come in Explorer.
- **Incolla** legge `CF_HDROP` in un passaggio (`hdropPaths`). Funziona anche con elementi senza
  percorso (copiati da dentro uno zip in Esplora file, da un telefono o da un allegato): negli
  appunti ci sono solo i formati della shell, e l'oggetto degli appunti va alla cartella come un
  rilascio (il suo `IDropTarget`, sul thread di Incolla), che li estrae.
- **Copia nella stessa cartella** (Incolla, o trascinamento con Ctrl, dove l'elemento già si
  trova): la shell la rifiuterebbe ("la cartella di destinazione e quella di origine coincidono",
  solo Ignora o Annulla).
  - **Il nome:** `runTransfer` dà a `IFileOperation::CopyItem` un nome nuovo (`copyFreeName`, sul
    thread): il primo libero tra "nome (2)", "nome (3)"…, prima dell'estensione per un file
    ("relazione (2).docx"), in fondo per una cartella o un nome che comincia col punto
    (".gitignore (2)"). Un " (N)" già in fondo al nome si continua, come fa Windows: "note (5).txt"
    diventa "note (6).txt" (l'altra strada in `idee.md`); "x (0)" e "x (1)" diventano "x (2)";
    - il nome automatico vale solo per un elemento la cui cartella è la destinazione: incollando da
      un'altra cartella su un nome che c'è già resta la finestra della shell a tre scelte. La copia
      si annulla come le altre (`IK_CREATED`, senza `IF_REPLACED`).
  - **I nomi della cartella:** da `COPY_NAMES_DIR_READ` (8) copie in su si leggono una volta sola
    per lavoro (`dirNamesRead`, `FindFirstFileEx`); sotto la soglia si chiede nome per nome. Se la
    lettura non riesce o si interrompe si torna nome per nome. Si aggiungono i nomi che arrivano
    nello stesso lavoro e sul disco non ci sono ancora: quelli delle copie e, in un Incolla misto
    (appunti di una ricerca), quelli degli elementi di altre cartelle, che arrivano col loro nome;
    - *perché la soglia:* chiederli al disco nome per nome sono due richieste per copia prima della
      finestra di avanzamento, in rete un giro SMB ciascuna; per una copia sola costa meno che
      elencare una cartella enorme in rete.
  - **Il cursore** va sulla prima copia, nella lista o nell'anteprima (`FileJob::copyHere`), come
    dopo Nuova cartella, perché il nome non l'ha scelto l'utente; ma solo se intanto lì non ha
    cambiato niente: `selMark` (lista o anteprima, scheda, voce del cursore, numero di
    selezionate e un'impronta dei loro nomi, la somma degli hash del nome minuscolo, che non
    dipende dall'ordine: una selezione cambiata e riportata allo stesso numero non passa per
    uguale) alla partenza in `pasteFiles` e `fileTransfer` e all'esito deve essere uguale
    (DESIGN §7, "Avvisi");
    - una Nuova cartella che aspetta ancora la rilettura per la rinomina resta sua: la copia non le
      prende cursore e rinomina (e Annulla non le prende la rinomina).
  - **Se la copia non si vede**, `listReload` lo dice con un avviso, col motivo vero ("Copia
    creata: note (6).txt, nascosta dal filtro" o "…, in un gruppo chiuso": `tableTestPass` sulla
    sola voce, lo stesso controllo di `tableFilterInto`), dal testo lasciato in `A.selectAfterNote`
    o `PV.selectNote`; con più copie "Copie create, la prima è …" (`copiesHere`, solo le "nome (N)");
    - anche quando il cursore non ci va perché intanto, nella stessa lista e scheda
      (`selMarkSameList`), si è cambiata selezione (un filtro scritto durante la copia, un gruppo
      chiuso): allora la rilettura dà solo l'avviso, se la copia è nascosta, e il cursore resta
      (`A.selectAfterQuiet`, `PV.selectQuiet`, letti solo con la nota).
  - *Misurato* (30/11/2026, F12 "copia nella stessa cartella: nomi liberi", disco locale NVMe,
    5.000 file vuoti): 5,1 ms con la lettura unica della cartella (153 ms chiedendo nome per nome),
    su 25,5 s della copia. In rete da misurare.
- **La voce attesa alla rilettura** (`selectAfterRefresh`, con rinomina e avviso; per la copia,
  Nuova cartella e Annulla):
  - si dimentica quando arriva un'altra cartella (non se la lettura fallisce e si resta lì) o si
    cambia scheda (`selectAfterForget`): una rilettura più tardi metterebbe il cursore su un nome
    uguale in un'altra cartella;
  - riaprendo la stessa cartella (clic sul suo preferito) resta: la navigazione scarta la
    rilettura che l'aspettava, e `onListing` la applica alla lettura appena arrivata (`keepAfter`,
    `selectAfterApply`: cursore, rinomina, avviso). Chiede un'altra rilettura solo se la voce manca:
    la lettura è partita prima che la voce ci fosse (Nuova cartella e subito il clic sul
    preferito), e l'osservatore riavviato da `startWatch` non ha visto il cambiamento;
    - vale solo per un clic che arriva prima che la voce sia applicata (in locale la rinomina di una
      Nuova cartella si apre circa 60 ms dopo Ctrl+Shift+N, misurato il 2/12 con una copia
      strumentata): un clic più tardo trova la rinomina aperta, la conferma (`renameCommitAll`,
      DESIGN §7) e la voce attesa non c'è più; la cartella riaperta parte dalla prima voce, e se la
      cartella nuova non si apre si resta sulla cartella creata, selezionata, senza rinomina;
  - **una rilettura sola dopo l'operazione:** all'esito (`onFileJob`, `onFsDone`) la voce attesa
    vale subito se la lettura che la lista ha già la contiene (la rilettura dell'osservatore è
    arrivata prima: `listSelectNow`, `pvSelectNow`, con lo stesso `selectAfterApply` di
    `listReload`); se no la porta quella dell'osservatore;
    - da qui si rilegge solo dove l'osservatore non c'è o non basta (rete, osservatore perso), anche
      con la voce già applicata: il nome si confronta in minuscolo, e una rinomina che cambia solo
      le maiuscole la trova col nome di prima. Così in locale la cartella non si legge due volte;
    - non si applica mentre si apre una cartella (`A.loading`: la voce resta per `keepAfter`) né
      nell'anteprima che sta già passando a un'altra voce (`PV.stale`, la guardia di
      `previewRefresh`). In locale si conta sulla notifica dell'osservatore, come Incolla: su
      un'unità che non avvisa la voce arriva con F5. Misurato il 2/12 in una cartella locale: Nuova
      cartella, copia "nome (2)", Annulla e rinomina fanno salire le ricariche di F12 di una
      ciascuna.
- **Testo negli appunti** (`text.cpp`): Copia e Taglia nelle caselle e "Copia percorso" scrivono
  con `clipSetText`, Ctrl+V legge con `clipAskText`, tutti e due su un thread. Riprovano ad aprire
  gli appunti ogni `CLIP_RETRY` (50 ms) per al massimo `CLIP_WAIT_MAX` (1 s), come Windows Forms e
  WPF; proprietaria resta la finestra di [z]f. Una copia più recente vince: la precedente, se non
  ha ancora scritto, non scrive più (contatore di generazione controllato ad appunti aperti). Nel
  registro "appunti lenti (testo)" oltre 25 ms e "appunti non scritti".
- **L'esito negli appunti** torna con `WM_APP_CLIPSET` (`onClipSet`, con l'avviso del motore
  `clipSetNotice`): "Percorso copiato" arriva solo se il testo è negli appunti, altrimenti un
  avviso dice perché ("gli appunti sono aperti da rdpclip.exe"), e un Taglia non riuscito rimette
  il testo nella casella, selezionato.
- **Rinomina nella riga:** una casella di testo vera (`TextField`, la stessa della barra del
  percorso: cursore, selezione, Ctrl+frecce, appunti), con il nome preselezionato senza
  estensione; lo spostamento avviene su un thread (`fsStart`). La tastiera resta alla lista che
  rinomina (`beginRename`, `previewKeysFor`; DESIGN §8, "Tastiera"): il tasto destro non apre menu
  (`onContextMenu`) e non la passa al testo o all'anteprima (`WM_RBUTTONDOWN`).
- **Il mouse nelle caselle** (`TextField`): `drawField` lascia nella casella dove l'ha disegnata e
  in che frame (`g_frame`, contato da `render`); `fieldAt` (`input.cpp`) trova la casella sotto il
  mouse solo tra quelle dell'ultimo frame, con un pannello aperto solo la sua, e la rinomina solo
  dentro la sua lista.
  - pressione, trascinamento (con il mouse catturato, `g_fieldDrag`) e doppio clic vanno a
    `press`/`dragTo`; la posizione tra le lettere la trova `indexAt` con una ricerca binaria sulle
    larghezze (circa 9 misure di un prefisso per un nome di 255 caratteri, a ogni movimento mentre
    si trascina);
  - misurato il 3/12 in F12 (z-f-dev, 100%), trascinando avanti e indietro nella rinomina di un nome
    di 105 caratteri: preparazione del frame 0,18 ms (peggiore 0,33, come all'apertura della
    rinomina), fine disegno 0,33 ms.

**Perché così.**

- Copia e Taglia di file senza la shell: 20.300 voci in 5,8 ms invece di 545.
- Il testo passa da un thread perché `OpenClipboard` fallisce finché un altro programma tiene
  aperti gli appunti (rdpclip, un gestore degli appunti), `EmptyClipboard` aspetta chi li
  possedeva (un altro processo, che può essere fermo) e chi possiede gli appunti può prepararne il
  contenuto solo quando servono: il thread dell'interfaccia aspetterebbe senza limite.

**Misurato** con `prove\appunti-prova.cpp`: appunti tenuti aperti 0,6 s, la copia riesce in
427 ms; tenuti aperti 3 s, avviso dopo 1,0 s; proprietario fermo 4 s, `EmptyClipboard` aspetta
3,4 s sul thread mentre la lista continua a rispondere.

## Zip

**Come funziona** (`zip.cpp`, `zipout.cpp`; comportamento in `DESIGN.md`, "Archivio zip"). Un
lettore nostro, senza dipendenze e senza zipfldr della shell.

- **Elenco:** si legge la directory centrale in fondo all'archivio (anche zip64, oltre 65.535 voci
  e 4 GB), su un thread; ne nasce un albero di cartelle con i totali già sommati (colonna
  Dimensione, tooltip, anteprima: niente conteggio), indicizzato da una tabella a indirizzamento
  aperto sui nodi, senza allocazioni. Gli ultimi `kZipKeep` (4) archivi restano in memoria, quindi
  entrare nelle sottocartelle non rilegge niente; se l'archivio cambia (dimensione o data) si
  rilegge. Nomi in UTF-8 (bit 11, o il campo Unicode di Info-ZIP) oppure nella codepage OEM del
  sistema, come li scrivono Esplora file e 7-Zip (850 in Italia), e non la 437 della specifica:
  così i nomi sono gli stessi che mostra Esplora file, maiuscole accentate comprese.
- **Percorsi:** il percorso continua oltre l'archivio (`C:\x\foto.zip\2024\mare`), quindi
  navigazione, schede, "Vai a", preferiti, filtro, ordinamento e griglia funzionano come altrove.
  Su un thread questi percorsi li riconosce `zipSplit`/`zipInside` (un `GetFileAttributes` sul
  prefisso che finisce in ".zip", solo se c'è); il thread dell'interfaccia li riconosce dalla
  cartella aperta (`Listing::zipLen`), senza disco, o con `zipPathLike` a vista dove sbagliare
  costa solo un'icona generica. Una funzione nuova che legge un file dal suo percorso passa da lì
  (in memoria con `zipReadMem`). Niente shell su questi percorsi: userebbe zipfldr.
- **Decompressione:** inflate scritto da noi (tabella diretta da 10 bit per i codici di Huffman,
  CRC-32 a 8 byte per passo) e il metodo "stored"; ogni file estratto si controlla col CRC. Gli
  altri metodi (deflate64, bzip2, LZMA, zstd) e gli zip cifrati si lasciano a Windows: l'avviso lo
  dice e si apre Esplora file su quella voce.
- **Aprire, copiare, trascinare** (`zipJobStart`): si estrae su un thread in `%TEMP%\z-f\<n>`, una
  cartella per estrazione; quelle più vecchie di `ZIP_TEMP_KEEP` (3 giorni) si tolgono
  all'estrazione dopo. Poi il doppio clic apre il file estratto, Ctrl+C mette negli appunti i file
  estratti (Incolla funziona in [z]f e in Esplora file), il trascinamento parte quando
  l'estrazione è finita, col tasto ancora premuto (rilasciando prima non parte niente e
  l'estrazione si ferma). L'oggetto dei file per il trascinamento è quello di `dragObjectFor`.
  Oltre `LOADING_AFTER` la barra di stato dice "Estrazione dall'archivio…", rinnovato ogni
  `NOTICE_RENEW` finché dura.
- **Uno zip dentro uno zip** si apre in [z]f solo se è l'ultima richiesta di apertura e l'utente è
  ancora nella scheda e nella cartella da cui l'ha chiesto (salvate nel `ZipJob` con `hereNow` e
  controllate con `stillAt`; la scheda con `TabState::id`, che non cambia chiudendone un'altra) e
  non ne sta caricando un'altra; la copia estratta resta in `%TEMP%\z-f` e il doppio clic
  successivo estrae di nuovo. Un file invece si apre sempre: ogni doppio clic è una richiesta, come
  fuori dagli zip, e la cartella in cui si è non conta per un programma esterno.
- **Anteprima e miniature:** immagini e testo si estraggono in memoria (`zipReadMem`; WIC da un
  `IWICStream`; del testo solo i primi 256 KB, poi l'inflate si ferma).
  - lo zip stesso, selezionato in una cartella normale, mostra nell'anteprima il suo contenuto; uno
    zip dentro uno zip invece mostra le informazioni di un file (`pvDir` risponde `ERROR_DIRECTORY`
    e `pvBuild` ripiega su `pvInfo`), perché il suo contenuto non si legge senza estrarlo. Le icone
    sono per estensione (dentro lo zip il file non c'è sul disco). Le miniature vengono sempre da
    WIC, anche quando si rifanno dopo che l'atlante o la RAM le hanno tolte (`thRestart`).
- **Sola lettura:** l'archivio non si osserva; F5 lo rilegge se è cambiato.

**Perché così.**

- zipfldr della shell rilegge l'archivio a ogni passo.
- L'albero non usa una mappa di percorsi: 44 ms per 70.000 voci, contro 17 della tabella a
  indirizzamento aperto.
- Le miniature dentro lo zip non usano la cache di Windows: passerebbe dalla cartella della shell
  dentro lo zip, cioè da zipfldr.
- Uno zip nello zip si apre solo se l'utente è ancora lì: dopo un'estrazione lunga [z]f non lo
  porta via da dove è andato nel frattempo.

**Misurato:**

- elenco: 70.000 voci (zip64) in 17 ms la prima volta, poi dalla memoria (un `GetFileAttributesEx`
  per sapere se è cambiato) e l'elenco della cartella in 0,1 ms; 177 voci in 0,3 ms;
- decompressione: 138 MB di registro in 244 ms (538 MB/s), 175 file con binari incomprimibili in
  112 ms; tutti identici agli originali (sha1), anche con nomi accentati e in codepage 850
  (`prove\zip-prova.cpp`);
- uno zip di 722 MB estratto da uno zip in 480 ms; tornando alla cartella superiore o aprendo una
  scheda nuova durante l'estrazione si resta lì; trascinare un file da uno zip 4,2 ms sul thread UI
  la prima volta;
- uno zip di 1.200 foto in griglia grande, fino in fondo e ritorno: nessuna richiesta alla shell,
  2.943 decodifiche WIC da 1,28 ms.

## Collegamenti

**Come funziona** (`lnk.cpp`, `links.cpp`; colonna in `DESIGN.md`, "colonna Destinazione").

- **Lettore nostro** (`linkRead`, solo su un thread), senza la shell: LinkInfo, variabili
  d'ambiente come `%windir%`, percorso relativo. La destinazione non si tocca mai, quindi una
  condivisione irraggiungibile non rallenta niente.
- **Senza LinkInfo:** Windows la omette quando, alla creazione, la destinazione non è raggiungibile
  (un'unità di rete non collegata), e resta solo la IDList, l'elenco di elementi della shell.
  `lkIdList` ne legge solo gli elementi di un percorso: radice Computer o Rete, unità, computer e
  condivisione (il nome dal byte 5: il 4 sono i flag di descrizione e commento), poi una voce per
  cartella col nome lungo (blocco `0xBEEF0004`). Le altre radici (cartella dell'utente, Download,
  app) non si leggono: lì la LinkInfo c'è sempre.
- **Colonna Destinazione** (`colonna_destinazione`): che ci sia lo dice il thread di lettura dai
  nomi, così la lista non cambia forma. Le destinazioni le legge un thread nell'ordine della vista
  e restano in memoria per percorso e data, quindi una ricarica le ritrova subito. `linkOf` dà la
  destinazione già letta di una voce, `linkReveal` fa "Apri percorso file". Tooltip e anteprima di
  un .lnk hanno la riga "Destinazione". F12 mostra il tempo del thread.
- **Questo PC** usa la stessa colonna: il thread di lettura (`listRun`) dà il posto della
  destinazione alle unità di rete e ai percorsi di rete (`known`: niente da leggere per
  `linksQueueCurrent`), così la lista non cambia forma; il percorso di rete lo ha già.
  - `\\server\condivisione` di un'unità lo mette il thread UI (`linksDrivesFill`) da
    `SideItem::unc`, che la barra laterale ha già letto dopo il primo frame: nessuna seconda
    chiamata a `WNetGetConnectionW` e niente mpr.dll durante la lettura, anche all'avvio in Questo
    PC. Si rimette all'arrivo della lista e di ogni voce della barra;
  - il clic (`linkOpen`) lì apre la destinazione invece di `linkReveal`. Il nome mostrato viene
    dalla barra laterale (`shownName`, `driveInfo`), al disegno: la voce resta "C:\", che serve ad
    aprirla: una ricerca lineare in `A.drives` per riga visibile.

**Misurato:**

- con `prove\collegamenti-prova.cpp` su tutti i 177 collegamenti del PC: uguali a `IShellLink` di
  Windows, 0,09 ms l'uno contro 0,86; la prima lettura dopo l'avvio del PC circa 5 ms, per disco e
  antivirus, sul thread;
- la sola IDList (28/11, 72 collegamenti di Desktop e menu Start): 35 percorsi uguali a Windows e
  nessuno diverso, come nei collegamenti irraggiungibili creati dalla prova con `--crea`; 0,12 ms
  l'uno. Windows 11 non salva mai una IDList di rete (`SetPath` con un percorso UNC, e anche
  `SetIDList`, danno la sola LinkInfo), quindi `--crea` scrive a mano due collegamenti con la
  radice Rete e l'elemento di rete vero di `SHParseDisplayName` (`\\localhost\C$\…`,
  `\\127.0.0.1\ADMIN$\…`): uguali a Windows; 71 collegamenti del PC tutti uguali, 0,11 ms l'uno;
- Questo PC con la colonna (2/12, F12, 175%, 7 voci: tre percorsi di rete, un'unità di rete, due
  dischi, col tooltip aperto): frame 0,14 ms di CPU, il peggiore 0,38.

## Dialoghi Apri e Salva

**Come funziona** (`filedlg.cpp`; opzione "Dialoghi Apri e Salva nella cartella di [z]f",
`dialoghi`; comportamento in `DESIGN.md`, "Menu contestuale").

- Nessuna DLL negli altri processi: `SetWinEventHook` fuori contesto dice quale finestra passa in
  primo piano. Se è un dialogo Apri o Salva (nuovo o classico), un thread scrive il percorso nel
  campo del nome, preme Apri/Salva (con una cartella il dialogo ci entra) e rimette il nome com'era.
  La scelta di una cartella non si tocca (confermare la sceglierebbe).
- **Attesa del dialogo:** prima di agire aspetta che il dialogo sia pronto (la vista dei file con
  il suo elenco), controllando ogni `FD_POLL` per al massimo `FD_WAIT_MAX`, più `FD_SETTLE`
  (150 ms) di margine. Le risposte del dialogo si aspettano al massimo `FD_MSG_WAIT` (campo del
  nome) e `FD_OK_WAIT` (Apri/Salva). Tutti i tempi stanno in `theme.h`.
- **La cartella si controlla fuori dal turno** (`fdCheckThread`, un thread per richiesta): che
  esista ancora lo chiede `GetFileAttributesW`, che su una condivisione che non risponde aspetta il
  timeout di rete. La richiesta passa al salto solo se è ancora l'ultima e non è passato
  `FD_WAIT_MAX` da quando è arrivata.
- **Un salto alla volta per dialogo** (`FdWork`): ogni dialogo ha al più un thread del salto, che
  fa l'ultima cartella controllata finché ne arrivano.
  - se si torna al dialogo con un'altra cartella durante un salto, conta l'ultima: il salto in
    corso, finché non ha toccato il campo del nome (attesa del dialogo, margine, lettura del nome),
    si lascia appena arriva la richiesta nuova; dopo va fino in fondo, e l'ultima segue;
  - `FD_WAIT_MAX` vale dalla richiesta, non dall'inizio del salto: un salto che arriverebbe più
    tardi (dialogo lento a costruirsi, salto precedente da finire) si lascia, perché intanto
    l'utente lavora già nel dialogo. Il thread UI scrive la richiesta sotto un lock che i thread
    tengono solo per copiarla, quindi non aspetta.
- Con più finestre di [z]f agisce l'ultima usata (HWND in memoria condivisa,
  `Local\z-f-ultima-finestra`, la stessa per `z-f.exe` e la build di prova). Se nessuna l'ha
  scritta, o il suo processo è caduto, agisce la più in alto: la build di prova, che `z-f.exe`
  non conosce, cede se c'è una finestra di `z-f.exe`. Il tempo per F12 (`g_fdJumpUs`, in µs) lo
  scrivono i thread dei dialoghi con `InterlockedExchange64`.

**Perché così.**

- Agire prima che il dialogo sia pronto fa cadere il programma in COMDLG32.
- Due thread sullo stesso dialogo si intreccerebbero: il secondo leggerebbe come nome "vecchio" il
  percorso messo dal primo, e il suo Apri/Salva potrebbe confermare il nome appena rimesso dal
  primo (Salva salverebbe il file).
- Un salto che ha già toccato il campo del nome va fino in fondo, perché solo così il nome proposto
  torna al suo posto.
- Il controllo della cartella dentro il turno farebbe aspettare in fila, dietro una condivisione
  lenta, anche le richieste più nuove. Fuori dal turno i controlli possono essere più d'uno
  insieme, ma toccano solo il disco: sul campo del nome agisce sempre un thread solo.

**Misurato** (novembre 2026, `prove\dialoghi-prova.cpp ritorno`: Salva, cartelle locali; `ritorno`
simula il ritorno rapido senza mouse): notifica sul thread UI al massimo 0,095 ms (crea il thread
di controllo); salto 290 ms sul thread, quasi tutto attesa del dialogo; 220 ms dalla comparsa del
dialogo alla cartella; A 254 ms dopo il ritorno, B 210 ms dopo il suo, nessuna conferma del nome,
nome proposto intatto; un salto lasciato a metà non aggiunge niente (235 ms).

## [z]f al posto di Explorer

**Come funziona** (`integration.cpp`; dalle opzioni o con `z-f.exe --predefinito=si|no`).

- Doppio clic sulle cartelle e sugli zip del desktop, programmi che aprono una cartella o uno zip,
  Win+E e l'avvio di `explorer.exe` aprono [z]f.
- Scrive solo in HKCU: un verbo `[z]f` reso predefinito in `Classes\Directory\shell`,
  `Classes\Drive\shell` e `Classes\CompressedFolder\shell` (la classe con cui Windows apre gli
  zip in Esplora file; il verbo `open` di Windows non si tocca) e il comando di
  `CLSID\{52205fd8-…}\shell\opennewwindow` per Win+E. I valori che c'erano prima si salvano in
  `HKCU\Software\z-f\Ripristino` e si rimettono alla disattivazione.
- Uno zip passato come argomento si apre come cartella (`resolveStartArg`), non selezionato nella
  cartella che lo contiene. Se gli zip sono associati a un altro programma (7-Zip, WinRAR) Windows
  non usa `CompressedFolder` e il verbo resta inerte. Un'integrazione attivata con una versione
  fino alla 1.0.0-beta.5 non ha gli zip: `defaultState` la riconosce (stato 3) e un clic
  sull'interruttore li aggiunge, senza scritture nel registro all'avvio.
- Cestino, Pannello di controllo e gli altri oggetti virtuali restano a Explorer.
- Si registra l'eseguibile da cui lo si attiva: se lo si sposta o lo si cancella, prima va
  disattivato. L'aggiornamento automatico non cambia il percorso, quindi l'integrazione resta.
- Emergenza senza [z]f: `prove\ripristina-explorer.bat`. Prova: `prove\predefinito.bat`.
- La build di prova non scrive nel registro (`kDefaultLocked`; sezione "Nome tecnico"): mostra lo
  stato, e un clic sull'interruttore lo dice con un avviso.

## Aggiornamento automatico

**Come funziona** (`core/update.cpp`, del motore: nomi, file e tag da `id.h`,
`ZF_NAME`, `ZF_FILE`, `ZF_TAG`; il pulsante delle opzioni `updAction` è di [z]f, `options.cpp`;
opzioni `aggiornamenti` e `aggiornamenti_beta`; icona di stato in `DESIGN.md`, "Versione e
aggiornamento").

- **Quando:** `UPD_DELAY` (30 s) dopo il primo frame, e poi ogni `UPD_TICK` (un'ora) se l'ultimo
  controllo (`aggiornamenti_ultimo`) ha più di `UPD_EVERY` (un giorno), la finestra principale fa
  partire un thread a priorità bassa (`updCheck`). Il thread dell'interfaccia riceve solo il
  risultato (`WM_APP_UPDATE`, con un contatore di generazione).
- **Controllo:** chiede all'API pubblica di GitHub le Release del repository della suite (`ZF_REPO`,
  `app/z-f/id.h`), senza login, con WinHTTP (a caricamento ritardato), il proxy del sistema e tempi
  massimi `UPD_TIMEOUT` (10 s) e `UPD_TIMEOUT_READ` (30 s per leggere). Un lettore JSON nostro tiene
  solo `tag_name`, `prerelease`, `draft`, `html_url` e i file. Sceglie la versione più alta del
  canale (Semantic Versioning: `1.0.0-beta.2` < `1.0.0-beta.10` < `1.0.0-rc.1` < `1.0.0`) più nuova
  di quella in uso.
- **Le Release delle altre app** (D-014): il repository è di tutta la suite, e [z]f riconosce le sue
  dal prefisso del tag (`tagVersion`): `z-f-v…` (`ZF_TAG`) e `v…` (`ZF_TAG_OLD`, i tag di prima, e
  quello del rilascio ponte). Le altre (`z-t-v…`) si ignorano.
- **Le pagine:** le Release arrivano a pagine di `UPD_PAGE` (10, circa 110 KB con le note), dalla
  più nuova; si chiede la successiva finché una pagina non ha una Release di [z]f del canale, o una
  di [z]f non più nuova di questa, al massimo `UPD_PAGES` (10). Basta la prima pagina, salvo molte
  Release delle altre app (o beta, per chi non le vuole); più di una lascia nel registro
  "aggiornamento: pagine chieste".
- **Perché ci si ferma anche a una Release non più nuova:** GitHub le ordina per data di
  creazione, quindi quelle dopo sono più vecchie (presuppone che una versione più alta non esca
  prima di una più bassa); senza, chi non vuole le beta scorrerebbe tutte le pagine finché escono
  solo beta.
- **Il nome vecchio:** le copie di prima chiedono `Zyruel/-z-f`; GitHub risponde 301 verso il
  repository nuovo e WinHTTP lo segue (D-013). La Release di questa versione, che si apre dalle
  opzioni, ha il prefisso `ZF_TAG_RELEASE`, che `/rilascio` cambia dopo il ponte.
- **Download e firma:** scarica in memoria `z-f-<versione>.exe` e `z-f-<versione>.exe.sig` e
  controlla dimensione, impronta SHA-256 (il `digest` che GitHub dà per ogni file) e firma ECDSA
  P-256 con la chiave pubblica che [z]f contiene (CNG, `bcrypt.dll`, a caricamento ritardato). La
  chiave privata sta solo sul PC di chi pubblica, cifrata con DPAPI (`strumenti\firma.cpp`).
- **Scambio**, sullo stesso disco: `z-f.exe.nuovo` accanto all'exe, `z-f.exe` → `z-f.old.exe`
  (Windows permette di rinominare un exe in esecuzione), `z-f.exe.nuovo` → `z-f.exe`; se il
  secondo passo fallisce si rimette il primo. Un'altra finestra che controlla dopo lo scambio trova
  già sul disco l'exe giusto (`z-f.old.exe` c'è e l'impronta di `z-f.exe` coincide) e non scarica
  di nuovo. Dopo il primo frame (`updStartup`) la versione nuova cancella `z-f.old.exe` su un
  thread e dice "Aggiornato a [z]f …". Dopo "Aggiorna" la versione di prima la lancia mentre sta
  ancora uscendo, e finché il suo processo c'è il suo exe non si può cancellare: il thread aspetta
  che esca, al massimo `UPD_OLD_WAIT` (10 s).
- **Quando non scambia:** se la cartella non è scrivibile o la Release non ha l'exe firmato,
  l'avviso dice che c'è una versione nuova e un clic apre la sua pagina. Mai su un exe in rete né
  nelle build compilate con `ZF_DEV` (`build.bat z-f dev`, `build_zig.bat`): lì si controlla solo con
  un clic sull'icona (`UpdJob::checkOnly`), per vedere l'icona di stato; ci si ferma prima del
  download. L'ora del controllo si salva come nella build vera, nelle impostazioni di z-f-dev, che
  ha la sua cartella dei dati: quello giornaliero di `z-f.exe` non si sposta.
- **Lo stato è del processo** (`U`, con `g_updLock`): lo leggono le opzioni di ogni finestra e lo
  scrivono il controllo e il suo esito. Il controllo lo prende una finestra sola (`updCheck`, con il
  lock); l'esito va a quella (`U.asker`). Se chiude prima, `WM_DESTROY` del motore la toglie
  (`updWindowClosed`) e l'esito entra lo stesso nello stato (`updOrphan`, da `updFinish` o da
  `workDrain`; nel registro "aggiornamento: esito senza finestra"): le altre finestre possono
  controllare di nuovo. Prova: `finestre-prova.py aggiornamento`.
- **Riavvio di tutte le finestre** (`updRestartAll`, `restartKeep`, `restartQueue`,
  `restartLaunch`): "Aggiorna" manda alle altre finestre del processo (`winsEach`) e a quelle degli
  altri processi di [z]f (`othersPost`, aperti con `--new-window`) un messaggio registrato
  (`z-f.riavvio`). Ogni finestra si chiude (con operazioni sui file in corso aspetta che finiscano)
  e nel suo `WM_DESTROY` lascia al processo posizione e schede (`restartKeep`, la principale per
  prima). Ogni altro processo di [z]f fa lo stesso con il suo file.
- **Il processo nuovo:** finita l'ultima finestra, il processo scrive `riavvio-<pid>.txt` (le schede
  della prima, poi per ognuna delle altre una riga `finestra=<sinistra,alto,destra,basso,
  stato,primo piano>` e le sue schede) e avvia un processo solo con `--riavvio=<pid> --finestra=…`
  per la prima; `--principale` se il processo riceveva le cartelle da fuori (aveva il mutex), anche
  con la principale già chiusa. Lì la prima finestra legge il file sul thread veloce
  (`onStartTabs`).
  - Chi scrive cosa: `--riavvio` e `--finestra` il motore; le schede (`appRestartSave`) e
    `--principale` (`appRestartArgs`) [z]f.
- **Le altre finestre** si aprono dopo il primo frame della prima e il suo passaggio alla GPU (o la
  GPU che non parte; `A.restartRest`, `restartOpenRest`, nel ciclo di `winRun`), così non aspettano
  il driver che la prima sta caricando. Subito se la prima è ridotta a icona (non disegna, il primo
  frame non arriverebbe), e nel suo `WM_DESTROY` se si chiude prima (il file è già cancellato).
  Ricevono le righe già lette (`A.startLines`) senza toccare il disco;
  - *Una finestra che parte durante il riavvio* (Ctrl+N, una cartella da fuori con
    `finestre_separate`) non riceve il messaggio: `restartBegin` e `updRestartAll` segnano il
    processo (`g_restartAll`), e `winRun`, entrata la finestra in `g_wins` con il lock, se lo manda
    da sé. Senza, il processo aspetterebbe lei e l'exe nuovo non partirebbe finché non la si chiude.
  - *Misurato* (5/12/2026, z-f-dev MSVC, due finestre, `prove\finestre-prova.py` come base di uno
    script con soli messaggi): le due finestre tornano con cartelle e posizioni di prima, il file
    sparisce, il processo nuovo riceve le cartelle da fuori. La seconda finestra ha il contenuto a
    32 ms dalla partenza del suo thread, come un Ctrl+N (30); aperta subito dalla lettura del file,
    o dopo il solo primo frame della prima, erano 171–174 ms, l'attesa del driver.
- **Prove:** `--aggiorna-da=<url>` usa un server locale (`<url>/releases.json`) al posto di GitHub,
  e il controllo parte dopo `UPD_DELAY_TEST` (2 s) anche in una finestra secondaria. Il server
  (`prove\aggiornamenti-prova.py`) fa le pagine come l'API, mette davanti Release di un'altra app
  (`--altre=N`), sceglie il prefisso dei tag (`--tag=`) e risponde 301 sotto `/vecchio/`;
  `prove\aggiornamenti-casi.py` fa i casi uno dopo l'altro e dice l'esito di ognuno.

**Perché così.**

- Senza login GitHub dà 60 richieste l'ora per indirizzo: ne serve una al giorno (al massimo
  `UPD_PAGES`, se la prima pagina non basta a decidere).
- Le pagine piccole invece di una grande: di solito basta la prima, e una pagina da 100 Release
  sarebbe circa 1,1 MB a ogni controllo.
- La firma, oltre all'impronta, fa sì che chi entrasse nell'account GitHub non possa distribuire un
  exe che [z]f accetta.
- Lo scambio non cambia il percorso, quindi "[z]f al posto di Explorer" e i collegamenti
  continuano a funzionare.
- Su un exe in rete lo scambio lo farebbe la rete, a metà.

**Misurato** con un server locale: controllo 18 ms, download dell'exe e della firma 25 ms, tutto
sul thread; con il server spento l'errore arriva dopo 2 s, sempre sul thread. Con le Release di
due app (10/12/2026, z-f-dev MSVC, `aggiornamenti-prova.py`): una pagina 15–22 ms, due pagine
21–30 ms. Con GitHub, dall'indirizzo vecchio con il 301: controllo 690–780 ms, download 0,9–1,2 s.

## File di [z]f e impostazioni

**Come funziona** (`core/settings.cpp`: cartella dei dati, scrittura, le chiavi del motore;
`settings.cpp` di [z]f: le sue chiavi con `appSettingsText`/`appSettingsApply`; l'elenco dei file
e la regola di scrittura in `.claude/rules/z-f.md`, "File di [z]f").

- **Scrittura** (`saveDataAsync`): su un thread, con un file temporaneo poi rinominato, così un
  file non resta mai a metà.
  - il temporaneo ha il PID nel nome (due finestre che salvano insieme `profili.txt` non si
    contendono lo stesso), e la rinomina si riprova fino a `SAVE_TRIES` volte se un'altra finestra
    sta leggendo il file proprio allora (`readDataLines` apre anche con `FILE_SHARE_DELETE`);
  - il temporaneo di un processo finito a metà scrittura (`<file>.<pid>.tmp`) lo toglie la prima
    scrittura di quel file in un processo dopo (`saveTmpSweep`, sul thread di scrittura: all'avvio
    sarebbe una lettura in più della cartella; non da `saveFlush`, che all'uscita gira sul thread
    UI), se nessun processo ha quel PID (`OpenProcess` dà `ERROR_INVALID_PARAMETER`); quello di una
    finestra viva resta. Misurato il 3/12 con una copia della funzione su `%APPDATA%\z-f-dev`
    (SSD, 3 giri sui 6 file): 0,10–0,29 ms senza temporanei, 0,24–0,49 ms con uno da togliere, una
    volta per file e processo, sul thread di scrittura;
  - un file che scrivono anche le altre finestre passa a `saveDataAsync` una funzione `merge`, che
    prepara il testo sul thread di scrittura dal file riletto (`profili.txt`,
    `profilesMake`/`profilesDone`). `readDataLines` può dire se ha letto tutto il file (`whole`):
    un pezzo non vale per chi lo riscrive.
- **Le impostazioni** di `impostazioni.txt`, modificabili anche a mano: `dimensione`, `carattere`,
  `barra_laterale`, `barra_laterale_larghezza`, `barra_tempi`, `tema` (`sistema`, `scuro` o
  `chiaro`), `animazioni`, `preferiti_aperti`, `unita_aperte`, `colonne` (quelle mostrate),
  `colonna_<chiave>` per ogni colonna (`colonna_tipo`, `colonna_data`, `colonna_creazione`,
  `colonna_dimensione`, `colonna_attributi`, `colonna_destinazione`), `estensioni`, `anteprima`,
  `anteprima_larghezza`, `anteprima_posizione` (`destra` o `basso`), `anteprima_altezza`,
  `anteprima_vista`, `carattere_anteprima`, `anteprima_formattata`, `annulla_dopo_riavvio`,
  `menu_completo`, `dimensione_cartelle`, `dialoghi`, `riapri_schede`, `finestre_separate`,
  `profili_apertura` (`schede` o `finestra`), `aggiornamenti`, `aggiornamenti_beta`,
  `aggiornamenti_ultimo` (e, solo in lettura, `griglia_dimensione` delle versioni fino alla
  1.0.0-beta.5).
- **Il pannello delle opzioni** (`options.cpp`; sezioni e aspetto in `DESIGN.md`, "Pannello delle
  opzioni") le cambia con effetto immediato. In fondo la versione apre la sua Release su GitHub
  (`kUpdThisRelease`, `shellOpenStart` su un thread), accanto a un collegamento alla cartella delle
  impostazioni.
  - Si dispone a ogni frame mentre si disegna (`drawOptions`): le aree cliccabili (`OP.hits`) e le
    scorciatoie troncate per il tooltip (`OP.tips`, lette da `optionsTipTarget`) sono quelle
    dell'ultimo frame, e l'altezza del contenuto (per lo scorrimento e la barra) si sa alla fine.
    Le spiegazioni vanno a capo con `textLineEnd` (`text.cpp`), a ogni frame: sono una decina di
    righe.
  - Non usa il ritaglio del renderer (`clipBegin`, che serve alle voci dell'anteprima): si
    disegnano solo righe intere e i fondi sotto il mouse si tagliano a mano tra titolo e piede.
    Con la ricerca piena si disegnano solo le scorciatoie, così i risultati sono in cima senza
    calcolare dove cade la loro sezione.
  - *Misurato:* frame con il pannello aperto 0,07–0,08 ms (barra dei tempi, z-f-dev, 2560×1440 a
    100%), anche con tutte le scorciatoie in vista.
- **Lettura all'avvio:** impostazioni, preferiti, viste, recenti, annulla, schede e profili li legge
  `sideFastRun`, e il primo frame lo aspetta al massimo 100 ms.
- **Mai sovrascritti prima della lettura:** nessuno di questi file si scrive prima che sia stato
  letto (`A.sideFastDone`), e quando arriva si unisce a ciò che è cambiato intanto:
  - impostazioni: `settingsSave` ricorda solo le chiavi diverse da quelle dell'avvio
    (`settingsMarkStart`, in `sideStartFast`) e `settingsLoaded` ne rimette i valori sopra quelli
    letti;
  - preferiti: quelli aggiunti prima vanno in fondo a quelli del file, o a quelli predefiniti del
    primo avvio (`favAdopt`);
  - viste: le griglie scelte prima restano, come le più recenti (`viewsLoaded`);
  - annulla: le operazioni fatte prima restano le più recenti (`undoLoaded`);
  - recenti: si sommano (`recentLoaded`);
  - profili: nessun salvataggio prima della lettura (`PF.loaded`).

  Dopo l'unione si salva una volta. Un avvio normale non scrive niente.

**Perché così.** Con il disco lento (antivirus all'accesso, avvio a freddo) l'utente può cambiare
qualcosa prima che i file arrivino, e salvare allora riscriverebbe il file con i valori
predefiniti o con la sola modifica nuova: con la lettura ritardata di 4 s, impostazioni tornate ai
predefiniti, tre preferiti diventati uno, due viste diventate una.

**Misurato:** `settingsMarkStart` 0,02–0,04 ms.

## Compilare: MSVC e zig

Come si compila (comandi da Bash, build di prova, `debug`, programmi di `prove\`, zig, compilazione
incrociata) è in `/prova` (`.claude/skills/prova`, "Compilare"); le regole (zero avvisi, quale exe
usa Zyruel) in `CLAUDE.md` e in `.claude/rules/z-f.md`, "Compilare e provare [z]f". Qui come è fatta la build e perché.

- **`build.bat`** trova `cl.exe` con `vswhere` e ne mette la cartella nel PATH, perché
  `vcvars64.bat` lo chiama per nome: senza, scrive "vswhere.exe non è riconosciuto" (innocuo, ma
  in mezzo all'uscita dove si cercano gli avvisi). L'icona (`app\z-f\z-f.rc`) la compila `rc.exe` del
  Windows SDK in `build\z-f.res`, che va al link con il resto. `build.bat z-f dev` aggiunge `ZF_DEV`
  (sezione "Nome tecnico") e scrive `build\z-f-dev.exe`, che si compila anche mentre `z-f.exe` è
  aperto.
- **Shader:** con `fxc.exe` nel PATH (Windows SDK) si precompilano e l'avvio è più rapido;
  altrimenti si compilano all'avvio, e la barra di stato lo segnala. Per questo `kShaderSrc` in
  `gfx.cpp` è una copia di `shader.hlsl`, doppia di proposito: senza, zig e MSVC senza fxc non
  avrebbero shader. Chi cambia `shader.hlsl` cambia anche lei.
- **zig** (`build_zig.bat`, build di prova): usa gli shader precompilati se `build.bat` li ha già
  prodotti in `build\`. Le intestazioni mingw di zig (anche la 0.17) non dichiarano
  `IWICBitmapSourceTransform`, la decodifica JPEG ridotta dell'anteprima: la dichiara `base.h`
  quando manca, con la dichiarazione del Windows SDK. *Misurato* (29/11, zig 0.17.1): nessun
  avviso con i flag di `build_zig.bat` né con quelli della compilazione incrociata di `/prova`; un
  JPEG da 3840×2400 si decodifica in 23,1 ms, contro 21,4 della build MSVC, quindi anche con zig
  passa dalla decodifica ridotta.
- **Avvisi con zig:** `build_zig.bat` ha quelli della skill `/prova` (`-Wall -Wextra`), un'uscita a
  scelta con o senza `ZF_DEV`, e `build_zig.bat z-f verifica`, che compila le due varianti senza link
  (`-c`, `-O0`) e dice solo gli avvisi, con l'uscita 1 se ce ne sono. `-fsyntax-only` con `zig c++`
  non funziona (zig 0.17.1: "failed to rename … z-f.obj").
  - *Misurato* (4/12, zig 0.17.1): una compilazione `-c` costa 23 s con `-O2` e 10 con `-O0`; la
    verifica intera 11 s, zero avvisi (una delle due varianti era già nella cache di zig: da zero,
    Deduzione, circa 20 s); un avviso messo apposta in una copia esce in tutte e due le varianti.

La build consigliata è quella MSVC (`build\z-f.exe`). Confronto misurato sullo stesso codice e
sulla stessa cartella (WinSxS, 30.000 voci):

| | MSVC | zig |
|---|---|---|
| eseguibile | 324 KB | 668 KB |
| shader | precompilati (0 ms) | compilati all'avvio (circa 4 ms) |
| ordinamento 30k nomi | 4,3 ms | 7,5–8 ms |
| contenuto visibile | 67–73 ms | 69–81 ms (differenza nel rumore) |

**DLL a caricamento ritardato.** Con MSVC, `shell32`, `ole32`, `winhttp` e `bcrypt` si caricano
solo al primo uso (`/DELAYLOAD`); anche `d3d11.dll`, ma per un altro motivo: la caricano subito tutti
gli avvii tranne `--icona` (vedi "Il launcher"):

- `winhttp` e `bcrypt` (l'aggiornamento): il primo uso arriva `UPD_DELAY` (30 s) dopo il primo
  frame;
- `shell32` e `ole32` invece si caricano comunque all'avvio, prima del primo frame: `iconInit`
  (`main.cpp`, dopo Direct3D e prima del primo `render`) avvia il thread delle icone per estensione
  (`iconThread`, `IQ_EXT`), che chiama subito `CoInitializeEx` e `SHGetFileInfoW` per preparare le
  icone di sistema della shell. Il caricamento avviene su quel thread, non su quello
  dell'interfaccia, e così le icone sono pronte prima: per queste due DLL il caricamento ritardato
  sposta il caricamento su un altro thread, ma non lo evita.
  - è un'eccezione voluta: avviare i thread delle icone dopo il primo frame è peggio su tutto
    (novembre 2026, `prove\avvio.bat`, 2 × 20 avvii alternati, mediane: contenuto 58–70 → 71–85 ms,
    prima icona vera 86–99 → 116–131 ms, "prova avvio: icone"; e il processo, chiuso appena arrivata
    la prima icona, restava vivo circa 7 s invece di 0,2, probabilmente per il thread delle voci
    lente ancora sulla rete: vedi "Barra laterale").

WIC (anteprima e miniature, sul loro thread) e mpr.dll (unità di rete, `LoadLibraryExW`) si
caricano solo al primo uso.

## Controllo prima del push

Cosa blocca e come si attiva: `CLAUDE.md` ("Repository" e "Repository pubblico"). Qui come lo fa
`.githooks/pre-push` (solo `sh`, `git`, `grep` e `sed` di Git for Windows).

- **main:** blocca il push diretto su `main`, che si aggiorna solo con la pull request di
  `/rilascio`.
- **Dati da non pubblicare:** per ogni ref in uscita prende i commit che il remoto non ha
  (`remote_sha..local_sha`; per un branch nuovo, quelli che nessun branch del remoto contiene) e di
  ciascuno guarda solo ciò che è nuovo: righe aggiunte del diff (contro il primo genitore),
  messaggio, nomi dei file, nome e email di autore e committer. Blocca:
  - le email che non sono quelle anonime di GitHub (`…@users.noreply.github.com`,
    `noreply@github.com`);
  - i percorsi della cartella di un utente (`X:\Users\…`, `X:/Users/…`, anche con le barre
    raddoppiate dei sorgenti, e `/x/Users/…` di Git Bash); ammessi `utente`, `Public`, `Default` e
    i segnaposto come `<nome>`;
  - i file `.exe`, `.sig`, `.bin`, `.pfx`, `.pem`, `.key`, `.p12`;
  - le parole di `.git/info/parole-private.txt` (una per riga, `#` per i commenti), come parole
    intere (`grep -w`) e senza distinguere maiuscole, così un nome non scatta dentro un'altra
    parola. Quel file sta in `.git`, quindi non si pusha mai, e l'hook, che è pubblico, non
    contiene nessuna parola privata; se manca, l'hook avvisa e non blocca.
- **La segnalazione** dice commit, file e riga (o messaggio, nome di file, email); il messaggio
  finale chiede di correggere i commit (`git commit --amend`, `git rebase -i`).

**Perché così.** Il diff si percorre riga per riga in `sh`, che è lento, solo se un `grep` su
tutto il diff trova già qualcosa.

**Misurato:** un commit 0,7 s; tutta la storia pubblica (6 commit, il primo con tutto il codice)
2,9 s; il caso peggiore, una parola trovata nel primo commit, 4,9 s. Le prove sono in un
repository finto con un remoto nudo locale (21 casi, tutti passati).

## Differenze note rispetto a Explorer

L'ordinamento naturale qui è ordinale, con minuscole e accenti piegati; Explorer usa invece le
regole linguistiche di Windows. Nei casi comuni il risultato è uguale (numeri, maiuscole e
minuscole, lettere accentate). Può differire sui segni di punteggiatura: ad esempio Explorer tende
a ignorare il trattino in "co-op".
