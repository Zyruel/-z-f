---
name: controllo
description: Controlla che il codice di [z]f segua le regole di CLAUDE.md e docs/z-f/DESIGN.md (thread UI, PostMessage e generazione, leggerezza, misure, notice, theme.h e px(), componenti da riusare, foRun, saveDataAsync, kShortcuts, commenti, repository pubblico; e per le cose nuove da cliccare: doppio clic, tasto destro, rotellina con un pannello aperto, dati della versione prima, nomi vecchi rimasti; e la storia o le voci troppo lunghe in DESIGN e ARCHITETTURA) e scrive un resoconto per gravità, senza toccare il codice. Da usare dopo una funzione nuova, prima di un rilascio, o quando Zyruel chiede un controllo delle regole. Argomento: moduli (thumbs, app/z-f/zip.cpp…), "cambiati" (predefinito; con un ref facoltativo, altrimenti dall'ultimo tag di [z]f, e percorsi facoltativi) o "tutto".
---

# /controllo — le regole di [z]f, controllate sul codice

Il controllo **legge e riferisce, non corregge**: nessuna modifica al codice né ai documenti.
Dopo il resoconto, la sessione che ha lanciato il controllo corregge, chiede o rimanda secondo
la classe di ogni segnalazione (§6).

Prima di cominciare, rileggere per intero `CLAUDE.md` (la suite), `.claude/rules/z-f.md` (le
regole di [z]f), `docs/core/DESIGN.md` e `docs/z-f/DESIGN.md`: questa lista viene da lì, e se
quei documenti sono cambiati valgono loro (e la lista va aggiornata).

## 1. Ambito (l'argomento)

- **moduli**: uno o più nomi (`thumbs`, `app/z-f/zip.cpp`, `app.h`, `core/gfx.cpp`); senza
  cartella vale `app/z-f/<nome>` o, se non c'è, `core/<nome>`; senza estensione `.cpp` o `.h`. Si leggono **per intero**, insieme a quello che serve per giudicarli
  (le funzioni chiamate da altri moduli, i gestori dei loro `WM_APP_*`).
- **`cambiati [ref] [percorsi…]`** (anche senza argomento): i file diversi da `ref`, compresi
  quelli non ancora committati. Senza `ref` è l'ultimo tag di [z]f, non `origin/main`: dopo il
  rilascio di un'altra app `main` ha già le modifiche al motore che [z]f non ha ancora pubblicato
  (D-021 in `locale/decisioni.md`). I percorsi, facoltativi, restringono l'ambito; `/rilascio` li
  usa quando escono più app (`core/ build.bat`, `app/z-t/`, `. ':!app/z-t/'`):
  ```
  ref=${ref:-$(git tag -l 'v*' 'z-f-v*' --sort=-creatordate | head -1)}
  git diff --name-only "$ref" -- <percorsi>
  git ls-files --others --exclude-standard -- <percorsi>
  ```
  (`<percorsi>` scritti per esteso, con le virgolette; senza percorsi, niente dopo `--`).
  Si guardano le righe cambiate (`git diff "$ref" -- <file>`), ma si giudicano leggendo la
  funzione intera in cui stanno. Se sono cambiati i documenti, si controlla anche la loro coerenza
  col codice (sezione 3, *documenti*). Il brief del subagente porta il `ref`.
- **`tutto`**: tutto `core/`, tutto `app/z-f/` e i documenti, con quattro subagenti (sezione 2).

**Il controllo lo fa sempre un subagente in sola lettura, mai la sessione che ha scritto il
codice**, anche con un file solo: con pochi file (fino a 3–4 moduli) un subagente, con di più le
fette come per `tutto` (sezione 2, stesso brief, con la fetta sostituita dai file e dal diff da
guardare). La sessione poi verifica le segnalazioni (sezione 4) e scrive il resoconto. Nella
1.0.0-beta.10 i 14 controlli fatti dalle sessioni stesse, con il contesto di chi aveva scritto il
codice (220–407k token), hanno riferito da 0 a 3 punti; il controllo del rilascio, con subagenti a
contesto nuovo sullo stesso codice, 56, e sono servite 4 sessioni di correzione. In più così
`DESIGN.md` intero e il diff non entrano nel contesto della sessione.

In una sessione di lavoro l'ambito di `cambiati` è il codice che va nel commit (`git diff HEAD`
più i file nuovi), non tutto il diff dall'ultimo tag: il resto ha avuto il suo controllo.

**Quando:** sul codice che va nel commit, cioè dopo l'ultima modifica. Se dopo il controllo si
cambia ancora codice (una richiesta in più di Zyruel, una correzione), prima del commit si
ricontrollano i file toccati dopo, con la sezione "Interazione" sulle cose nuove. Nella
1.0.0-beta.7 il controllo delle due sessioni è venuto prima delle ultime richieste (filtro
dell'anteprima, menu ˅), e due dei problemi trovati dal rilascio erano proprio lì.
Il ricontrollo dopo le correzioni si fa sulle sole parti cambiate, nominate nel brief (le funzioni
e cosa fanno ora): nel prompt 011 tre controlli sull'intero diff sono costati 220–240k token
ciascuno, quello sulle sole righe nuove 109k.

## 2. Con `tutto`: quattro subagenti in parallelo

Fette (ogni nome è `app/z-f/<nome>.cpp`, salvo dove c'è la cartella o l'estensione):

- **A**: tutto `core/` (`base.h`, `work.h`, `theme.h`, `ui.h`, `anim.h`, `app-richiami.h`,
  `draw.cpp`, `menu.cpp`, `notice.h`, `tooltip.cpp`, `gfx.cpp`, `text.cpp`, `stats.cpp`,
  `chrome.cpp`, `windows.cpp`, `hybrid.cpp`, `loop.cpp`, `icons.cpp`, `shortcuts.cpp`,
  `settings.cpp`, `update.cpp`, `shader.hlsl`), con le sole regole comuni
  (sezione 3, "Comuni e di [z]f"); di [z]f `main`, `launcher`, `app`, `app.h`, `menu-extra.h`,
  `win-extra.h`, `id.h`, `messaggi.h`, `theme.h`, `render`, `chrome`, `settings`, `integration`,
  `columns`;
- **B**: `input`, `listmouse`, `menu`, `options`, `goto`, `tooltip-extra.h`, `tooltip`, `sidebar`,
  `crumbs`, `tabs`, `tabdrag`, `panes`, `profiles`;
- **C**: `listing`, `watch`, `icons`, `thumbs`, `preview`, `dirsize`, `links`, `lnk`;
- **D**: `fileops`, `shell`, `drag`, `zip`, `zipout`, `filedlg`, `runcmd`, più la
  coerenza dei documenti (sezione 3, *documenti*).

**Ricalcolare le fette** se in `app/z-f/z-f.cpp` (l'elenco dei moduli, in ordine di dipendenza) c'è
un modulo che qui manca o ne manca uno che qui c'è: ogni modulo va in una fetta, tenendo vicini
quelli che lavorano insieme e le fette di dimensioni simili (`wc -l core/* app/z-f/*`). Se le
fette sono state cambiate, dirlo nel resoconto. `core/` sta in una fetta sola anche quando ci
saranno più app: quando arriva [z]t, le sue fette si aggiungono a queste.

I subagenti sono **in sola lettura**: un tipo di agente senza strumenti di scrittura se c'è (per
esempio `Plan`), altrimenti `general-purpose` con l'ordine esplicito di non modificare niente.
Partono tutti nello stesso messaggio. Il brief di ognuno, in italiano:

> Controlli, in sola lettura, che questi file di [z]f seguano le regole del progetto: <fetta>.
> Non modificare nessun file. Leggi prima per intero `CLAUDE.md`, `.claude/rules/z-f.md`,
> `docs/core/DESIGN.md`, `docs/z-f/DESIGN.md` e la sezione
> 3 ("Lista di controllo") di `.claude/skills/controllo/SKILL.md`; poi leggi per intero ognuno
> dei tuoi file e applica la lista punto per punto (usa grep per seguire una funzione negli altri
> moduli quando serve a capire su quale thread gira). Le eccezioni scritte nella lista non sono
> violazioni. Per ogni segnalazione dai: `file:riga`, gruppo (pubblico, correttezza, leggerezza,
> velocità, mai interrompere, coerenza, pulizia), la regola (con il documento e la sezione), cosa
> non va in una o due frasi, uno scenario concreto per la correttezza, una proposta di correzione
> in una riga, e la certezza (sicuro / probabile / dubbio). Niente lodi, niente riassunti dei
> file: solo le segnalazioni, più l'elenco delle eccezioni scritte che hai incontrato.

## 3. Lista di controllo

Il **thread UI** è la procedura della finestra e tutto ciò che chiama: `onKey` e il mouse
(`input.cpp`, `listmouse.cpp`), `render()` e le funzioni `draw*`, i gestori dei messaggi
`WM_APP_*` (elenco in `app/z-f/messaggi.h`, quelli del motore in `core/base.h`), i timer, le notifiche di `SetWinEventHook` fuori contesto e i
metodi di `IDropTarget`. Un **thread** è una funzione passata a `CreateThread` (si chiamano
`…Thread`) o a `workStart` (`work.h`, si chiamano `…Run`) con ciò che chiama. Se non è chiaro dove gira una funzione, si risalgono i chiamanti
con grep prima di segnalare.

**Comuni e di [z]f.** Valgono per tutta la suite, quindi anche per `core/`: Repository pubblico;
Correttezza (thread UI, `PostMessage` e generazione, Zero CPU a riposo); Leggerezza; Velocità; Mai
interrompere; Coerenza (`theme.h`/`px()`, animazioni, pannelli, `drawSpinner`, stati e testi);
Interazione, tranne "I dati della versione prima", che parla dei file di `%APPDATA%\z-f`; Pulizia
(duplicati, commenti, `shader.hlsl`, codice morto); Documenti. Sono solo di [z]f: Percorsi lenti,
Zip e Collegamenti (Correttezza), Voci della lista con `rowH` (Coerenza), Operazioni sui file,
File di [z]f e Scorciatoie (Pulizia), I dati della versione prima (Interazione). In `core/` non
c'è niente di [z]f: un nome di [z]f (`A.`, un campo di `WinLiveExtra`, un `WM_APP_*` di
`messaggi.h`, "[z]f" o "z-f" scritti in un testo invece di `ZF_NAME` o `ZF_FILE`) in una riga di
codice di `core/` è una segnalazione (D-012). Le macro di `id.h` (`ZF_VERSION`, `ZF_ID`,
`ZF_NAME`…) le definisce ogni app per il motore: non lo sono.

### Repository pubblico (va sistemato prima di un push)

- Dati personali: il nome di battesimo di Zyruel o di altre persone, email non anonime, percorsi
  con un nome utente (negli esempi si usano `C:\Users\utente` e `\\server\…`), nomi di server,
  condivisioni e cartelle di lavoro.
- Nomi di altri file manager presi a confronto (Explorer ed Esplora file sono Windows: ammessi).
- File che non devono esserci: `.exe`, `.sig`, chiavi.
- Come si controlla: per i commit, l'hook del pre-push; con `tutto` su tutta la storia
  (`echo "refs/heads/dev $(git rev-parse HEAD) refs/heads/dev 0000000000000000000000000000000000000000" | sh .githooks/pre-push nessun-remoto`),
  con `cambiati` sui commit che il remoto del ramo non ha (lo sha di `origin/<ramo>` al posto degli
  zeri, `origin` come remoto e il ramo corrente al posto di `dev`: in una copia di lavoro è
  `dev-core`, `dev-zf` o `dev-zt`, D-023; un ramo non ancora pushato usa `origin/dev`). Per i file non ancora committati, le parole di
  `.git/info/parole-private.txt` cercate con `git grep -i -w -F -f` (senza le righe `#` e vuote).
  Con `-w`, parole intere, come il pre-push: senza, una parola privata contenuta in una parola
  comune dà falsi allarmi (prompt 041: tre righe di DESIGN e `da-verificare.md` segnalate per
  niente).
  Le parole private non si scrivono mai in un file del repository, nemmeno nel resoconto in
  `build\`: si dice "parola privata" con `file:riga`.

### Correttezza (CLAUDE.md, principio 3; DESIGN §1.3; ARCHITETTURA, "Regole comuni del codice")

- **Disco, shell, rete o attese sul thread UI.** Da cercare: `CreateFile`, `GetFileAttributes*`,
  `FindFirstFile`, `ReadFile`/`WriteFile`, `CopyFile`/`MoveFile`/`DeleteFile`,
  `CreateDirectory`, `GetDiskFreeSpace*`, `GetVolumeInformation`, `SH*` e `IShellFolder`/
  `IShellItem` (anche `SHGetFileInfo`), `ShellExecute*`, `CreateProcess`, `CoCreateInstance` di
  oggetti della shell, `WNet*`, `WinHttp*`, gli appunti (`OpenClipboard`, `OleGetClipboard`:
  possono aspettare un altro processo), `SendMessage` verso finestre di altri processi,
  `WaitFor*`, `Sleep`, `Present` col vsync, `Flush`. Vale anche per le cose piccole: creare una
  cartella, avviare un processo, aprire o chiudere un handle su una cartella, scrivere il log. Un
  lock preso dal thread UI non si tiene mai durante una scrittura su disco.
- **Ciò che deve stare per forza sul thread UI** (OLE: l'oggetto della shell per Copia o per
  trascinare, `shellObjectFor`; `IDropTarget`) si misura con `hitchLog` ("oggetto della shell
  lento"), perché i cicli modali della shell sono esclusi dal registro dei messaggi lenti
  (`g_modalCalls`, `core/loop.cpp`); il menu completo della shell e i comandi senza menu (Shift+Canc, Proprietà di
  una o più voci, della cartella e della barra laterale, Apri con) passano dal thread del menu
  (`shellVerb`/`shellVerbPath` → `smSend` → `smRun`), non dal thread UI: `SHObjectProperties` o
  `SHOpenWithDialog` sul thread UI sono da segnalare.
- **Lavoro su un thread senza `PostMessage` e contatore di generazione.** Il risultato arriva al
  thread UI con un messaggio e il gestore lo scarta se la generazione non è più quella corrente
  (`gen`, `watchGen`, `sideGen` in `app.h`, `pvCancelled`), presa da `workGen`. Va segnalato anche:
  - **un lavoro su un thread che non parte con `workStart` o non consegna con `workPost`**
    (`work.h`, ARCHITETTURA "Il lavoro sui thread passa da `work.h`"): un `CreateThread` nuovo, un
    `PostMessage` con un puntatore nel `lParam`, un dato senza la sua riga `ZF_WORK` accanto alla
    struttura, un contatore `++` per "l'ultima richiesta" al posto di `workGen`. Restano fuori, ed è
    giusto così: i thread che vivono quanto qualcosa (osservatori di `watch.cpp`, `smThread`,
    `filedlg.cpp`, `winThread`, `saveThread`, `logThread`), l'avvio della GPU (`hwThread`,
    `gpuRecoverThread`, `d3dPreload`), le code del processo (`dsThread`, `iconThread`,
    `linksThread`, `thThread`: consegnano con `workPostOnce`, smettono con `workGone`), `profPost`
    (`profiles.cpp`: la stessa consegna col lock delle finestre), `updFinish` (`core/update.cpp`:
    `PostMessageW` col lock dell'aggiornamento; se non consegna, `updOrphan`, che è anche il
    rilascio di `ZF_WORK_FREE`) e i messaggi col timer dei profili
    (`profilesRequeue`, `profilesTimerHandOff`, con il motivo scritto lì). Restano `++` anche i
    contatori che non sono "l'ultima richiesta" di un lavoro (piano dei thread in `locale/piani`,
    "Le generazioni"): l'ordine delle scritture tra finestre (`g_clipSetGen`, `g_setSeq`,
    `g_profOpGen`/`PF.gen`), le code del processo (`askGen`/`queueGen`, `LK.gen`, `I.gen`,
    `TH.gen`/`ThClient::gen`, `TH.sizeGen`), `g_smGen` del menu della shell, `filedlg.cpp`, e le
    generazioni che non sono lavori su un thread (`fontGen`, `mdGen`) o copiano una generazione
    (`listGen`, `forListGen`, `pendingGen`, `fromGen`, `keyGen` copiano `Listing::gen`;
    `noticeGen` `A.gen`, `refreshGen` `PV.gen`);
  - un thread che scrive direttamente nello stato dell'interfaccia (`A.…`), salvo un valore di
    misura atomico per F12 con il commento che lo dice;
  - due lavori dello stesso tipo che possono sovrapporsi sullo stesso oggetto senza che il
    secondo superi il primo (anche quando il thread non consegna niente, ma agisce su una
    finestra o un file).
- **Percorsi lenti:** rete e unità ottiche passano da `slowPath` (niente letture in background,
  dopo le locali); i file solo online da `onlineOnly` (non si leggono); il tipo di unità da
  `driveKind`, le radici di rete da `uncShareRoot`.
- **Zip:** niente shell sui percorsi dentro uno zip (zipfldr). Sul thread `zipSplit`/`zipInside`,
  sul thread UI `Listing::zipLen` (o `zipPathLike` solo dove sbagliare costa un'icona); un file
  si legge con `zipReadMem`; aprire, copiare, trascinare con `zipJobStart`.
- **Collegamenti:** `linkRead` e `netPlacesRead` solo su un thread; la destinazione già letta con
  `linkOf`.
- **Zero CPU a riposo** (DESIGN §1.4): si disegna solo con `A.dirty` o con `A.animActive` mentre
  qualcosa si muove; niente timer o animazioni che restano accesi senza motivo.

### Leggerezza (CLAUDE.md, principio 1; DESIGN §1.1)

- Una libreria nuova in `build.bat`/`build_zig.bat`, o un `LoadLibrary` nuovo, va giustificata.
- shell32, ole32, winhttp e bcrypt sono a caricamento ritardato (`/DELAYLOAD` in `build.bat`); mpr
  si carica al primo uso (`mprProc`, `sidebar.cpp`). Una chiamata a una loro funzione **prima del
  primo frame** (in `main.cpp` o in ciò che l'avvio chiama) le carica all'avvio: è da segnalare.
  Eccezione: `d3d11.dll` è a caricamento ritardato per il processo dell'icona (`--icona`), ma ogni
  avvio che apre una finestra la carica subito su un thread (`d3dPreload`, `core/avvio.cpp`, dal
  `main.cpp` dell'app): lì è voluto.
- Niente processi in più all'avvio; ciò che non serve al primo frame parte dopo, nel blocco
  "dopo il primo frame" di `main.cpp` (barra laterale, `dropRegister`, dimensioni delle cartelle,
  collegamenti, `fdStart`, `updStartup`). Una cosa nuova messa prima di lì va giustificata con
  la misura dell'avvio (`prove\avvio.bat`).

### Velocità (CLAUDE.md, principio 2; DESIGN §1.2; ARCHITETTURA, "Misure e diagnostica")

- Una funzione nuova ha la sua misura: una riga in F12 (`appStatsRows` in `render.cpp`; per la suite `core/stats.cpp`), un `hitchLog` con la soglia
  `LOG_*` di `theme.h` per i casi lenti, o la barra dei tempi; e in `docs/z-f/ARCHITETTURA.md` la riga
  "Misurato: …". Con `cambiati`: se c'è codice nuovo senza misura o senza la riga in
  ARCHITETTURA, si segnala.
- Lavoro ripetuto per ogni frame o per ogni voce che potrebbe stare in una cache (testo misurato,
  stringhe ricostruite, ricerche lineari su elenchi grandi).

### Mai interrompere (CLAUDE.md, principio 6; DESIGN §1.7)

- Niente dialoghi nostri (`MessageBox`, `TaskDialog`, `DialogBox`, finestre di conferma): si agisce
  e si avvisa con `notice()`. Le conferme ammesse sono quelle della shell (eliminazione
  definitiva) e le finestre di Windows chieste dall'utente (Connetti unità di rete, Proprietà).
- Ogni azione senza un effetto visibile immediato dà un avviso (DESIGN §7, *Avvisi*); gli errori
  dicono cosa e perché (§9).

### Coerenza (CLAUDE.md, principio 5; DESIGN §2–§9)

- **Numeri visivi fuori da `theme.h`/`px()`:** colori (`0xFF…`) fuori da `theme.h`, misure e
  raggi scritti come numeri, costanti `ui::` usate senza `px()`. Anche i **tempi**: durate delle
  animazioni, ritardi, timer (`SetTimer` con un numero), soglie del log e tempi del lavoro in
  background (ARCHITETTURA, "Regole comuni del codice": come `WATCH_BATCH`, `SIDE_RELOAD`, `ZIP_TEMP_KEEP`) stanno in
  `theme.h`, non in costanti locali del modulo. Eccezioni scritte: i `+ 1`/`- 1`/`- 2` di 1 px per
  le linee, `ROW_EXTRA` arrotondato con `lroundf`, le metà per centrare (`* 0.5f`, `/ 2`), la
  scala stessa (`A.scale`, in `core/` `UI.scale`). Costanti che non sono visive né tempi (id dei controlli di Windows,
  dimensioni di buffer) restano dove servono.
- **Animazioni** solo con `approach`, `hoverFadeUpdate`/`hoverAlpha`, `easeOut`, `fadeA`, con le
  costanti `ui::TAU_*` e `ui::DUR_*`, sotto i 150 ms; ogni animazione imposta `A.animActive`
  finché si muove; con `animazioni=0` arriva subito all'obiettivo.
- **Pannelli sovrapposti** senza `panelEnter` (ingresso) e `drawPanel` (ombra, fondo, contorno).
- **Voci della lista** (posizione, fondo, voce sotto il mouse) calcolate con `rowH` invece che con
  `itemRect`/`itemBg`/`itemAt`/`gridParts` (`app.cpp`). `A.rowH` in sé è legittimo (altezze di
  barre, menu, barra laterale): si segnala solo dove calcola una voce della lista, perché in
  griglia sbaglierebbe.
- **`drawSpinner`** solo mentre un lavoro è davvero in corso (più il resto del primo giro) e dove l'utente sta guardando
  (DESIGN §5).
- Stati, colori e testi come DESIGN §2, §6 e §9: gerarchia del testo col colore e mai con
  dimensione o grassetto; un solo carattere (eccezione: il testo nell'anteprima); testi in
  italiano con la sola prima lettera maiuscola, " · " tra i valori, numeri con la virgola
  decimale; ogni elemento interattivo ha il tooltip con la scorciatoia presa da `kShortcuts`
  (`shortcutsOf`).
- Un elemento visibile nuovo è descritto in DESIGN §7.

### Interazione (con `cambiati`: per ogni cosa nuova o cambiata che si clicca o si preme)

Non sono regole scritte altrove, ma i problemi che i controlli delle sessioni non trovavano e
la revisione o il rilascio sì (7 correzioni nella 1.0.0-beta.6). Si seguono nel codice i
messaggi che arrivano davvero (`input.cpp`, `chrome.cpp`, `options.cpp`; quelli comuni in `core/loop.cpp`, `uiWndProc`):

- **Doppio clic** (`CS_DBLCLKS`: il secondo clic arriva come `WM_LBUTTONDBLCLK`, o
  `WM_NCLBUTTONDBLCLK` nella cornice): un pulsante che apre o chiude non si richiude né si
  riapre al secondo clic, un collegamento non apre due volte la pagina, un pannello appena
  aperto non prende il secondo clic come un clic fuori. Sbagliato tre volte nello stesso ciclo
  (◨, ⚙, la versione nelle opzioni).
- **Tasto destro** sull'elemento nuovo e sullo spazio vuoto intorno (barra del titolo: il menu
  di sistema): un menu giusto o niente, mai il menu di un'altra cosa.
- **Rotellina e Ctrl+rotellina, tasti e scorciatoie con un pannello aperto** (opzioni, menu,
  "Vai a", anteprima): agiscono sul pannello o non fanno niente, mai su ciò che sta sotto e non
  si vede.
- **Un gesto in corso** (trascinare una scheda, un bordo tra riquadri, un rettangolo di
  selezione, un file): **tutto il resto è inibito** finché il gesto dura (deciso da Zyruel il
  9/12/2026). Si segue nel codice ogni altro ingresso: tutti i tasti del mouse e il loro doppio
  clic, rotellina verticale e orizzontale, tasti laterali, ogni scorciatoia (anche quelle che
  aprono un pannello o chiudono una scheda), i tasti del menu. Ognuno non fa niente; solo Esc
  annulla il gesto, come per la scheda trascinata (DESIGN §7). Nella 1.0.0-beta.13 il controllo
  del 043 ne ha trovati 3, il rilascio altri 5 e la revisione un sesto.
- **I dati della versione prima:** se cambia il formato di un file di `%APPDATA%\z-f` o il nome
  di un'opzione, la lettura di quelli vecchi (una riga vecchia di `viste.txt` deve ridare la vista
  che era).
- **Ciò che è stato tolto o rinominato** (una voce di menu, un pulsante, una scorciatoia): grep
  del nome vecchio e del suo simbolo in `core/` e `app/`, nei documenti e nel README; nessun commento,
  tooltip o avviso lo nomina ancora.

Le segnalazioni vanno nel resoconto con lo scenario ("doppio clic su ⚙: …"); ciò che si può
provare solo a mano va anche in `prove\da-verificare.md`.

### Pulizia (CLAUDE.md, principio 4 e "Convenzioni del codice")

- **Codice duplicato o componenti rifatti** invece di riusati. L'elenco è in
  `.claude/rules/z-f.md` ("Componenti da riusare"), le primitive e i componenti del motore in
  CLAUDE.md ("Componenti da riusare del motore"): primitive (`rect`, `rrect`, `drawText`, `drawUiIcon`, `drawIcon`),
  `panelEnter`/`drawPanel`, `menuAdd`/`menuPlace`, `drawPanelItem`/`drawPanelScroll`,
  `drawTextMarked`, `readSubfolders`, `tipRow`, `readInfo`/`fileRows`/`driveRows`,
  `pvImage`/`pvText`/`pvBigIcon`, `itemRect`/`itemBg`/`itemAt`/`gridParts`,
  `TextField`/`drawField`, `slowPath`/`onlineOnly`/`driveKind`/`uncShareRoot`,
  `clipSetFiles`/`hdropPaths`, `clipSetText`/`clipAskText`, `zipSplit`/`zipInside`/`zipReadMem`/`zipJobStart`,
  `linkRead`/`linkOf`/`linkReveal`, `netPlacesRead`, `parentOf`, `notice`, `shellOpenStart`, `drawSpinner`, `drawFold`/`drawFoldArrow`/`drawFoldName` (il titolo che apre e chiude: la freccia ˅/› non si disegna a mano),
  `drawBarBand`/`drawBarCount`/`drawBarView`/`drawBarFilter` (barre in fondo, lista e anteprima),
  `drawListItems`/`layoutItems` con `ListPane` e `PaneScope` (lista e anteprima di una cartella),
  `remapByName`, le colonne e i gruppi (`columns.cpp`: `FileRows`, `colBucket`; la tabella del motore, `core/table.h`: `TableFilter`, `tableFilterInto`, `tableValues`, `tableGroupsBuild`; le colonne, `core/table-cols.cpp`: `tableColsPlace`, `tableColSetWidth`, `tableDragStart`/`Move`/`End`, `tableColFit`, `tableHeadDraw`, `tableMenuCols`/`tableMenuGroups`/`tableMenuFilter`; le righe, `core/table-rows.cpp`: `TableLines` con `lines()`, `TableFilterBar`, `tableSel*`/`tableSelEach`, `tableEnsureVisible`/`tableScrollToItem`, `tableLineStep`/`tablePageStep`, `tableItemBgDraw`, `tableCursorDraw`, `tableGroupHeadsDraw`, `tableFilterBarDraw`),
  `MenuItem::keep`, `hereNow`/`stillAt`, `tabsSerialize`/`layoutParse`/`tabsRestore`/`panesRestore`, `panePrevText`/`panePrevApply`, `updCheck`/`updAction`/`drawUpdateIcon`/`updRestartAll`/
  `restartLaunch`, la cornice (`core/chrome.cpp`, i pulsanti di [z]f in `chrome.cpp`). Anche due funzioni nostre quasi uguali in moduli
  diversi.
- **Operazioni sui file** (copia, sposta, Cestino) fuori da `foRun` e senza `undoPush`; rinomina
  e nuova cartella fuori da `fsStart`.
- **File di [z]f** in `%APPDATA%\z-f` scritti fuori da `saveDataAsync` (file temporaneo, poi
  rinominato).
- **Scorciatoie** scritte a mano in `onKey` invece che in `kShortcuts` (`options.cpp`): a mano
  restano solo i tasti che dipendono dal contesto (frecce, Esc, Backspace, Ctrl+V, Ctrl+1…9…).
  Una voce di menu con scorciatoia si collega in `kShortcuts` (`shortcutFor`), non con il testo
  del tasto scritto a mano.
- **Commenti** non in italiano, o che dicono il cosa invece del perché; commenti rimasti veri solo
  per il codice di prima.
- **`shader.hlsl`** solo ASCII: `grep -nP '[^\x00-\x7F]' core/shader.hlsl`.
- Codice morto: funzioni, campi o costanti di `theme.h` che nessuno usa più.

### Documenti (con `tutto`, fetta D; con `cambiati`, se i documenti sono cambiati)

- Ogni componente e ogni funzione nominati in CLAUDE.md, in `.claude/rules/z-f.md`, in "Regole comuni del codice" di
  ARCHITETTURA.md e in questa lista esiste davvero (grep nel codice).
- `kShortcuts` contro la tabella "Scorciatoie" di `docs/z-f/LEGGIMI.md`: tasti mancanti, in più o descritti in
  modo diverso.
- Ogni modulo di `app/z-f/z-f.cpp` è nella tabella dei moduli di `docs/z-f/ARCHITETTURA.md`, e viceversa.
- I valori citati in DESIGN.md (`PAD_X` 12, `R_M` 8…) coincidono con `theme.h`.
- Le opzioni di `impostazioni.txt` elencate in ARCHITETTURA coincidono con quelle lette in
  `core/settings.cpp` (le chiavi del motore) e in `settings.cpp` (quelle di [z]f).
- **Niente storia in DESIGN e ARCHITETTURA** (`docs/README.md`, righe di tutti i file): la regola
  scritta non è bastata, ARCHITETTURA è raddoppiata in tre rilasci. La parte meccanica la trova
  `python .claude/skills/controllo/documenti.py [ref]` (così legge e basta), lanciato dalla radice
  della copia di lavoro che ha i documenti (per [z]t, `dev-zt`): guarda i `DESIGN.md` e
  `ARCHITETTURA.md` di ogni cartella di `docs/` (core, z-f, z-t…), senza un elenco da tenere. Con
  `cambiati` sulle righe cambiate rispetto a `HEAD` (o al ref dell'ambito, come l'ultimo tag), con
  `tutto` sui file interi. Segnala:
  - DESIGN: date, "prompt NNN", chi ha scelto (Zyruel, Claude, "proposto da", `idee.md`): data e
    motivo vanno in `locale/scelte-design.md`;
  - ARCHITETTURA: date fuori da una misura, "prompt NNN", "*Provato*";
  - voci di elenco e paragrafi oltre 100 parole (soglia scelta da Zyruel): con `cambiati` quelli
    toccati, da accorciare o dividere; con `tutto` il numero e i dieci più lunghi, in una riga.
    Chi poi le divide con Edit lancia `documenti.py riallinea [ref]`, che scrive: riporta a 100
    caratteri, con le continuazioni rientrate, le voci con la prima riga cambiata rispetto al ref.

  Chi controlla legge poi le righe che lo script dà come indizio, e giudica: in ARCHITETTURA un
  "prima…" che racconta il codice vecchio ("prima si scriveva dal thread UI"; "prima di…" che dice
  l'ordine nel codice va bene) e una misura con il confronto con la build di prima (di una misura
  resta solo l'ultima; il confronto tra due modi di fare la stessa cosa, misurati insieme, resta);
  e il lavoro da fare ("da portare su `dev-core`", "quando serve una terza copia"): ARCHITETTURA
  dice com'è, il lavoro da fare sta in un prompt, in `idee.md` o in `da-sistemare.md`.

### Eccezioni scritte (non sono violazioni)

- Il `MessageBox` se Direct3D non parte all'avvio (`main.cpp`; DESIGN §1.7).
- Il `MessageBox` di `winStateMissing` (`base.h`, solo `ZF_DEV`), senza `MB_SYSTEMMODAL`: stato
  di una finestra usato da un thread di lavoro (DESIGN §1.7).
- `dwmFlush` nel passaggio WARP → GPU, una volta; l'attesa della GPU con F12 aperto
  (ARCHITETTURA, "Regole comuni del codice").
- L'attesa del contesto Direct3D preso da un'altra finestra (`CtxLock` in `render`, un suo frame
  con il Present) e quella del driver della GPU per una finestra che parte mentre si carica
  (`devForWindow`): ARCHITETTURA, "Regole comuni del codice".
- `saveFlush` a finestra già distrutta: fine processo (`main.cpp`), `WM_ENDSESSION` e `WM_DESTROY`
  dell'ultima finestra del processo principale prima di liberare il mutex (`input.cpp`; ARCHITETTURA, "Regole comuni del
  codice").
- L'avvio prima del primo frame (`main.cpp`): la consegna della cartella a un [z]f già aperto,
  l'attesa del thread del driver con "solo GPU", la breve attesa delle prime letture (`firstWait`,
  `core/avvio.cpp`).
- I debiti tecnici noti di CLAUDE.md (l'attesa vsync lunga, i ritocchi da 1 px): non si
  segnalano come nuovi, solo se il codice li peggiora.

Un'eccezione incontrata si cita in fondo al resoconto, in una riga, senza contarla.

## 4. Verifica

Ogni segnalazione (dei subagenti o propria) **si controlla leggendo il codice** a quel
`file:riga`, con le funzioni intorno, prima di riferirla:

- il thread è davvero quello UI? la chiamata tocca davvero il disco o aspetta? il numero è
  davvero visivo o un tempo? il componente rifatto esiste davvero e farebbe lo stesso lavoro?
- se è un'eccezione scritta, o il codice fa già la cosa giusta poco più in là, è un falso
  allarme: si scarta.

Si dice quanti falsi allarmi sono stati scartati (e, in una riga ciascuno, perché, se sono pochi).
Ciò che resta incerto dopo la lettura si riferisce con "da verificare" e il motivo.

## 5. Resoconto

Solo il resoconto: **nessuna modifica**. Ordinato per gravità:

1. Repository pubblico (prima di un push)
2. Correttezza (con l'interazione)
3. Leggerezza e velocità
4. Mai interrompere
5. Coerenza
6. Pulizia (con i documenti)

Forma:

```
# Controllo delle regole — <ambito>, <aaaa-mm-gg>, commit <sha breve>

<N> file, <M> righe. Segnalazioni: <X> (falsi allarmi scartati: <Y>).

## Correttezza
- `app/z-f/modulo.cpp:123` — cosa non va, in una o due frasi (scenario concreto).
  Regola: CLAUDE.md principio 3 / DESIGN §1.3. Proposta: correzione in una riga.
...

## Eccezioni scritte incontrate
- `app/z-f/main.cpp:265` — MessageBox di Direct3D (DESIGN §1.7).
```

Un gruppo senza segnalazioni si scrive con "nessuna". In chat il resoconto si dà intero se è
breve; con `tutto` si scrive anche in `build\controllo-codice.md` (`build/` è escluso da git) e in
chat vanno i numeri e le segnalazioni più gravi, con il percorso del file.

## 6. Dopo il resoconto: le classi L, M, D

Ogni segnalazione verificata prende una classe, come al rilascio (`/rilascio` §2):

- **L** (locale): un errore nel codice che la sessione ha scritto, con una correzione chiara nel
  punto. **Si corregge senza chiedere**, poi il ricontrollo delle parti cambiate (§1). Si chiede
  solo se la correzione è grande o tocca codice che la sessione non ha scritto. Nella
  1.0.0-beta.13 la domanda "quali correggo?" ha avuto almeno 12 volte su 14 la risposta "tutte",
  e due volte Zyruel ha dovuto insistere ("Devi correggere gli errori che stai facendo").
- **D** (scelta di Zyruel: "è voluto?", due strade): si chiede **subito** con `/zw:decide` se
  Zyruel c'è; se non c'è, va in `docs/z-f/da-sistemare.md`, "Da decidere". Nella 1.0.0-beta.13 le voci
  da decidere sono salite da 1 a 7, 5 dai controlli dei riquadri.
- **M** (meccanismo nuovo: un thread, un formato, un tentativo): diventa un prompt in
  `docs/prompt/`, non si scrive qui.

I punti "dubbio" che restano dopo la verifica vanno in `docs/z-f/da-sistemare.md` con lo scenario.
Nel resoconto in chat si dice cosa si è corretto, cosa si chiede e cosa è andato dove.

**Con il contesto oltre circa 300k** le correzioni non si fanno in questa sessione: il resoconto,
con le classi, va in `build/controllo-NNN.md` (NNN il prompt) e si offre una sessione nuova
(`start_session`, "offer", contesto "fresh") che corregge, ricontrolla e chiude il prompt. Nella
1.0.0-beta.13 i 69 giri oltre 400k sono tutti nelle correzioni dopo il controllo dei prompt 032,
033 e 036 (oltre 300k dal giro 80–110); il 038, corretto così da `build/controllo-038.md`, è
rimasto a 379k.
