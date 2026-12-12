# Prove che solo Zyruel può fare

Le prove aperte che Claude non può fare, tolte da `da-verificare.md` il 9/12/2026. Ogni voce
comincia con la sua marca:

- `(Zyruel)`: serve il tuo PC o la tua mano: il monitor a 175%, un tasto tenuto mentre il mouse è
  premuto (lo strumento dello schermo non lo fa), un trascinamento da o verso Explorer, un'altra
  app, un'unità o un telefono veri, il registro di Windows, un giudizio a occhio o una scelta.
- `(lavoro)`: serve una rete o un server veri (una condivisione, un NAS, un'unità di rete).

Le voci già marcate `(Zyruel)` o `(lavoro)` sono le originali; quelle a cui la marca è stata
aggiunta il 9/12 sono dedotte da Claude dal testo (`(lavoro)` se nomina un server, un NAS o una
rete, `(Zyruel)` per il resto): se una marca è sbagliata, o una voce la sa fare Claude, rimettila in
`da-verificare.md`. In cima sta la «Passata a 175%», che raccoglie tutte le prove da fare sul
monitor di Zyruel, con la sezione di origine tra parentesi quadre; le altre sezioni vanno dalla più
nuova alla più vecchia, con lo stesso titolo di `da-verificare.md`, e valgono le stesse regole: la prova fatta si toglie (cosa è stato provato, da
chi e come resta nella storia di git), una prova fatta solo in parte resta con tra parentesi la
parte già provata. Le prove da fare con lo schermo, a PC libero, sono in `da-verificare.md`
(`/prove-schermo`). **Le voci scadono:** a ogni rilascio quelle delle sezioni di due versioni
prima si tolgono, dopo il sì di Zyruel (`/rilascio` §2); resta solo chi porta `(Zyruel,
importante)` o `(lavoro, importante)`.

## Passata a 175% (z-f-dev, dicembre 2026)

Le prove da fare sul monitor di Zyruel, a 175%, raccolte qui il 9/12/2026 da sezioni diverse;
tra parentesi quadre la sezione di origine (le sezioni rimaste senza altre prove, come «XML
formattato nell'anteprima» e «Scorciatoie della revisione prima della 1.0.0-beta.10», non ci sono
più: la loro storia è in git). Gli screenshot di Claude sono a 100% e ridotti: per
l'aspetto da vicino (nitidezza, allineamenti, troncamenti) serve il tuo schermo. Si fa in una
passata sola, con `prove\dev.bat` e una cartella di prova (`prove/cartella.sh`).

- [ ] (Zyruel) [da «Il motore: il grafico degli ultimi secondi (prompt 100)»] A 175% in `build\motore-minimo.exe` (e con `--chiaro`): la linea di 1 px (2 dal 200%) è netta nei tratti piatti e liscia in quelli obliqui; l'area al 25% e l'arancio della seconda serie si leggono nei due temi; l'area non esce dagli angoli arrotondati del fondo. Se l'aspetto va bene, `GRAPH_AREA_ALPHA` e `C_GRAPH_2` diventano Deciso in DESIGN §2 e §7.
- [ ] (Zyruel) [da «Schede del primo riquadro (prompt 047)»] A 175%: il blocco ⚙ profili ▯ sopra la barra laterale a 150 e a 252 px, con un nome di profilo lungo (si accorcia, ▯ resta tutto dentro), e la prima scheda a filo con quelle degli altri riquadri.
- [ ] (Zyruel) [da «Riquadri nei profili e nelle finestre riaperte»] A 175%: un profilo con 3 riquadri riaperto, finestra dalla misura minima dei riquadri (`panesFit`: cornice di Windows e barra del titolo a 175%), anteprime di ogni riquadro al loro posto.
- [ ] (Zyruel) [da «Scheda trascinata: guide visibili (prompt 048)»] A 175% e col mouse vero: la croce di guide (40 px, 6 px tra i riquadretti) è della misura giusta, le icone sono nitide e la guida scelta cambia colore senza scatti; se l'aspetto va bene lo si segna Deciso in DESIGN §7 ("Proposta di Claude" per ora). Anche il tema chiaro: il testo scuro sulla guida al 60% si legge.
- [ ] (Zyruel) [da «"Vai a" esegue file e comandi (prompt 054)»] A 175%: in "Vai a" la riga "Esegui:" (icona e testo) si legge come le altre voci del pannello, e il suo tooltip (programma, parametri, cartella di lavoro) sta nella finestra.
- [ ] (Zyruel) [da «Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata»] l'aspetto della linea d'inserimento a 175%, il cartellino col titolo.
- [ ] (Zyruel) [da «Riquadri, fase 4: osservatori, icone e miniature di tutti i riquadri»] A 175%: 4 riquadri in Icone con immagini, le miniature nitide e nessun riquadro vuoto.
- [ ] (Zyruel) [da «Riquadri, fase 3: dividere, disegnare e attivare»] A 175%: 1, 2 e 3 riquadri, finestra stretta; il bordo di 1 px tra i riquadri si
  vede abbastanza, e il punto per prenderlo col mouse non è troppo stretto (a 100% sta tra la
  barra in fondo e la fila di schede sotto, largo pochi pixel).
- [ ] (Zyruel) [da «Processo unico, fase 5: un device per tutte le finestre»] A 175%, due finestre affiancate che scorrono insieme: niente scatti né sfarfallio.
- [ ] (Zyruel) [da «Dissolvenze leggere: menu, "Vai a", glifi»] a 175%, a occhio: le dissolvenze si notano appena e non rallentano niente.
- [ ] (Zyruel) [da «XML formattato nell'anteprima»] L'aspetto dei colori dell'XML a 175%, da vicino (gli screenshot di Claude sono ridotti).
- [ ] (Zyruel) [da «Gruppi»] a 175%: intestazioni (freccia nella colonna delle icone, nome nella colonna dei nomi) in
      tutte le viste, `GROUP_GAP` tra i gruppi, Elenco con la riga delle intestazioni;
- [ ] (Zyruel) [da «Filtro per colonna»] a 175%: imbuto, fondo sotto il mouse e titolo con la freccia dell'ordinamento nelle colonne
      strette (il titolo finisce in "…" se non c'è posto), menu sotto l'intestazione;
- [ ] (Zyruel) [da «Colonne a scelta ed estensioni nascoste»] a 175%, tutte le colonne visibili: niente titoli tagliati con le larghezze predefinite;
- [ ] (Zyruel) [da «Banda in fondo all'anteprima»] a 175% (Zyruel).
- [ ] (Zyruel) [da «Anteprima a tutta altezza»] a 175% (Zyruel).
- [ ] (Zyruel) [da «⚙ al posto del menu ≡, ▯ nella riga del percorso»] **a 175%** (Zyruel): ⚙ e ▯ ben centrati, e la distanza fra ▯ e ← uguale a quella fra ☆ e ◨;
- [ ] (lavoro) [da «Unità sotto Questo PC nella barra laterale»] aspetto a 175%: spazio tra i preferiti e Questo PC (`GAP_L`), rientro delle unità, freccia
  allineata a quella di "Preferiti", nomi lunghi delle unità di rete tagliati prima dello spazio libero;
- [ ] (Zyruel) [da «Unità sotto Questo PC nella barra laterale»] a 175%, la sfumatura della pillola della voce in uso su Questo PC e sulle unità;
- [ ] (Zyruel) [da «Pannello delle opzioni dalla revisione di design», «Scorciatoie della revisione
  prima della 1.0.0-beta.10», «Piccole correzioni di da-sistemare»] Il pannello delle opzioni, con le
  descrizioni più lunghe (a 175% se ne troncano di più): le spiegazioni vanno a capo bene; le
  etichette e le descrizioni troncate hanno il tooltip col testo intero (le scorciatoie nuove della
  sezione Vista, le righe Dimensione del testo (Ctrl+/−, predefinita Ctrl+0), Barra laterale (Ctrl+B),
  Anteprima (Alt+P), Posizione dell'anteprima (Alt+Shift+P)); quante lettere del nome di un'unità
  restano prima di "… (C:)". (A 100% provati da Claude: l'1/12 i tooltip delle righe; il 4/12
  notte il triplo clic "nel Markdown letto: il paragrafo", il quadratino del JSON o XML, Ctrl+C ·
  Ctrl+A "quando ha la tastiera" e "Rotellina di lato · Shift+rotellina" troncate, col testo intero
  e i tasti nel tooltip; "rotellina" nella ricerca trova anche la riga nuova.)
- [ ] (Zyruel) [da «Processo unico, fase 3: cartelle da fuori e riavvio», «Una finestra per ogni
  cartella aperta da fuori»] L'opzione "Una finestra per ogni cartella aperta da fuori" (Ctrl+, →
  Integrazione con Windows): l'interruttore si accende e si spegne, e la nota, più lunga di prima,
  si legge intera e va a capo bene.

## Correzioni del controllo del rilascio 1.0.0-beta.14 (z-f-dev, dicembre 2026)

- [ ] (lavoro) "Vai a" con la cartella aperta su un'unità di rete, con il server spento: scrivere
  `foto mare 2024` non blocca la lista, e un comando scritto dopo (`notepad`) ha la sua riga
  "Esegui:" entro pochi secondi, non dopo decine.

## Frame, messaggi, F12, cornice, GPU e finestre nel motore (prompt 078, z-f-dev, dicembre 2026)

- (Zyruel) **Cambio di DPI:** una finestra trascinata da uno schermo al 100% a uno al 175% e
  ritorno (`WM_DPICHANGED`, ora nel motore): misure, testo, icone e icona della finestra giusti
  dopo ogni passaggio, la finestra non salta di posto.

## Lo stato dell'interfaccia in UiState (prompt 067, z-f-dev, dicembre 2026)

- (Zyruel) **Ogni finestra con la sua scala:** con i due schermi a scale diverse (il 10/12 erano
  tutti e due a 96 DPI), due finestre dello stesso processo (Ctrl+N), una per schermo: testo e
  misure giusti in tutte e due, anche dopo aver spostato una finestra sull'altro schermo; il menu
  del launcher aperto sull'altro schermo con la scala di quello.

## Il lavoro sui thread, gli altri moduli (prompt 062, z-f-dev, dicembre 2026)

Provati da Claude il 10/12 a schermo: WinSxS con la colonna Dimensione, l'anteprima (JSON,
cartella), lo zip (dentro, copia e incolla fuori, trascinamento verso i Preferiti), un file
trascinato nei Preferiti, le miniature, la barra laterale con le unità di rete, 10 finestre nuove
chiuse a lettura in corso. Restano:

- [ ] (Zyruel) **Un file trascinato da Explorer** in una cartella della lista di [z]f: si copia
      come prima, e l'annulla (Ctrl+Z) lo toglie.
- [ ] (lavoro) **Connetti unità di rete, Disconnetti e Ricollega…** dalla barra laterale (anche
      su un preferito-file in una condivisione scollegata): il dialogo di Windows, poi la voce
      aggiornata, come prima.

## L'icona del launcher (prompt 056, z-f-dev, dicembre 2026)

Si prova con `build\z-f-dev.exe --icona` (l'icona è a parte dalla tua: classe, mutex e messaggi di
z-f-dev). Provato da Claude il 9/12 senza schermo, con `prove\icona-prova.py` (i messaggi di Explorer
simulati): un solo menu per più clic di fila con [z]f spento, il menu nel processo acceso con [z]f
acceso, "Chiudi" che fa uscire il processo, il secondo `--icona` che esce, memoria e DLL
(`ARCHITETTURA.md`, "Il launcher"). Il clic vero sull'icona, l'aspetto e il fuoco servono a te:

- [x] (Zyruel) Il clic vero: sinistro e destro sull'icona aprono il menu, a destra e sotto il punto
  del clic se ci sta, e con [z]f spento e acceso (`NIN_SELECT`, `WM_CONTEXTMENU`). Con l'icona
  nascosta nei "pulsanti nascosti" (la freccia ^) funziona lo stesso. L'icona è nitida a 175% e il
  tooltip dice "[z]f".
- [x] (Zyruel) Il menu prende subito la tastiera (frecce, Invio, Esc) dopo il clic sull'icona, anche
  quando l'ultimo programma attivo era un altro (`AllowSetForegroundWindow` dall'icona, e per il
  processo solo menu `launcherSpawn(…, &h)`). Con `--menu=` da Bash ha funzionato; dal clic dipende
  da chi ha l'ultimo input.
- [ ] (Zyruel) Il doppio clic sull'icona non apre e richiude il menu, né ne apre due; un clic
  sull'icona a menu aperto lo chiude e il rilascio non lo riapre (`g_menuLive` torna a 0 prima della
  scelta). Con [z]f spento: un clic mentre il processo del menu sta partendo non ne avvia un secondo.
- [ ] (Zyruel) "Chiudi" toglie l'icona e il processo esce (Gestione attività: nessun `z-f.exe
  --icona`); riavviata l'icona, la voce c'è di nuovo. Un secondo `--icona` con l'icona accesa non fa
  niente.
- [x] (Zyruel) Explorer riavviato (Gestione attività → Esplora risorse → Riavvia): l'icona ricompare
  da sola (`TaskbarCreated`). Non provato da Claude: riavviare Explorer tocca la tua sessione.
- [ ] (Zyruel) Le tre proposte aperte di `locale/scelte-design.md` §10: il posto del menu vicino
  all'icona (sopra, se l'icona è in basso), "Chiudi" che toglie solo l'icona fino al prossimo accesso
  (con il prompt 057: ora la toglie e basta), l'aspetto.
- [ ] (Zyruel) Con un secondo schermo di scala diversa: l'icona nell'area di notifica di quello schermo
  è nitida e il menu si apre con la sua scala (vale anche la voce del 055 qui sotto).

### L'opzione "Icona di [z]f all'avvio di Windows" (prompt 057)

Provata da Claude il 9/12 con `z-f-dev` sulla chiave di prova (`HKCU\Software\z-f-dev\ProvaRun`, che
Windows non legge), con tasti e clic veri da script e PC fermo: l'interruttore acceso scrive la voce e
avvia l'icona (6 ms di scrittura, icona pronta in 30 ms), il secondo `--icona` esce, spento toglie voce e
icona (0,14 ms), registro pulito. Servono a te, sul registro vero (`z-f.exe`):

- [x] (Zyruel) Accendi l'opzione in `z-f.exe`: l'icona compare subito e l'avviso dice "Icona di [z]f
  accesa a ogni avvio di Windows". `reg query HKCU\Software\Microsoft\Windows\CurrentVersion\Run /v z-f`
  dà `"…\z-f.exe" --icona`. Spegnila: l'icona sparisce, la voce non c'è più.
- [x] (Zyruel) Acceso, esci da Windows e rientra (o riavvia): l'icona c'è da sola, anche con `z-f.exe`
  chiuso, e un clic apre il menu. Se all'accesso l'icona manca, guarda `build\z-f-log.txt`: "icona del
  launcher: non si aggiunge" dice che l'area di notifica non era pronta; riprova ogni 3 secondi per un
  minuto (`ICON_RETRY_MS`, `ICON_RETRY_MAX`).
- [x] (Zyruel) "Chiudi" nel menu con l'opzione accesa: l'icona sparisce, l'interruttore resta acceso, e
  torna al prossimo accesso.
- [x] (Zyruel) Con la voce che punta a un altro eseguibile (`z-f-dev.exe` nella tua, o un exe spostato)
  l'interruttore è spento e la spiegazione, azzurra, dice che un clic la assegna a questo.
- [x] (Zyruel) Il testo dell'etichetta e della spiegazione ("Vicino all'orologio, con i preferiti a un
  clic anche senza una finestra di [z]f"): vanno bene, o li cambi?
- La chiave `HKCU\Software\z-f-dev` (vuota) resta dalla prova di Claude, ma tu non la vedi: il 10/12
  `reg delete HKCU\Software\z-f-dev /f` ha dato "Impossibile trovare la chiave" in tre terminali (anche
  da amministratore) mentre `reg query` dai processi di Claude la trova. Deduzione: Claude è
  un'app a pacchetto (MSIX, `Get-AppxPackage` dà `Claude_pzs8sxrjxfjjc`) e le scritture in HKCU dei suoi
  processi vanno in un registro privato; niente da togliere per te, e il guard non lascia cancellarla
  a Claude.

## Il menu del launcher (prompt 055, z-f-dev, dicembre 2026)

Provato da Claude il 9/12 a 100% con `build\z-f-dev.exe --menu=x,y`, tasti e mouse veri, catture dei
pixel: [z]f spento (processo solo per il menu: cartella → un [z]f normale con la cartella; file → la
sua app; file che non c'è → un [z]f con l'avviso; Esc, clic fuori e perdita del fuoco finiscono il
processo), [z]f acceso (il menu nel suo processo; cartella → scheda, Nuova finestra, Opzioni… con
il pannello aperto, avviso d'errore nella finestra più in alto), il bordo dello schermo (si apre
verso sinistra e in alto), 60 preferiti (scorrono con la rotellina), registro pulito.

- [ ] (Zyruel) A 175%, a occhio: gli angoli arrotondati e l'ombra della finestra del menu (Windows
  11: `DwmSetWindowAttribute` e `CS_DROPSHADOW`) vanno d'accordo con il contorno del pannello
  (`drawPanel`), senza una cornice o un angolo quadrato dietro; le voci, le icone e il testo sono
  come nel menu contestuale della barra laterale. Proposta di Claude, da confermare insieme.
- [ ] (Zyruel) Con Windows 10 (o senza angoli arrotondati): il menu resta leggibile, con gli angoli
  del pannello e l'ombra di Windows.
  (Le prove dall'icona vera, che erano qui, sono nella sezione del prompt 056.)
- [ ] (Zyruel) Un secondo schermo con scala diversa: il menu si apre con la scala dello schermo del
  clic e dentro la sua area di lavoro.

## "Vai a" esegue file e comandi (prompt 054, z-f-dev, dicembre 2026)

Il resto della sezione l'ha provato Claude il 9/12 (tasti veri e catture dei pixel con
`prove\finestre-prova.py`, a 100%): riga "Esegui:", Invio, parametri, cartella di lavoro, cartelle,
completamento `.exe`, ↓ e Tab, Ctrl+Invio, clic centrale, `.dll` con avviso e senza finestre di
Windows, tooltip, registro pulito.

- [ ] (Zyruel) Un programma che chiede l'amministratore, con UAC rifiutato: nessun avviso nella barra
  di stato (`ERROR_CANCELLED`, `gotoRunFail`). Serve la tua mano sulla finestra di UAC.

## Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- (Zyruel) un riquadro stretto: mancano le guide di lato; Esc a metà gesto con il mouse vero premuto
  (provato con messaggi del mouse e un Esc vero, non con il tasto fisico) e rilascio fuori dalle
  guide: non succede niente; scheda con un caricamento in corso,
  mossa o staccata;
- (Zyruel) Esc con la scheda solo premuta (sotto la soglia): annulla e non svuota selezione o
  filtro (serve un tasto con il mouse premuto: lo strumento lo rifiuta); un file trascinato con
  "Vai a" aperto non ha bersaglio (come per la scheda, il clic fuori chiude Vai a); quanto dura il rilascio di una scheda (nel registro compare "scheda trascinata: rilascio lento"
  solo oltre `LOG_MSG`: se non compare, è sotto la soglia);

## Riquadri, fase 4: osservatori, icone e miniature di tutti i riquadri (z-f-dev, dicembre 2026)

Dal prompt 042 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC l'8/12. Provato da Claude
l'8/12 con lo schermo (z-f-dev MSVC, 100%): un file copiato nella cartella mostrata da un riquadro
non attivo compare lì, e nell'anteprima di cartella; le miniature in Icone compaiono in tutti i
riquadri; chiudere riquadri con le miniature in corso; memoria e frame con 1, 2 e 4 riquadri
(ARCHITETTURA "Riquadri"). Riprovato da Claude l'8/12 sera con lo schermo (z-f-dev MSVC, 100%):
due riquadri sulla stessa cartella (file nuovo da fuori e rinomina in uno compaiono in tutti e
due); la cartella di un riquadro non attivo rinominata da fuori (la segue) e poi cancellata (risale
alla cartella sopra, gli altri riquadri continuano; l'avviso però compare nella barra del riquadro
attivo: `docs/z-f/da-sistemare.md`, "Da correggere"); un'unità fatta con `subst` e tolta mentre un
riquadro non attivo la mostra (nessun blocco; l'osservatore riparte solo quando si attiva il
riquadro: `da-sistemare.md`); una scheda in background di un riquadro non attivo, con un file
creato intanto nella sua cartella, lo mostra appena la si apre (che non osservi non si vede a
schermo). Registro pulito. Dopo le due correzioni, riprovato da Claude l'8/12 notte con lo schermo
(z-f-dev MSVC, 100%, riquadro di sinistra non attivo su `Z:` fatta con `subst`, quello di destra
attivo su `C:\`): la cartella del riquadro di sinistra cancellata da fuori dà l'avviso rosso nella
barra di quel riquadro, non in quella dell'attivo, e sparisce alla scadenza; `Z:` tolta e rimessa
due volte, i file creati dopo il ritorno compaiono nel riquadro di sinistra senza attivarlo, anche
uno creato più tardi senza toccare l'unità (l'osservatore è ripartito). Riprovato con il filtro per
lettera: `Z:` tolta, arriva `Y:` (un'altra `subst`), poi torna `Z:`: i file nuovi compaiono nella
lista e nell'anteprima di cartella del riquadro di sinistra, senza attivarlo. Registro pulito. Restano:

- [ ] (lavoro) Una cartella di rete mostrata da un riquadro non attivo, con la rete che cade e
  torna: nessun blocco, e la lista si aggiorna quando si attiva il riquadro o con F5 (Windows non
  segnala il ritorno di una condivisione; con `subst` riparte da solo, provato da Claude l'8/12, sopra).
- [ ] (lavoro) Con 4 riquadri in Icone in cartelle di centinaia di immagini, il riquadro attivo si
  riempie per primo. Claude, 8/12: con 4 × 366 immagini finte da 3 MB (`griglia-prova.py`) e la
  finestra allargata di colpo, le miniature nuove arrivano in tutti e quattro entro circa 100 ms
  (catture ogni 60 ms), l'ordine non si vede; serve una decodifica più lenta (in rete, o foto vere
  grandi). I riquadri non attivi scorsi con la rotellina hanno subito le loro miniature, senza
  attivarli.

## Riquadri, fase 3: dividere, disegnare e attivare (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Dopo le correzioni del controllo: × sull'unica scheda di un riquadro non attivo lo chiude al
  primo clic, e un doppio clic rapido sulla × con due schede ne chiude una sola; clic centrale su
  un altro riquadro durante una rinomina la conferma; Ctrl+W col bordo tra due riquadri ancora
  premuto non fa crash; Alt+Tab durante il trascinamento di un bordo lo ferma; tasto destro su
  una voce di un menu che sporge in un altro riquadro; la barra di scorrimento del riquadro di
  sinistra si prende fino al bordo; la barra laterale non si allarga oltre i minimi dei riquadri;
  sul bordo della barra laterale all'altezza di un riquadro non attivo c'è ↔; tooltip di ⚙ con il
  riquadro in alto a sinistra non attivo (provato da Claude l'8/12: c'è e non sparisce muovendo
  il mouse); F6 col tasto premuto su una voce selezionata: muovendo non si trascina la selezione
  dell'altro riquadro; un nome non valido in una rinomina e un clic su un altro riquadro: la
  casella resta aperta in quello attivo, con un avviso solo.

## Profili con tutte le finestre (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Due monitor: un profilo salvato con una finestra sul secondo, aperto con il secondo staccato:
  la finestra compare sul primo.

## Processo unico, fase 5: un device per tutte le finestre (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) GPU persa vera, con due finestre aperte: driver reimpostato (Win+Ctrl+Shift+B da
  tastiera vera, con lo schermo che lampeggia; o un aggiornamento del driver): le due finestre
  tornano a disegnare, nel registro "GPU ripristinata" per ognuna (la "GPU persa" la scrive solo
  chi disegna dopo la perdita).

## Processo unico, fase 3: cartelle da fuori e riavvio (z-f-dev, dicembre 2026)

Dal prompt 034 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig il 5/12. Provato da
Claude il 5/12 con soli messaggi e processi (uno script dello scratchpad sopra gli aiuti di
`prove\finestre-prova.py`, e un Alt vero per portare davanti una finestra): con
`finestre_separate` una cartella da fuori apre una finestra nuova nello stesso processo, sulla
cartella; senza, diventa una scheda della finestra più in alto (provato con l'una e con l'altra
davanti); chiusa la prima finestra il processo riceve ancora; il riavvio (il messaggio
`z-f-dev.riavvio` a tutte e due, quello che manda "Aggiorna") riapre un processo solo con le due
finestre, cartelle e posizioni di prima, con `--principale`, e il file di riavvio sparisce. Restano:

- [ ] (Zyruel) "Aggiorna" vero dalle opzioni con due finestre (Ctrl+N; una anche aperta con "Nuova
  finestra"), su una **copia** dell'exe con `prove\aggiornamenti-prova.py` (`/prova`): il riavvio di
  tutte, con le loro schede e posizioni, e in primo piano quella da cui si è cliccato; dopo il
  riavvio `schede.txt` ha le due finestre e `aperto=` del processo nuovo; poi "Aggiornato a [z]f …".
  Attenzione: la copia di `z-f.exe` ha la classe di [z]f vero, e "Aggiorna" riavvia anche le
  finestre di Zyruel; si fa solo con le sue chiuse. (Con una finestra sola provato il 25/11 dalla
  Release 1.0.0-beta.3, 731a3d4. Sezioni di origine: "Processo unico, fase 4" e "Aggiornamento
  automatico e riapertura delle schede".)
- [ ] (Zyruel) Con `finestre_separate`, doppio clic su una cartella in Explorer (o Win+E con [z]f al posto
  di Explorer): la finestra nuova viene in primo piano, sopra Explorer.

## Giunzione rinominata, code delle miniature con più finestre (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) Una giunzione su un'unità collegata (`Z:\…`), aperta e rinominata da fuori: la
  lista va a `Z:\…\nome nuovo`.
- [ ] (lavoro) Una cartella su `Z:\` (unità di rete collegata) rinominata cambiando solo le
  maiuscole: la lista resta su `Z:\…`, senza avviso (le radici ora passano da `sameDir`, che in
  rete chiede l'id del file al server).

## Indietro e Avanti con la voce, atlante dell'anteprima, unità collegate (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) le dissolvenze, a occhio: scorrendo tra una cartella e un file nell'anteprima in
      Icone le sue miniature non rientrano in dissolvenza; Ctrl+rotellina nella lista da 20 a 100%:
      quelle dell'anteprima restano ferme (lo screenshot arriva a dissolvenza finita);
- [ ] (lavoro) una cartella su una `Z:` collegata a una condivisione, rinominata da un altro PC o
      da Explorer: la lista resta su `Z:\…`, e una rinomina di sole maiuscole non dà "Cartella
      spostata in".

## Glifo del preferito, pannello F12, colonne, menu, rinomina (z-f-dev, dicembre 2026)

Da `docs/z-f/da-sistemare.md` (NOVITA 1.0.0-beta.13, Correzioni). Compilate senza avvisi con MSVC il
4/12. Provate da Claude a schermo il 4/12 sera: glifo fermo, clic a 41 ms che apre il menu del
glifo, cestino che arma e toglie; F12 senza hover, clic, tasto destro, rotellina, e rettangolo che
passa sotto; F12 con l'anteprima in basso (24 righe per colonna a 984 × 672, anche con la lista al
minimo); colonne che cedono Destinazione e poi Nome, doppio clic sul bordo; menu che scorre in una
finestra bassa (rotellina, frecce, PagGiù fino ad "Altre opzioni…", barra lunga uguale e in fondo,
nessuna riga che comincia con un separatore; "›" alto 11 voci intere); rinomina in Icone grandi
che resta sul nome ridimensionando. Restano:
- [ ] (lavoro) preferito-file che si apre: l'anello nella colonna, il cestino a sinistra (con un
      file locale l'apertura è troppo veloce per vedere l'anello). (Claude, 4/12 notte: su
      `\\192.0.2.1`, che non risponde, l'anello sta nella colonna del glifo e il cestino alla sua
      sinistra; resta un file su una condivisione lenta che poi si apre.)
- [ ] (Zyruel) F12 aperto sopra la lista, i cursori: niente manina su una destinazione di
      collegamento, freccia anche sopra il bordo di una colonna (lo screenshot non mostra il
      cursore); file trascinati da Explorer sopra il pannello: nessuna cartella evidenziata,
      cursore di divieto, il rilascio non fa niente (lo strumento non trascina da Explorer);
- [ ] (lavoro) preferito-file su una condivisione lenta, mouse sopra prima che compaia l'anello
      (`LOADING_AFTER`): il cestino resta nella colonna delle frecce e l'anello compare alla sua
      sinistra; uscendo, l'anello torna nella colonna; uscendo verso il preferito accanto, e
      tornando subito (ritorno rapido), cestino e anello non si scambiano di posto;
- [ ] (lavoro) lo stesso col glifo rosso: mouse su un preferito di rete raggiungibile, il server
      cade e il glifo compare alla sinistra del cestino; clic sul glifo: il menu si apre sotto il
      glifo, lì dove sta; doppio clic sul glifo: il secondo clic non richiude il menu; clic sul
      cestino: "Togli?" subito a sinistra del cestino, il glifo più a sinistra.

## Sei piccole correzioni: avvisi, maiuscole, F5, profili (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) con `build\z-f.exe`, due clic veloci su "[z]f al posto di Explorer": il secondo dà
      "Modifica del registro in corso" (nella build di prova l'interruttore non scrive il registro);
      con le opzioni aperte in due finestre, il clic in una sposta l'interruttore anche nell'altra,
      e l'avviso dell'esito compare solo nella prima.

## Una finestra è un thread: correzioni del controllo (z-f-dev, dicembre 2026)

Prompt 038 (ARCHITETTURA, "Stato della finestra"). Provate da Claude con script il 4/12:
impostazioni e tema tra due finestre, finestra nuova con il testo appena cambiato, thread del menu
della shell finiti alla chiusura, timer dei tentativi di profili.txt passato a un'altra finestra,
20 aperture e chiusure. Provate da Claude a schermo il 4/12 sera (due finestre dello stesso
processo, con Ctrl+N): C:\Windows contato nella seconda, chiusa a metà, e nella prima il conto di
C:\ riparte e finisce; profili.txt tenuto aperto in esclusiva, "Lavoro" salvato di nuovo nella
prima e aperto dalla seconda: "Impossibile aprire il profilo Lavoro in una nuova finestra:
profili.txt non è ancora salvato, riprova", e dopo lo sblocco il file scritto. Il menu delle colonne
aperto nella prima mentre la seconda nasconde una colonna non si dà con mouse e tastiera: il menu
della prima si chiude già quando la prima perde il primo piano. Restano:
- [ ] (Zyruel) tema "Come Windows" con due o tre finestre aperte, cambiando chiaro/scuro in
      Windows: tutte cambiano, nessun fondo sbagliato in un ridimensionamento (le impostazioni di
      Windows);
- [ ] (Zyruel) una finestra nuova che non parte (difficile da provocare: troppi oggetti grafici,
      driver in errore): l'avviso compare nella finestra da cui la si è chiesta.

## Valori per finestra, code che consegnano alla finestra giusta (z-f-dev, dicembre 2026)

Prompt 033 (ARCHITETTURA, "Stato della finestra"). Con una finestra non deve cambiare niente.
Compilato senza avvisi con MSVC (di prova e normale) e zig il 3/12; provato senza schermo: 50
avvii confrontati con la build di prima (`prove\avvio-confronto.sh`), memoria uguale. Le prove a
schermo non sono state fatte (accesso allo schermo non dato). Ogni voce: niente "fuori finestra"
nel registro. Provate da Claude a schermo il 4/12 sera, registro senza "fuori finestra": Icone
grandi in 2.830 immagini (PagGiù ×25, Fine, PagSu ×40: le miniature arrivano), anteprima in Icone
cambiando voce in fretta (immagini e cartelle), colonna Dimensione e Destinazione, tooltip di una
cartella, Shift+F10 con un clic subito dopo (il menu non compare) e poi normale, zip (copia fuori,
due copie di fila: incollato solo l'ultimo; trascinamento di una cartella), profilo creato,
osservatore, percorso di rete che non risponde nella barra laterale. Restano:
- [ ] (Zyruel) "[z]f al posto di Explorer" (solo avviso): il classificatore di Claude Code ha
      fermato il clic sull'interruttore.

## Stato della finestra thread_local (z-f-dev, dicembre 2026)

Prompt 032 (ARCHITETTURA, "Stato della finestra"). Compilato senza avvisi con MSVC (build di
prova) e zig (di prova e normale) il 3/12; provato senza schermo: avvio, icone, barra laterale,
passaggio alla GPU e 120 frame (`prove\avvio-confronto.sh`, 30 avvii); il controllo scatta
davvero con un thread che usa `A` (copia di prova: "fuori finestra: A" nel registro, messaggio).
Ogni voce: il registro non deve avere "fuori finestra", e z-f-dev non deve chiudersi da solo.
Provate da Claude a schermo il 4/12 sera, registro senza "fuori finestra" e nessuna chiusura:
anteprima di immagine, testo, Markdown e cartella, miniature in Icone grandi; tooltip di un file e
di una cartella, colonna Destinazione; menu nostro e della shell, rinomina, Copia e Incolla, due
Ctrl+Z; trascinamento sul preferito di una cartella ("Spostato in tb") e da un'altra finestra; "Vai
a", Cartella delle impostazioni (si apre in una scheda), profilo creato; zip, un file copiato fuori;
osservatore nella lista e nell'anteprima di una cartella. Restano:
- [ ] (Zyruel) "[z]f al posto di Explorer" nelle opzioni (nella build di prova solo l'avviso: il
      classificatore di Claude Code ha fermato il clic);
- [ ] (Zyruel) uno zip: aprire un file dentro (porta davanti l'app del file, che lo strumento non
      può chiudere);
- [ ] (Zyruel) un dialogo Apri di un altro programma che salta nella cartella di z-f-dev;

## Nuova cartella e Nuovo file nel menu (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) Ctrl+Z dopo Nuovo file e rinomina su una condivisione di rete: nessuna finestra
      "eliminare definitivamente?";

## Voci che tolgono qualcosa in fondo ai menu (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 3/12 (DESIGN, "Menu contestuale"). Provate da Claude a schermo
il 4/12 sera: menu di un file (anche nello zip, che finisce con "Sposta nel Cestino" spento), di un
preferito, di un percorso di rete; glifo di un preferito e di un percorso di rete che non
rispondono (`prove\rete-prova.sh`, tolti subito dopo): "Ricollega…", separatore, "Togli dai
preferiti"/"Elimina percorso di rete", menu sotto la riga. Resta:
- [ ] (lavoro) su un'unità di rete "Disconnetti" da solo tra separatori, prima di Proprietà, e
      nel menu del glifo.

## Profili: prompt 013 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Un cambio di scala (finestra trascinata su un monitor con un'altra scala) con la tenuta
      attiva: tornando, schede e nome alla loro larghezza. Non provato: serve il secondo monitor.
- [ ] (Zyruel) La manina sopra i glifi: gli screenshot non mostrano il cursore.

## Zip al posto di Explorer (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Tasto destro su uno zip** in Esplora file: "Apri in [z]f" in grassetto, "Estrai tutto…"
      ancora lì.
- [ ] (Zyruel) **Zip cifrato** aperto in [z]f, doppio clic su un file: si apre ancora in Esplora file (il
      ripiego di `zipout.cpp`), senza tornare in [z]f.
- [ ] (Zyruel) **Disattivando:** gli zip tornano a Esplora file (`HKCU\Software\Classes\CompressedFolder\shell`
      senza valore predefinito, senza il verbo `z-f`); idem con `prove\ripristina-explorer.bat`.

## Zip come cartelle (0.26, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) uno zip cifrato o con un altro metodo (7-Zip, "Deflate64" o "LZMA"): avviso e Esplora file
  selezionato sulla voce (`explorer.exe /select,` con un percorso dentro lo zip: da verificare che
  Esplora file lo accetti);

## Incolla da uno zip (0.26, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) da uno zip con un nome che c'è già: la finestra dei conflitti di Explorer;
- [ ] (Zyruel) da un telefono (MTP) e da un allegato di Outlook, se capita;

## Niente duplicati (z-f-dev, novembre 2026)

Un posto solo per "unità lenta?" (`slowPath`), "solo online?" (`onlineOnly`) e il tipo di unità
(`driveKind`, con le parole di Windows: "Unità rimovibile", "Unità ottica", "Disco RAM").

- [ ] (Zyruel) **una chiavetta o un lettore DVD**: in Questo PC e nella barra laterale lo stesso nome,
      "Unità rimovibile" / "Unità ottica";
- [ ] (Zyruel) **un file OneDrive solo online**: tooltip, anteprima e miniatura dicono tutti "solo online".

## Primi commenti (0.20)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) **un'unità di rete vera**: deve avere il nome della condivisione, come in Explorer; un'unità non raggiungibile non deve bloccare niente;

## Vista a griglia con miniature (0.19)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) **Una cartella di foto vera del telefono** (HEIC, se hai il codec) e una **di rete**: le
      miniature arrivano senza bloccare niente; uscendo dalla cartella di rete le altre restano veloci.
- [ ] (Zyruel) **Scala 150%** (o un altro monitor): il riquadro e le miniature si rifanno alla misura nuova.
- [ ] (Zyruel) **Da decidere:** l'aspetto (riquadri, nome su due righe, cartelle e icone a metà del
      riquadro, cursore) e i thread delle miniature (metà dei core, da 2 a 8), che per un attimo
      occupano metà del processore.

## Annulla e ripeti (0.19)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Ctrl+trascinamento** (copia) e **Alt+trascinamento** (collegamento) → Ctrl+Z: la copia e il
      .lnk vanno nel Cestino. Claude non può tenere un tasto premuto mentre trascina.
- [ ] (Zyruel) **Con Explorer:** Taglia in Explorer e Incolla in [z]f (sposta, gli appunti si svuotano) →
      Ctrl+Z; trascinamento da Explorer a [z]f → Ctrl+Z.
- [ ] (Zyruel) **Tra due unità** (C: → D:, file grande): avanzamento di Explorer, poi Ctrl+Z lo riporta
      (anche qui con l'avanzamento); [z]f resta reattivo.
- [ ] (Zyruel) **Conferma dell'eliminazione:** se nelle proprietà del Cestino hai "Visualizza conferma
      eliminazione", Canc la chiede come Explorer; altrimenti no.
- [ ] (Zyruel) **Unità di rete o chiavetta senza Cestino:** Canc → la shell avvisa che l'eliminazione è
      definitiva; dopo, Ctrl+Z non la annulla (e annulla l'operazione prima, dicendo quale).
- [ ] (Zyruel) **Da decidere:** un annullamento che non riesce per un motivo definitivo (posto occupato,
      file sparito, modificato dopo) esce dalla cronologia, come in Explorer: il Ctrl+Z dopo annulla
      l'operazione precedente. Per un motivo che può passare (file in uso, Annulla, permessi)
      resta e si riprova. Ti va bene questa divisione? (È già scritta in `docs/z-f/DESIGN.md`, "annulla
      e ripeti": manca il sì di Zyruel.)

## Pannello di anteprima (z-f-dev)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Freccia tenuta premuta** davvero (la ripetizione della tastiera) in una cartella con molte
      foto grandi: la lista scorre come prima, l'anteprima non lampeggia.
- [ ] (lavoro) **File lenti:** su un'unità di rete l'interfaccia non si blocca; se tarda si vedono il nome e
      "caricamento…".
- [ ] (Zyruel) **Da decidere:** il nome nell'intestazione del pannello è in `C_TEXT` (è il contenuto, non
      un'etichetta come "Nome ↑"). Ti va bene? L'immagine è centrata anche in verticale: su uno
      schermo alto resta a metà pannello. E 360 px di larghezza predefinita su 2560 ti bastano?

## "Vai a" (z-f-dev)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Apertura:** Ctrl+P e Ctrl+G aprono il pannello sotto la riga del percorso, in dissolvenza
      come un menu; lo stesso tasto lo richiude.
- [ ] (Zyruel) **Aspetto:** misure, colori, larghezza (al massimo 600 px a scala 100%), nome lungo
      troncato con "…". Ti va bene il percorso troncato alla fine ("…") come dice DESIGN.md?
- [ ] (Zyruel) **Da decidere:** cambiando scheda dalla barra del titolo con il pannello aperto, il
      pannello resta aperto con le voci di prima. Va chiuso?

## Rettangolo di selezione e colonne (z-f-dev)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Aspetto:** il fondo `C_MARQUEE` (azzurro al 20% circa) e il contorno 1 px ti piacciono?
      Angoli squadrati come Windows: va bene?
- [ ] (Zyruel) **Scorrimento:** la velocità vicino al bordo e oltre ti sembra giusta? Parte già quando il
      mouse è sull'ultima riga visibile: se dà fastidio si riduce la fascia.
- [ ] (Zyruel) **Copia e collegamento verificati:** Claude non ha potuto tenere premuti Ctrl o Alt durante
      il trascinamento. Prova Ctrl+trascinamento verso un'altra cartella ("Copiato in …"), verso
      una cartella dove il file c'è già e scegli "Salta" (nessun avviso), e Alt+trascinamento
      ("Collegamento creato in …").
- [ ] (Zyruel) **Allegati e altre app** (elementi senza percorso): ora dopo il rilascio non compare
      l'avviso, perché l'esito non si può verificare. Va bene così?

## Pannelli e scorciatoie

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Pannello F12:** ora ha il fondo `C_MENU` (un po' più chiaro di prima), l'ombra e la
      dissolvenza d'ingresso, come menu e tooltip. Va bene così?

## Trascinamento

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **[z]f → Explorer** e **Explorer → [z]f**: sposta sulla stessa unità, copia su un'altra.
- [ ] (Zyruel) **[z]f → desktop** e **[z]f → browser** (per esempio un caricamento in una pagina web).
- [ ] (Zyruel) **Da un'app che non è la shell** (un allegato da un client di posta, un'immagine dal
      browser): deve copiare; se Windows non mostra la scritta accanto al cursore, la scrive [z]f
      in un piccolo pannello.
- [ ] (Zyruel) **Unità di rete o chiavetta:** il rilascio non deve bloccare l'interfaccia (la shell lavora
      su un thread); il log non deve mostrare "trascinamento lento".
- [ ] (Zyruel) **Molti file o file grandi:** compare l'avanzamento di Explorer; [z]f resta reattivo.
- [ ] (Zyruel) **Conflitto di nomi:** compare la finestra di Explorer per sostituire o saltare.
- [ ] (Zyruel) **Tasto destro, menu:** quando si apre, la voce predefinita è evidenziata, ma
      l'evidenziazione sparisce appena muovi il mouse. Ti va bene, o vuoi che resti?
