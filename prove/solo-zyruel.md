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
- [ ] (Zyruel) [da «Sei correzioni dalle prove dell'1/12»] F12 a 175%.
- [ ] (Zyruel) [da «Anteprima, Markdown e tastiera: prompt 008»] `md_blocchi.md`, col margine in fondo a un codice (o lo spazio sotto una tabella larga, col
      mouse sopra) proprio al bordo alto: il fondo del codice e la barra si vedono (n. 10, commit f0d6dfb). Non
      riuscita il 30/11: la rotellina scorre di una riga di testo alla volta e lì i blocchi sono
      allineati alle righe, quindi il margine (14 px a 175%) non cade mai al bordo; forse
      trascinando la barra di scorrimento o cambiando la dimensione del testo. Non riuscita
      nemmeno l'1/12: con la finestra ingrandita e l'anteprima a destra lo strumento non prende la
      barra di scorrimento al bordo dello schermo (tre tentativi, ogni volta parte una selezione
      del testo); da riprovare con la finestra non ingrandita;
- [ ] (Zyruel) [da «Correzioni della revisione prima della 1.0.0-beta.10»] l'atlante dei glifi a 175% con i Markdown grandi (punto 4 del commit 543661b: le misure del 29/11 e del
      4/12 sono a 100%; serve il monitor a 175%, F12 dice "icone 28 px");
- [ ] (Zyruel) [da «Tabelle del Markdown che scorrono di lato»] Zyruel: l'aspetto di barra e ombra a 175% (spessore, larghezza dell'ombra, dissolvenza);
- [ ] (Zyruel) [da «Markdown letto nell'anteprima»] la selezione da vicino, a 175% (gli screenshot di Claude sono ridotti): il fondo allineato al
      testo nei titoli, nel codice in linea e nelle righe di altezze diverse; l'a capo largo uno
      spazio sulle righe vuote e sulle linee (tre quadratini a sinistra con `***`, `- - -`, `___`)
      ti va bene?
- [ ] (Zyruel) [da «XML formattato nell'anteprima»] L'aspetto dei colori dell'XML a 175%, da vicino (gli screenshot di Claude sono ridotti).
- [ ] (Zyruel) [da «JSON formattato nell'anteprima»] L'aspetto del quadratino a 175%: dimensione, segno al centro, distanza dal testo.
- [ ] (Zyruel) [da «Voci di rete non raggiungibili nella barra laterale»] a 175%: glifo allineato con il cestino e le frecce dei titoli, leggibile;
- [ ] (Zyruel) [da «Piccole correzioni di da-sistemare»] l'atlante delle miniature con le due liste, a 175%. Il 2/12 sera Claude l'ha provato
      credendo di essere a 175%, ma il monitor era a 100%: tutte piene con l'anteprima larga metà
      finestra o in basso; con l'anteprima stretta al minimo quelle dell'anteprima restano vuote.
      Corretto il 4/12 con un atlante per l'anteprima (sezione "Indietro e Avanti con la voce,
      atlante dell'anteprima…"): da rifare a 175%, dove l'atlante dell'anteprima ha 64 posti da
      448 px (F12: 64 + 49 MB sulla GPU), anche con l'anteprima larga metà finestra in Icone grandi.
- [ ] (Zyruel) [da «Gruppi»] a 175%: intestazioni (freccia nella colonna delle icone, nome nella colonna dei nomi) in
      tutte le viste, `GROUP_GAP` tra i gruppi, Elenco con la riga delle intestazioni;
- [ ] (Zyruel) [da «Filtro per colonna»] a 175%: imbuto, fondo sotto il mouse e titolo con la freccia dell'ordinamento nelle colonne
      strette (il titolo finisce in "…" se non c'è posto), menu sotto l'intestazione;
- [ ] (Zyruel) [da «Colonne a scelta ed estensioni nascoste»] a 175%, tutte le colonne visibili: niente titoli tagliati con le larghezze predefinite;
- [ ] (Zyruel) [da «Banda in fondo all'anteprima»] a 175% (Zyruel).
- [ ] (Zyruel) [da «Anteprima a tutta altezza»] a 175% (Zyruel).
- [ ] (Zyruel) [da «⚙ al posto del menu ≡, ▯ nella riga del percorso»] **a 175%** (Zyruel): ⚙ e ▯ ben centrati, e la distanza fra ▯ e ← uguale a quella fra ☆ e ◨;
- [ ] (Zyruel) [da «Icona con le misure di 175% e 225%, in PNG»] **A 175%**, con `prove\dev.bat`: l'icona nella barra delle applicazioni, in Alt+Tab e nella
      barra del titolo è nitida, senza bordi sfumati né alone scuro intorno a "[z]" (prima Windows
      riduceva la 32 e la 64).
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

## Osservatore dopo la lettura, cartella spostata due volte (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12 notte (ARCHITETTURA, "Cambiamenti tra la lettura e
l'osservatore"). Provati da Claude il 2/12 a 100% con `ZF_LETTURA_LENTA` (lettura allungata di
4–6 s): una cartella creata tra la lettura e l'osservatore compare (prima no), senza cambiamenti
nessuna ricarica in più; `A` rinominata entrando in `A\sub` porta a `A2\sub` e Indietro ad `A2`;
due rinomine nella stessa apertura portano ad `A4\sub`; A → A0 → A a lista ferma resta su `A`;
`prove\osservatore-prova.cpp` passa su NTFS. Restano:
- [ ] (lavoro) su una condivisione vera: `build\osservatore-prova.exe \\server\condivisione\cartella`
      (una cartella dove si può scrivere): "." e handle danno la stessa data e la cambiano; poi in
      z-f-dev aprire qualche cartella di rete e guardare in F12 "cambiamenti prima
      dell'osservatore": deve restare assente senza cambiamenti (se cresce a ogni apertura, la data
      della rete non coincide e costa una rilettura per apertura);
- [ ] (lavoro) in una cartella di rete, una rinomina che cambia solo le maiuscole fatta da [z]f mentre la
      stessa cartella si riapre (clic sul suo preferito): il nome nuovo compare;
- [ ] (Zyruel) una chiavetta FAT32 e una exFAT (serve infilarla): `build\osservatore-prova.exe` su una cartella della
      chiavetta, anche copiata con `robocopy /DCOPY:T` (su FAT "." è una voce scritta su disco con
      le date della creazione, l'handle legge quella nella cartella sopra: potrebbero non
      coincidere mai); poi in z-f-dev, aprendo cartelle lì, F12 senza "cambiamenti prima
      dell'osservatore". Se non coincidono: `dirTime` a 0 su quei file system.

## Avvisi durante un'apertura, copia nell'anteprima, cestino dei profili, cartella spostata durante un'apertura (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Provato a schermo da Claude il 2/12 notte (z-f-dev con
`prove\dev.bat`, cartella di prova con file finti, clic mandati per PID; registro con le sole voci
normali): preferito-file diventato cartella, clic e subito clic su un preferito-cartella: la
scheda resta nell'altra cartella e, arrivata quella, la barra dice "Il preferito diventa.txt ora è
una cartella: si apre con un altro clic"; doppio clic sul cestino dell'ultimo profilo col secondo
rilascio su "Crea profilo…": la casella del nome non si apre, e un clic normale su "Crea profilo…"
la apre ancora; due file da 3 GB copiati e incollati nell'anteprima di `lavoro` col filtro "txt"
dell'anteprima: "Copie create, la prima è grosso-1 (2).dat, nascosta dal filtro", senza "2
elementi copiati in lavoro"; cartella aperta `foto` rinominata da Bash in `foto-nuova` mentre si
apre un preferito di rete che non risponde (`\\192.0.2.1\prova`): durante l'attesa lista e titolo
restano su `foto`, all'errore "caricamento…" sparisce, la lista segue `foto-nuova` e il preferito
prende il glifo rosso; la stessa rinomina 6 ms dopo il clic su un preferito di `C:\Windows\WinSxS`
(che si apre): si arriva in WinSxS senza avvisi, e Indietro porta a `foto-nuova`. Dopo il
controllo (stessa sera): rinomina durante l'attesa, poi un'altra scheda e di nuovo questa: all'errore
la lista segue `foto-nuova` (la scheda in background, ferma su `foto` senza osservatore, sale a
`corr` con "La cartella è stata eliminata o spostata", come prima). Restano:

- [ ] (Zyruel) Ctrl+trascina di un file dell'anteprima col filtro dell'anteprima che nasconde la
      copia: "Copia creata: … (2)…, nascosta dal filtro" (lo strumento non tiene Ctrl durante un
      trascinamento). (Claude, 4/12 notte: un file trascinato da un'altra finestra e rilasciato
      sullo spazio vuoto dell'anteprima di `lavoro` arriva lì, selezionato, senza "Spostato in …".)

## Cartella che non si apre, "Ricollega…" durante l'apertura, tag XML lunghi (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) Clic su un preferito di rete che resta appeso, poi "Ricollega…" sulla sua unità o sul suo
      percorso di rete che riesce prima della fine: la cartella si apre (non solo "ricollegata").
      Se intanto il caricamento è fallito e si è rimasti nella cartella di prima: si apre lo
      stesso. Se è riuscito, o si è cliccata un'altra cartella: solo l'avviso, come prima (e la
      cartella non entra due volte in Indietro). (Serve una condivisione che torna: `192.0.2.1`
      non risponde mai.)

## Rettangolo e cartella cambiata, una lettura sola dopo le operazioni (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Rettangolo: in una cartella di prova (`prove/cartella.sh`), tasto premuto sullo spazio vuoto
      senza muovere, Alt+↑ due volte, poi si trascina: nessun rettangolo e la selezione della
      cartella arrivata non cambia. (Per Zyruel: lo strumento dello schermo non manda tasti col
      tasto del mouse premuto.)
- [ ] (Zyruel) Destinazione di un collegamento: premuto sulla destinazione, Alt+↑ due volte, rilascio:
      non si apre niente. (Per Zyruel: tasti col tasto del mouse premuto.)
- [ ] (lavoro) Le stesse operazioni su una cartella di rete vera: il cursore va sulla voce come
      prima. (Claude, 2/12 e 3/12, nell'anteprima di una cartella su `\\localhost\C$`: Nuova
      cartella apre la rinomina, il cursore va sulla copia "nome (2)" e sul file rinominato;
      l'eliminazione lì è definitiva, quindi Annulla non c'entra. Nell'anteprima locale, 3/12,
      passate tutte e quattro, Annulla compreso.)

## Percorsi di rete verso una cartella, "Ricollega…" e preferiti-file (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato (sessione senza schermo):

- [ ] (lavoro) Con una condivisione vera spenta (o un'unità di rete spenta) e un preferito-file lì
  dentro: clic sul preferito, poi "Ricollega…" riuscito sull'unità (o sul percorso di rete) mentre il
  clic aspetta, server riacceso: il file si apre una volta sola, con la sua app, senza glifo (e la
  scheda va nell'unità o nel percorso di rete, se intanto non ci si è spostati: è l'esito di
  "Ricollega…" su una cartella); quando il primo clic finisce non torna il glifo rosso né un avviso
  d'errore. (Serve una condivisione vera che si spegne e si riaccende. Sezioni di origine:
  "Percorsi di rete verso una cartella", "Preferiti-file, avvisi e anello: prompt 018",
  "Correzioni prima della 1.0.0-beta.11", "File tra i preferiti: prompt 012".)
- [ ] (lavoro) Come sopra con un preferito-file scritto con la lettera (`G:\doc.txt`) e "Ricollega…" su un
      percorso di rete verso la stessa condivisione di G:: il file si apre una volta.
- [ ] (lavoro) Stessa condivisione: "Ricollega…" sul preferito-file, e un clic sul preferito mentre
      ricollega che apre il file prima che "Ricollega…" finisca: il file si apre una volta sola.

## Issue #13 e #14: unità in Questo PC, caselle col mouse (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Ricerca delle opzioni, rinomina in Elenco, Icone e nell'anteprima di una cartella: sopra la
      casella il cursore per scrivere. (La forma del cursore non si vede negli screenshot, a
      Zyruel. Claude, 2/12 e 3/12: in Dettagli, Elenco, Icone, nell'anteprima di una cartella e
      nella ricerca delle opzioni il clic tra le lettere, Maiusc+clic, il trascinamento anche fuori
      dalla casella e il doppio clic sulla parola, e dopo il clic si scrive ancora.)
- [ ] (lavoro) Questo PC senza unità di rete né percorsi di rete: niente colonna Destinazione. (Sul PC di
      Zyruel c'è sempre un percorso di rete vero. Claude, 2/12: nascosta dal menu delle
      colonne non compare neanche con le unità di rete.)
- [ ] (lavoro) Questo PC con un nome di unità lungo e la colonna Nome stretta (o Elenco): " (G:)" resta
      dopo "…", come nella barra laterale. (Claude, 3/12: sul PC di casa i nomi, "Disco locale
      (C:)" il più lungo, entrano nella larghezza minima di Nome, 160 px, e in Elenco: serve
      un'unità di rete col nome lungo, al lavoro.)
- [ ] (Zyruel) Trascinando una selezione in una casella, Alt+Tab: la selezione resta com'è e, tornati, il
      mouse non seleziona più senza tasto premuto. (Per Zyruel: tasti col tasto del mouse premuto.)

## Sei correzioni dalle prove dell'1/12 (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Shift tenuto premuto (non solo premuto e lasciato) col menu aperto: a Zyruel, lo strumento
      non ripete i tasti.
- [ ] (Zyruel) Rettangolo e ricarica con Ctrl e con Shift, Esc durante il rettangolo, Esc col tasto ancora
      premuto: a Zyruel (lo strumento non preme tasti col mouse giù).

## Profili: prompt 013 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Un cambio di scala (finestra trascinata su un monitor con un'altra scala) con la tenuta
      attiva: tornando, schede e nome alla loro larghezza. Non provato: serve il secondo monitor.
- [ ] (Zyruel) La manina sopra i glifi: gli screenshot non mostrano il cursore.

## File tra i preferiti: prompt 012 (z-f-dev, novembre 2026)

Cartella di prova: testi, uno zip, un .exe (copia di una build vecchia), un .lnk, un file e una
cartella nascosti e un .bat che scrive una riga in un file a ogni apertura (per contarle).

- [ ] (Zyruel) La freccia del .lnk tra i preferiti: lo zoom dello schermo non ingrandisce abbastanza.
- [ ] (Zyruel) Le icone dei preferiti-file dal primo frame (senza vedere prima quella del tipo): troppo
      veloce per uno screenshot.
- [ ] (Zyruel) La pagina dell'aggiornamento e Proprietà di Questo PC (ora da `shellOpenStart`): non
      provate, avrebbero aperto pagine nel browser e nelle Impostazioni di Zyruel.
- [ ] (Zyruel) Clic su un preferito-file col glifo rosso, due clic mentre aspetta e la rete che
      torna: si apre una volta sola (serve una condivisione che si riaccende). (Claude, 4/12 notte,
      `\\192.0.2.1\prova\doc.txt`: l'anello nella colonna del glifo per tutta l'attesa, circa 35 s,
      col cestino alla sua sinistra col mouse sopra, poi torna il glifo rosso; il secondo clic
      durante l'attesa non cambia niente; con `animazioni=0` l'anello c'è durante l'attesa e
      sparisce all'esito.)

## Backspace e copia nella stessa cartella: prompt 011 (z-f-dev, novembre 2026)

Cartella di prova con file finti (`relazione.docx`, `note (5).txt`, `.gitignore`, `cartella`).

Da provare (lo strumento dello schermo non tiene Ctrl durante un trascinamento):
- [ ] (Zyruel) Trascinamento con Ctrl di un file nella sua stessa cartella (e col tasto destro, "Copia
      qui"): "nome (2)" come con Incolla.
- [ ] (lavoro) Su una condivisione di rete: copia nella stessa cartella e Ctrl+Z; con molti file, il tempo
      di F12 "nomi liberi" (una lettura della cartella prima della finestra di avanzamento).
- [ ] (Zyruel) La stessa cartella aperta da un'unità mappata e copiata da Esplora file col percorso UNC (o
      il contrario): i due percorsi non si riconoscono uguali e torna la finestra di Windows
      "origine e destinazione coincidono" (non corretto: proposta di Claude dopo il controllo del
      30/11, da decidere con Zyruel se succede davvero).

## Misure del tema, di "Ricollega…" e della copia: prompt 010 (z-f-dev, novembre 2026)

Le righe nuove di F12 ("tema prima della finestra", "tema: ultima applicazione", "Ricollega (dal
clic, thread)", "anteprima: copia del testo") e le misure sono in `docs/z-f/ARCHITETTURA.md`. Il tema
all'avvio si prova con `prove\tema-avvio.cpp`.

Da provare:
- [ ] (Zyruel) Il tema all'avvio con gli effetti di animazione di Windows spenti (Impostazioni ›
      Accessibilità › Effetti visivi): `tema=chiaro` in `%APPDATA%\z-f-dev\impostazioni.txt` e
      Windows in scuro (o il contrario), `build\tema-avvio.exe`. La finestra compare scura per 1–2
      frame prima del chiaro? Se sì, la correzione è in `docs/z-f/idee.md`.
- [ ] (Zyruel) Un cambio vero del tema di Windows (Personalizzazione › Colori) con "Come Windows" e F12
      aperto: [z]f segue senza riavvio, "tema: ultima applicazione" (cambiato) intorno a 0,1 ms,
      come dalle opzioni, e nel registro nessun "messaggio lento"; con Scuro o Chiaro scelti a
      mano non cambia. (Provata il 30/11 solo con la notifica mandata alla finestra di prova.)
- [ ] (lavoro) "Ricollega…" riuscito su una condivisione vera che torna raggiungibile: F12 "Ricollega (dal
      clic, thread)" con codice 0, e quanto costa l'esito sul thread UI (`sideLoad`, `navigate`).

## Anteprima, Markdown e tastiera: prompt 008 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) l'hover (n. 16, commit f0d6dfb) in dissolvenza (entrando e uscendo da un quadratino: troppo breve per uno
      screenshot), e nella barra laterale col mouse fermo sul glifo di una voce non raggiungibile
      (o sul cestino di un preferito) mentre la barra scorre: con pochi preferiti non scorre;
- [ ] (Zyruel) Alt+trascina (crea un collegamento) dopo la correzione di Alt: non provato, lo strumento non
      tiene un tasto durante un trascinamento; il cambio tocca solo il rilascio di Alt da solo
      (deduzione).

## Correzioni della revisione prima della 1.0.0-beta.10 (z-f-dev, novembre 2026)

I «punto N» sono i punti 1-9 del commit 543661b (/code-review e /controllo del ramo); file di prova da `formattata-prova.py`.

Da provare:
- [ ] (lavoro) una cartella di rete aperta e la rete che cade (server spento, cavo staccato): la lista
      resta, niente "La cartella è stata eliminata o spostata", la voce di rete prende il glifo;
      con la rete tornata F5 rilegge e il glifo sparisce (punto 7);
- [ ] (lavoro) una condivisione tolta dal server: Windows dà 67 o un altro codice? (staccato dalla voce
      sopra l'1/12: serve un server con una condivisione da togliere);
- [ ] (lavoro) "Anteprima formattata" cambiata mentre un file lento si carica (da una condivisione o da un
      disco lento): arriva col formato nuovo (punto 6);
- [ ] (lavoro) doppio clic sul glifo di un'unità di rete in fondo alla finestra: l'unità resta collegata
      (punto 2, provato solo con un preferito);

## Tabelle del Markdown che scorrono di lato (z-f-dev, novembre 2026)

File di prova: `md_tabelle.md` e `md_tabelle_larghe_252k.md` di `formattata-prova.py` (prompt 007);
Maiusc+rotellina con `prove\rotella.py <pid> 1 maiusc x y`. Misure in `ARCHITETTURA.md`.

Da provare:
- [ ] (Zyruel) un touchpad: lo scorrimento di lato con due dita (frazioni di scatto) e il ritorno della
      rotellina verticale;

## Tabelle nel Markdown letto (z-f-dev, novembre 2026)

File di prova: `md_tabelle.md` e `md_tabelle_252k.md` di `formattata-prova.py`. Misure in
`ARCHITETTURA.md`.

Da provare:
- [ ] (Zyruel) Zyruel: l'aspetto (bordi, righe alterne, margini delle celle) e i dettagli presi da GitHub
      che DESIGN.md segna "da confermare" (intestazione centrata, testo a metà della riga, copia
      con le tabulazioni);
- [ ] (Zyruel) una tabella copiata e incollata in LibreOffice Calc: ogni cella nella sua;

## Correzioni di da-sistemare prima della 1.0.0-beta.10 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) tenendo premuti Maiusc+F10 il menu si apre una volta sola, non a ogni ripetizione del tasto.
      L'1/12 non provabile con lo strumento dello schermo: `hold_key` tiene il tasto ma Windows
      non manda le ripetizioni per i tasti simulati (X tenuta 2 s nel filtro scrive una X sola);
      il menu si è aperto una volta e il primo Esc l'ha chiuso, ma senza ripetizioni non dice
      niente. Serve la tastiera vera (Zyruel);

## Markdown letto nell'anteprima (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) tema chiaro: il fondo del codice ora è `#EEEEEE` (prima `#F5F5F5`, che non si vedeva): si
      vede bene, senza pesare?
- [ ] (Zyruel) incollare il testo copiato in un programma vero (Blocco note, Word): gli a capo CR LF.

## JSON formattato nell'anteprima (z-f-dev, novembre 2026)

Prompt 002. Misure in `docs/z-f/ARCHITETTURA.md`, "Testo formattato".

- [ ] (Zyruel) La manina sul quadratino.

## Selezionare e copiare il testo nell'anteprima (z-f-dev, novembre 2026)

Prompt 001.

- [ ] (Zyruel) Il colore della selezione, con e senza la tastiera nell'anteprima, nei due temi (chiaro non
  guardato): si distingue dal testo e dal fondo?

## Voci di rete non raggiungibili nella barra laterale (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) una chiavetta tolta con un preferito sopra: il glifo compare appena Windows toglie la
      lettera, e sparisce rimettendola;
- [ ] (lavoro) "Vai a" o la barra del percorso verso una cartella su un server vero spento, con la barra
      laterale nascosta: l'avviso c'è (con un indirizzo che non risponde "Percorso di rete non
      trovato … (codice 53)"; con un server spento il codice può essere un altro).
- [ ] (lavoro) "Ricollega…" su un'unità di rete con la lettera e il server riacceso: la lettera torna (se
      Windows rifiuta la lettera, la sola condivisione: la lettera poi funziona?);
- [ ] (lavoro) "Disconnetti" dal glifo di un'unità di rete scollegata: la lettera sparisce.
- [ ] (lavoro) "Disconnetti" spenta durante un'altra operazione di rete, su un'unità di rete vera;
- [ ] (lavoro) un server che torna mentre la barra rilegge le voci lente: aperta una cartella lì, il glifo
      non torna a fine giro;
- [ ] (lavoro) aperta una cartella su una condivisione, il glifo sparisce anche dai preferiti sulla stessa
      condivisione (G:\foto aprendo G:);
- [ ] (Zyruel) un preferito su un'unità ottica o un lettore di schede vuoto: nessuna finestra "Nessun
      disco" (sul PC di prova non ce ne sono);

## Tema chiaro, scuro e come Windows (z-f-dev, novembre 2026)

Il prompt 010 (36057fa) ha provato a schermo, a 175%, il tema dalle opzioni nei tre passaggi e
l'avvio con `tema=chiaro` e Windows in scuro (nessun lampo); il cambio vero in Windows è nella
sezione del prompt 010. Da provare a 100% e a 175%:

- [ ] (Zyruel) **Avvio** con Windows in chiaro e in scuro, `tema` assente (Come Windows): il fondo che
      compare prima del primo frame è già del tema giusto; nessun lampo dell'altro tema.
- [ ] (Zyruel) **Cornice**: bordo e ombra della finestra di Windows nel tema; pulsanti
      riduci/ingrandisci/chiudi.
- [ ] (Zyruel) **Menu completo di Windows** (Shift+tasto destro o l'opzione) chiaro nel tema chiaro, scuro
      nello scuro, anche dopo un cambio di tema a finestra aperta.
- [ ] (Zyruel) **Leggibilità nel chiaro**: testo ClearType scuro su chiaro (il glifo è fuso in modo lineare:
      può sembrare più sottile che nelle app di Windows), testo secondario (`C_DIM`) sulle voci
      selezionate, file nascosti (`C_FAINT`), hover su lista, barra laterale, schede, barre e menu
      (nero trasparente), selezione, rettangolo di selezione, barra d'uso delle unità, accento.

## Correzioni della revisione prima della 1.0.0-beta.9 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) colonna nascosta dalla scheda attiva mentre un'altra scheda è ordinata per lei: tornando
      su quella non si vede per un istante l'ordine di prima (provato a schermo, ma negli
      screenshot il lampo non si vede);
- [ ] (Zyruel) trascinamento da Esplora file (non da [z]f) fermo su una cartella della lista, con il filtro
      o i gruppi per Dimensione mentre si contano le cartelle: quando un totale cambia la vista,
      bordo e "Sposta in…" seguono la cartella che ora sta sotto il mouse, non l'indice di prima;
- [ ] (Zyruel) lo stesso fermo su una scheda finché si apre: la destinazione resta la scheda, e spostando
      poi il mouse sulla lista si prendono le voci della scheda nuova;
- [ ] (Zyruel) "Sposta nel Cestino" dal menu (tasto destro) con Shift premuto su una voce di Questo PC o
      prima che OLE sia pronto (subito dopo l'avvio): resta Cestino (o il messaggio della shell
      per il Cestino), non l'eliminazione definitiva. Shift+Canc resta definitivo.
- [ ] (Zyruel) z-f.exe e z-f-dev aperte insieme, l'ultima usata z-f.exe: un dialogo Apri (Blocco note,
      Ctrl+O) va nella cartella di z-f.exe e salta una volta sola; poi si usa z-f-dev e si torna
      al dialogo: va nella cartella di z-f-dev, e z-f.exe non salta;
- [ ] (Zyruel) in z-f-dev, clic su "[z]f al posto di Explorer": solo l'avviso, l'interruttore non si
      muove e le cartelle continuano ad aprirsi come prima (da fare solo da Zyruel);
- [ ] (lavoro) un vero collegamento di rete a sola IDList, se ce n'è uno vecchio (fatto da Windows XP o 7,
      o copiato da un altro PC) con la condivisione spenta: colonna Destinazione e tooltip
      mostrano `\\server\condivisione\…`.

## Piccole correzioni di da-sistemare (z-f-dev, novembre 2026)

Cartella di prova: `python -I prove\colonne-prova.py <cartella>` (dal 27/11 i file grandi sono
sparsi davvero: prima `f.truncate()` li scriveva interi, 31 GB). Le fasi dello scorrimento morbido
si leggono con catture dei pixel veri (`prove\rotella-cattura.ps1`). Le voci:
- [ ] (Zyruel) trascinando la barra di scorrimento della lista (e dell'anteprima), Alt+Tab: tornando, la
      lista non segue il mouse senza tasto. Claude, 1/12: non fatta, lo strumento dello schermo non
      manda tasti col tasto del mouse premuto (neanche in una chiamata a parte). Resta a Zyruel;

Seconda parte (28/11), provata da Claude solo a 100%. Da provare:

## Punti minori del controllo della 1.0.0-beta.7 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) tasto Aggiorna della tastiera (o il gesto del browser) con la tastiera nell'anteprima: si
  rilegge l'anteprima, non la lista;

## Correzioni del controllo prima della 1.0.0-beta.7 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) **cartella di rete nell'anteprima:** Ctrl+Z di uno spostamento da lì la rilegge e mette il
  cursore sul file tornato; Alt+trascina un file sull'anteprima (collegamento) e Shift+Canc con la
  tastiera nell'anteprima la rileggono;
- [ ] (Zyruel) **miniature della lista** in Icone piccole al 20% con l'anteprima in Icone grandi: scorrendo
  con ↓ tra cartelle e file, le miniature della lista non lampeggiano.

## Correzioni del controllo prima della 1.0.0-beta.6 (z-f-dev, novembre 2026)

Dal `/controllo cambiati`: doppio clic su ⚙ e sulla versione, Ctrl+rotellina con le opzioni
aperte, menu di sistema sullo spazio vuoto della barra del titolo. Resta:
- [ ] (Zyruel) doppio clic sulla versione in fondo alle opzioni: una sola scheda del browser (non provato
      per non aprire pagine nel browser di Zyruel);

## File solo online appena scaricati: icona e miniatura (z-f-dev, novembre 2026)

Un file solo online ha ora l'icona del tipo (`iconSource`), così quando si scarica la chiave
cambia e l'icona vera arriva da sola; le miniature si rifanno anche quando cambiano solo gli
attributi (`thEntry`). Senza OneDrive si prova con `prove\online-prova.cpp attendi`. Resta a
Zyruel (serve OneDrive vero):
- [ ] (Zyruel) In una cartella di OneDrive, un .exe o un .lnk "solo online": icona generica; aperto (si
      scarica), in [z]f l'icona diventa quella vera senza riavviare. Lo stesso per una foto in
      griglia: dopo averla aperta compare la miniatura.

## Icona con le misure di 175% e 225%, in PNG (z-f-dev, novembre 2026)

Le misure si guardano con `prove\icona-misure.cpp`. Provata solo a 100%: a 175% dal vero non l'ha
vista nessuno.

- [ ] (Zyruel) **Esplora file** sulla cartella `build\`, in Icone grandi e in Dettagli: l'icona di
      `z-f-dev.exe` è nitida (Windows può tenere in cache quella di prima: se sembra vecchia,
      basta una copia dell'exe con un altro nome).

## Zip al posto di Explorer (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Tasto destro su uno zip** in Esplora file: "Apri in [z]f" in grassetto, "Estrai tutto…"
      ancora lì.
- [ ] (Zyruel) **Zip cifrato** aperto in [z]f, doppio clic su un file: si apre ancora in Esplora file (il
      ripiego di `zipout.cpp`), senza tornare in [z]f.
- [ ] (Zyruel) **Disattivando:** gli zip tornano a Esplora file (`HKCU\Software\Classes\CompressedFolder\shell`
      senza valore predefinito, senza il verbo `z-f`); idem con `prove\ripristina-explorer.bat`.

## Gesti del touchpad e tasti Indietro/Avanti (z-f-dev, novembre 2026)

I tasti Indietro/Avanti simulati con `PostMessage`/`SendMessage` non bastano: Windows li trasforma
in `WM_APPCOMMAND` solo se arrivano da input vero.

- [ ] (Zyruel) Gesti sopra le opzioni e "Vai a": non succede niente; con un menu aperto il menu si chiude.
- [ ] (Zyruel) **Tasti laterali del mouse:** navigano una volta sola per clic (prima della modifica il
      rilascio non arrivava mai a Windows; ora lo ferma `WM_XBUTTONUP`). Sopra la barra del titolo
      ora navigano anche lì.
- [ ] (Zyruel) **Tastiera con i tasti del browser** (Indietro, Avanti, Aggiorna), se c'è: navigano e
      ricaricano. Volume e tasti della musica funzionano come prima.

## Destinazione dei collegamenti su un'unità di rete (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) Clic sulla destinazione di uno di questi: si apre la sua cartella sull'unità di rete con il
      programma selezionato, senza "Percorso non trovato".

## Una finestra per ogni cartella aperta da fuori (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Con [z]f al posto di Explorer e l'opzione accesa: doppio clic su una cartella del desktop,
  Win+E, "Apri percorso file" da un altro programma. Ognuno apre una finestra nuova, in primo
  piano, con la cartella (e il file selezionato).
- [ ] (Zyruel) Memoria a confronto, a PC libero: Esplora file aperto come lo apre una persona (Win+E, 10
  volte) e la crescita del processo explorer.exe della shell, contro 10 schede e 10 finestre di
  z-f-dev (`prove\memoria.ps1`). Avviato dall'app di Claude, explorer.exe apre ogni finestra in
  un processo suo anche con `SeparateProcess=0`: quella misura non vale per l'uso normale.

## Correzioni del controllo prima della 1.0.0-beta.4 (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) DVD nell'unità ottica, poi tolto (o un'unità di rete verso un server che si spegne): dopo il
      giro delle voci lente la barra laterale non mostra più spazio libero e barra d'uso, e il
      tooltip non ha più Capacità, Usato, Libero, come un'unità vuota;
- [ ] (lavoro) Proprietà (Alt+Invio) della cartella aperta su un NAS spento: dopo l'attesa della rete,
      l'avviso "Impossibile aprire le Proprietà di …: percorso di rete non trovato (codice 53)" o
      simile, invece di niente;
- [ ] (lavoro) dialogo Apri o Salva con [z]f in una cartella su una condivisione che non risponde, poi
      ritorno con una cartella locale: il dialogo entra subito in quella locale, senza aspettare
      la rete;

## Zip: zip nello zip e trascinamento misurato (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) trascinare da uno zip su un'altra app (il desktop, una cartella di Explorer): la copia
      arriva come prima;

## Proprietà e "Apri con…" sul thread del menu della shell (z-f-dev, novembre 2026)

Correzione del controllo del codice (`shell.cpp`, `menu.cpp`): le Proprietà di una voce sola,
della cartella aperta e delle voci della barra laterale erano `SHObjectProperties` sul thread
dell'interfaccia, che analizza il percorso prima di aprire la finestra (su una condivisione che
non risponde: il timeout di rete, senza traccia nel registro); "Apri con…" era
`SHOpenWithDialog`, modale sul thread dell'interfaccia. Ora passano dal thread del menu della
shell come Shift+Canc e le Proprietà di più voci: i verbi "properties" e "openas" (`shellVerb`, e
`shellVerbPath` per un percorso intero), con la misura in F12 ("comando della shell") e nel
registro oltre 50 ms.

Da provare a mano:
- [ ] (lavoro) **condivisione che non risponde** (server spento o rete staccata): Alt+Invio su una sua
      cartella e Proprietà del percorso di rete o dell'unità di rete nella barra laterale; la lista
      deve rispondere durante l'attesa, poi una riga "comando della shell lento" (se Windows non
      trova il percorso non compare niente, come prima);
- [ ] (lavoro) Proprietà di un'unità ottica senza disco e di un'unità di rete con lettera.

## Appunti: Copia percorso e Copia/Taglia nelle caselle su un thread (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Desktop remoto** (rdpclip) o un gestore degli appunti (Ditto, la cronologia di Win+V):
      Copia percorso e Ctrl+C nella barra del percorso arrivano negli appunti, e nel PC remoto;

## Barra laterale: prima le unità locali, poi rete e ottiche (z-f-dev, novembre 2026)

Correzione del controllo del codice (`sidebar.cpp`): le unità si leggevano tutte nell'ordine
delle lettere, rete e ottiche comprese, e si consegnavano insieme ai nomi dei preferiti. Un'unità
di rete verso un server spento tratteneva etichetta e spazio delle altre unità e il nome di un
preferito appena aggiunto, a ogni ritorno sulla finestra. Ora il thread della barra legge solo le
voci locali (unità fisse, rimovibili, RAM e i preferiti su di esse); unità di rete e ottiche,
percorsi di rete e preferiti su di loro li legge dopo un altro thread, una voce alla volta,
consegnata appena pronta. Intanto si vedono col nome generico ("Unità di rete (G:)") o con quello
della lettura precedente. Un'unità ottica si rilegge solo all'avvio e quando Windows segnala un
disco inserito o tolto, non a ogni ritorno sulla finestra (il DVD si avviava ogni volta).

Senza un server spento si prova con una lettera connessa a `\\localhost\C$` e un ritardo di 8 s su
ogni unità di rete, aggiunto solo in una build di prova.

Da provare a mano:
- [ ] (lavoro) **unità di rete vera con il server spento** (o il NAS spento con una lettera connessa): le
      altre unità hanno subito nome e spazio, la chiavetta inserita intanto compare con la sua
      etichetta senza aspettare; l'unità di rete resta "Unità di rete (G:)" (o col nome di prima)
      finché il server risponde o rinuncia;
- [ ] (Zyruel) **DVD inserito:** compare con la sua etichetta all'inserimento; tornando su [z]f più volte il
      lettore non si riavvia (Claude non ha potuto mandare `WM_DEVICECHANGE` alla finestra di
      prova, e qui non c'è un lettore ottico);
- [ ] (lavoro) **preferito su una condivisione** aggiunto con Ctrl+D: compare subito col nome della
      cartella; il nome di Windows arriva dopo, senza ritardare quello dei preferiti locali;

## Dialoghi Apri/Salva: un salto alla volta (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **ritorno rapido** con un dialogo Salva vero (Blocco note, Salva con nome): passa a [z]f,
      cambia cartella, torna al dialogo, subito di nuovo a [z]f su un'altra cartella e di nuovo al
      dialogo. Il dialogo finisce nell'ultima cartella, il nome proposto resta, niente viene
      salvato;
- [ ] (lavoro) **dialogo lento**: lo stesso con una cartella di rete (o un NAS lento) come prima cartella:
      il dialogo finisce comunque nell'ultima e non salva niente;

## File di [z]f mai sovrascritti prima della lettura (z-f-dev, novembre 2026)

Correzione del controllo del codice (`settings.cpp`, `settingsSave`): con il disco lento il
thread veloce della barra laterale può non aver ancora letto `impostazioni.txt` quando l'utente
cambia qualcosa (l'attesa all'avvio è al massimo 100 ms), e il salvataggio riscriveva il file con
i valori predefiniti. Lo stesso per `preferiti.txt` (Ctrl+D, trascinamento), `viste.txt` (griglia)
e `annulla.txt` (opzione accesa nei primi istanti). Ora nessuno si scrive prima della lettura;
dopo, il cambiamento si unisce a quello che c'era.

Senza un disco lento si prova con una build che ritarda di 4 s la lettura del thread veloce, con
`APPDATA` in una cartella di prova.

Da provare a mano:
- [ ] (Zyruel) `annulla.txt`: con "Annullamento anche dopo il riavvio" accesa nel file, accenderla di nuovo nelle
      opzioni nei primi istanti di un avvio lento non deve cancellare la cronologia (non provato:
      serve un disco lento vero o la build di prova).
- [ ] (Zyruel) Su un avvio a freddo vero (PC appena acceso, antivirus), Ctrl+rotellina appena compare la
      finestra: al riavvio le altre impostazioni sono ancora quelle di prima.

## File solo online: tooltip e anteprima (z-f-dev, novembre 2026)

Correzione del controllo del codice (`tooltip.cpp`, `readInfo`): la risoluzione di un'immagine
si leggeva aprendo il file anche quando è solo online, e così OneDrive lo scaricava. Ora, come già
per i .lnk, il contenuto si legge solo se il file è sul disco (`onlineOnly`).

Sul PC OneDrive non è configurato: la prova la fa `prove\online-prova.cpp`, che crea una radice
di sincronizzazione finta con l'API Cloud Files di Windows (la stessa di OneDrive) e conta ogni
scaricamento con il processo che lo chiede. I segnaposto hanno gli attributi dei file solo online
di OneDrive (`0x00401620`: offline, recall on data access, sparse, reparse point).

Restano a Zyruel (serve OneDrive vero, con un account):
- [ ] (Zyruel) In una cartella di OneDrive con foto "solo online" (icona della nuvola in Esplora file):
      cursore sulle foto con Alt+P aperto e tooltip fermo su una foto. Le foto restano con la
      nuvola (non diventano "disponibili su questo dispositivo") e l'anteprima mostra "Solo
      online: si legge solo aprendolo".
- [ ] (Zyruel) Lì stesso, un .exe o un .lnk solo online: icona generica, nessuno scaricamento (la radice
      finta non è registrata presso la shell come quella di OneDrive: da confermare che la shell
      si comporti uguale).

## Miniature: zip, percorsi e unità di rete (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) **NAS spento o condivisione irraggiungibile**, con un percorso di rete in Questo PC
      ("Aggiungi un percorso di rete"): Questo PC in griglia mostra subito l'icona di cartella
      per il percorso di rete; aprendo subito dopo una cartella di foto locale, le miniature
      arrivano senza aspettare. Le cartelle della griglia non prendono l'icona della condivisione.

## Aggiornamento automatico e riapertura delle schede (1.0.0-beta.3, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **Spegnimento:** con l'opzione accesa e [z]f aperto, riavvia Windows: le schede tornano.

## Percorsi di rete sotto Questo PC (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) **Con la condivisione veloce** (in rete locale): spazio e menu di Windows arrivano
      subito.
- [ ] (lavoro) **NAS spento:** la voce resta (senza spazio), [z]f non si blocca, aprirla dà l'errore
      solito.
- [ ] (lavoro) **Condivisione del NAS:** se lo aggiungi come percorso di rete, compare anche lui.

## Barra laterale a tutta altezza, filtro nella barra di stato, barra dei tempi (0.28, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) Esc mentre si trascina un bordo (della barra laterale, dell'anteprima, di una colonna,
  anche Destinazione e Nome, o tra due riquadri): torna alla larghezza o alla misura di prima; sopra
  i bordi il cursore ↔ (negli screenshot non si vede); un clic sul bordo di una colonna non ordina
  (lo strumento dello schermo non manda tasti col mouse premuto: a Zyruel);
- [ ] (Zyruel) Esc durante il trascinamento di un preferito: resta dov'era (lo strumento dello schermo non
      manda tasti col mouse premuto);

## Colonna Destinazione dei collegamenti (0.27, novembre 2026)

Chiesto da Zyruel: accanto ai collegamenti (.lnk) la loro destinazione, in
grigio, e un clic porta lì ("Apri percorso file"). Scelta con Zyruel: una colonna "Destinazione",
solo nelle cartelle con collegamenti (`lnk.cpp` lettore, `links.cpp` colonna e thread; README,
"collegamenti"; DESIGN, sezione 7).

Strumento senza interfaccia: `prove\collegamenti-prova.cpp` (confronta con IShellLink di Windows).
Provata da Zyruel in z-f-dev sulla cartella di prova (si crea come sotto). Dalle colonne a scelta
Destinazione è spenta finché non la si accende dal menu dell'intestazione:
- [ ] (lavoro) su un altro PC, in una cartella con molti collegamenti a percorsi di rete e a un'unità di
  rete: le destinazioni uguali a quelle delle proprietà di Windows;
- [ ] (Zyruel) mouse sopra la destinazione: la manina (negli screenshot non si vede);
- [ ] (lavoro) clic su una destinazione `C:\` e su una `\\server\…`: va nella cartella che la contiene;
- [ ] (Zyruel) un collegamento creato o cambiato da fuori a cartella aperta: nessun lampeggio (negli
  screenshot non si vede);

Per creare la cartella di prova (PowerShell):
`$sh = New-Object -ComObject WScript.Shell; $l = $sh.CreateShortcut("$PWD\prova.lnk"); $l.TargetPath = "C:\Windows\notepad.exe"; $l.Save()`

## Zip come cartelle (0.26, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) uno zip cifrato o con un altro metodo (7-Zip, "Deflate64" o "LZMA"): avviso e Esplora file
  selezionato sulla voce (`explorer.exe /select,` con un percorso dentro lo zip: da verificare che
  Esplora file lo accetti);

## Incolla da uno zip (0.26, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) da uno zip con un nome che c'è già: la finestra dei conflitti di Explorer;
- [ ] (Zyruel) da un telefono (MTP) e da un allegato di Outlook, se capita;

## Ultimi punti del controllo del codice (0.25, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) [z]f al posto di Explorer: Win+E, una cartella aperta dal desktop, "Apri percorso file" da
      un'altra app: la finestra nuova viene in primo piano;
- [ ] (lavoro) Shift+Canc su una cartella di rete vera, con molte voci: l'interfaccia resta libera finché
      compare la conferma;
- [ ] (Zyruel) Ctrl+C e Ctrl+X su un'unità in Questo PC, poi Incolla in Explorer (ci si aspetta che
      Explorer rifiuti come prima: è la stessa operazione della shell);

## Inizio di un trascinamento con molte voci (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) 600 file trascinati su altre app: il desktop, una cartella di Explorer, una cartella zip,
      un allegato di Outlook o del browser (ricevono solo i percorsi);
- [ ] (Zyruel) Alt+trascina 600 file sul desktop: crea i collegamenti;

## Chiusura del controllo del codice (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) "[z]f al posto di Explorer" acceso e spento dalle opzioni: l'interruttore si aggiorna
      all'avviso, nel registro una riga "al posto di Explorer" con il tempo;
- [ ] (lavoro) icone di .lnk ed .exe su una condivisione lenta: le altre icone arrivano lo stesso.

## Niente duplicati (z-f-dev, novembre 2026)

Un posto solo per "unità lenta?" (`slowPath`), "solo online?" (`onlineOnly`) e il tipo di unità
(`driveKind`, con le parole di Windows: "Unità rimovibile", "Unità ottica", "Disco RAM").

- [ ] (Zyruel) **una chiavetta o un lettore DVD**: in Questo PC e nella barra laterale lo stesso nome,
      "Unità rimovibile" / "Unità ottica";
- [ ] (Zyruel) **un file OneDrive solo online**: tooltip, anteprima e miniatura dicono tutti "solo online".

## Il thread dell'interfaccia non tocca il disco (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (lavoro) **unità di rete lenta o appesa**: entrare e uscire da una sua cartella non blocca più
      l'interfaccia (il watcher apre e chiude sul suo thread); **Disconnetti** stando dentro
      l'unità funziona ancora (il thread della disconnessione aspetta che il watcher abbia chiuso);
- [ ] (Zyruel) **antivirus o disco lento al salvataggio**: le impostazioni si salvano senza bloccare (la
      coda ha un lock suo, separato da quello delle scritture);
- [ ] (Zyruel) **chiavetta inserita e tolta più volte di fila**: la barra laterale si aggiorna con un solo
      thread alla volta;
- [ ] (Zyruel) **Incolla in Explorer** di file copiati in [z]f, e Taglia in [z]f + Incolla in Explorer
      (sposta). Ora negli appunti ci sono solo `CF_HDROP` e l'effetto, non più l'oggetto della
      shell: è quello che usano molte app, ma va visto con Explorer, il desktop, una zip, Outlook.

## Correzioni del controllo del codice (z-f-dev, novembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **rotellina di un touchpad di precisione** nel menu che scorre, in "Vai a" e nelle opzioni:
      prima non si muovevano, gli scatti parziali si perdevano;
- [ ] (Zyruel) **monitor a 144 Hz**: le animazioni della barra delle schede, dei pulsanti del titolo e della
      barra laterale hanno la stessa velocità delle altre (prima andavano 2,4 volte più veloci);

## Dimensione delle cartelle e salto dei dialoghi (0.21)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- [ ] (Zyruel) **salto al ritorno**: con un dialogo aperto, passa a [z]f, cambia cartella, torna al dialogo
      (clic o Alt+Tab): deve entrare nella cartella nuova. Tornando senza cambiare cartella in [z]f
      non deve muoversi (anche se nel dialogo sei andato altrove);
- [ ] (Zyruel) dialoghi veri: Blocco note (Apri, Salva con nome), Paint, un browser (carica file), Office o
      LibreOffice, un programma vecchio; nessuno deve chiudersi o cadere;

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
