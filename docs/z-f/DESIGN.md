# [z]f — regole di interfaccia e di design

Ciò che è di [z]f. Le regole comuni della suite [z] (principi, colori, misure, testo, movimento,
stati, i componenti comuni, mouse e tastiera di base, testi) sono in `docs/core/DESIGN.md`, con gli
stessi numeri di paragrafo: sotto ogni titolo, cosa c'è là e cosa resta qui. Sono vincolanti
tutti e due.

---

## 1. Principi

In `docs/core/DESIGN.md` §1.

---

## 2. Colori

In `docs/core/DESIGN.md` §2, con la tabella di tutti i colori di `theme.h`.

---

## 3. Misure

In `docs/core/DESIGN.md` §3.

---

## 4. Testo

In `docs/core/DESIGN.md` §4; qui le eccezioni di [z]f.

- **Eccezioni al carattere e alla dimensione unici:**
  - **il testo dentro l'anteprima** (codice, log): spaziatura fissa, Cascadia
    Mono (altrimenti Consolas), stessa dimensione, perché in Segoe UI il codice perde
    l'allineamento. È contenuto del file; si sceglie nelle opzioni (`carattere_anteprima`).
    Intestazione, banda in fondo e note dell'anteprima restano in Segoe UI;
  - **il Markdown letto nell'anteprima**: titoli più grandi, grassetto e
    corsivo, perché sono il contenuto del file (§7, "Markdown letto").
- **Eccezione al testo troncato:** nella barra laterale il nome di
  un'unità perde le lettere prima di " (C:)", che resta ("Disco l… (C:)", `drawTextKeepTail`),
  perché la lettera distingue le unità.

---

## 5. Movimento

In `docs/core/DESIGN.md` §5.

---

## 6. Stati di un elemento

In `docs/core/DESIGN.md` §6. Dove l'hover di [z]f segue il contenuto che si sposta sotto il mouse fermo:

- nella lista, nella barra laterale (anche il cestino e il glifo di una voce) e nell'anteprima
  (anche il quadratino di un nodo e la barra di una tabella): dopo rotellina, filtro, ricarica;
- nell'intestazione delle colonne (bordo e imbuto del filtro): dopo Esc da un menu, o con Ctrl+B e
  Alt+P che la spostano;
- nelle schede (e la loro ×): dopo una chiusura, una scheda nuova, il testo o la scala che le
  spostano, col mouse su una scheda. Sullo spazio vuoto della barra, che trascina la finestra, la
  scheda arrivata sotto si accende al primo movimento.

---

## 7. Componenti

Le regole comuni (un componente nuovo, pulsanti a icona, icone, menu di elenco, tooltip, casella
di testo, barra di scorrimento, pannello delle opzioni, interruttore, selettore, e la parte comune
di avvisi e menu contestuale) sono in `docs/core/DESIGN.md` §7; qui i componenti di [z]f.

### Composizione della finestra

```
[⚙][▤ Lavoro ˅][▯]│[scheda][scheda][+]  ·····trascina·····    [–][□][×]    barra del titolo (C_TABBAR)
 [←][→][↑]  Questo PC › Disco locale (C:) › Users               [☆][˅][◨]    riga del percorso (C_BAR)
Preferiti ˅  │ Nome ↑              Data       Dimensione │ foto.jpg         intestazione (C_HEADER)
  Desktop    │ …                                         │                  lista (C_BG) │ anteprima (C_BG)
Unità ˅      │                                           │  [immagine]
  Disco (D:) │ lettura 0,18 ms · … · avvio 93 ms · F12   │                  barra dei tempi (C_BAR, opzione)
             │ [⏷ Filtra 72 elementi…]  🗀 53 🗋 19 │ ☰ Dettagli │ 4032 × 3024 · … │ 🖼 Immagine   barre in fondo (C_BAR)
```

Barra laterale e anteprima sono le due colonne della finestra e arrivano in fondo, libere. Barra
dei tempi e barra di stato (filtro a sinistra, contatori e vista a destra) parlano della lista e
stanno sotto di lei, tra le due. L'anteprima ha in fondo la sua banda, con le stesse parti e alla
stessa altezza: le due bande si leggono come una sola, divisa dal bordo del pannello.

Con l'**anteprima in basso** la barra laterale arriva sempre in fondo; a destra di lei, dall'alto:
lista, barra dei tempi e barra di stato, poi l'anteprima (bordo orizzontale, intestazione col nome,
contenuto, banda in fondo alla finestra), larga quanto la lista:

```
Preferiti ˅  │ Nome ↑              Data       Dimensione        intestazione
  Desktop    │ …                                                lista
             │ [⏷ Filtra 72 elementi…]  🗀 53 🗋 19 │ ☰ Dettagli   barra di stato
             ├─────────────────────────────────────────────────  bordo dell'anteprima
             │ foto.jpg                                         intestazione dell'anteprima
             │                 [immagine]
             │ 4032 × 3024 · …                     │ 🖼 Immagine   banda dell'anteprima
```

Sopra, quando servono: menu, tooltip, pannello delle opzioni, "Vai a" (sotto la riga del percorso), F12.

Nessuna barra del titolo di Windows: [z]f disegna la sua (la cornice del motore, `core/chrome.cpp`,
con i pulsanti di [z]f in `app/z-f/chrome.cpp`). Ogni riga ha un compito e i comandi stanno dove
servono: la barra del titolo è della finestra (⚙ per le opzioni, profili, ▯ per la barra laterale,
le schede, i pulsanti di sistema); la riga del percorso di quello che si guarda (← → ↑ ☆ per la
cartella, ◨ per l'anteprima del riquadro); filtro e vista in basso. Nessun menu dell'applicazione: ogni comando ha il suo posto, e un menu che li raccoglie sarebbe un doppione.

**Riquadri:** la finestra si divide in riquadri, ognuno con le sue cartelle: un riquadro è il
corpo (schede, riga del percorso, lista, barra dei tempi e barra di stato) più la **sua**
anteprima. La barra laterale resta una per la finestra, a sinistra di tutti.

```
[⚙][▤][▯]│[Projects ×][+] ······ │[-z-w ×][+] ·········· [–][□][×]   file di schede in alto: barra del titolo
 [←][→][↑]│… › Projects [☆]│[←][→][↑] … › -z-w [☆][˅][◨]     riga del percorso di ogni riquadro
Preferiti ˅ │ lista     │ anteprima │ lista     │ anteprima
  Desktop   │ [⏷ Filtra…] 🗀 12 🗋 10 │ [⏷ Filtra…] 🗀 9 🗋 7     barra in fondo di ogni riquadro
            ├──────────────────────┼─────────────────────────
            │[Projects ×][+]       │[Projects ×][+]            riquadri in basso: la loro fila di schede
            │[←][→][↑] … › Projects│[←][→][↑] … › Projects
            │ lista                │ lista
            │ anteprima in basso   │ anteprima in basso
```

- **Dividere:** "Dividi a destra" (Alt+Shift+→) e "Dividi in basso" (Alt+Shift+↓: la freccia dice da
  che parte nasce il riquadro nuovo), anche nel menu delle schede, dividono a metà il riquadro
  attivo. Si divide finché serve, senza un numero fisso né disposizioni prefissate: un albero di
  divisioni. Il nuovo apre la stessa cartella con la stessa voce, eredita le scelte dell'anteprima e
  diventa attivo. Se una metà scenderebbe sotto `PANE_MIN_W` × `PANE_MIN_H`, non si divide e un
  avviso (informazione) lo dice.
- **Composizione:** ogni riquadro ha fila di schede, riga del percorso, lista, anteprima e barra in
  fondo; la barra laterale è una, a sinistra, sotto le righe in alto. – □ × stanno alla fine della
  fila del riquadro in alto a destra; lo spazio vuoto di ogni fila in alto trascina la finestra.
  - *Il blocco ⚙, profili, ▯:* in alto a sinistra della finestra, sopra la barra laterale e
    indipendente da lei, che potrà essere compressa: ▯ è una funzione della finestra come ⚙ e
    profili. Le schede di ogni riquadro, anche del primo, cominciano a `GAP_S` dal bordo sinistro
    del loro riquadro, anche con un riquadro solo.
  - *Il blocco sta nella larghezza della barra laterale:* il pulsante dei profili si accorcia fino
    alla sola icona (il nome nel tooltip) quando la barra è stretta (a 100% ⚙ + ▯ + profili-icona
    sono circa 115 px, meno di `SIDE_MIN`). Con la barra nascosta il blocco resta e le schede del
    primo riquadro cominciano dopo di lui: è l'unico caso non allineato. Motivo: una regola sola,
    senza una colonna in più né una fila in più.
- **Bordi:** 1 px `C_LINE` tra i riquadri; si trascinano col cursore ↔ o ↕ (`C_SEL_EDGE` mentre si
  trascina), ognuno dei due lati si ferma al suo minimo; doppio clic: metà e metà; Esc durante il
  trascinamento rimette la misura di prima. La finestra non si stringe sotto la somma dei minimi.
  Col tasto destro su un bordo (tra due riquadri, della barra laterale o dell'anteprima) non
  succede niente: nessun menu e nessun riquadro attivato, come col sinistro.
- **Riquadro attivo:** si attiva con un clic in qualunque punto (anche col tasto destro o centrale),
  F6 e Shift+F6 passano al successivo e al precedente. Solo lì: barra `C_ACCENT` sulla scheda,
  cursore, hover, tooltip; negli altri la selezione resta, come in una finestra senza fuoco. La
  rotellina su un altro riquadro lo scorre senza attivarlo (Ctrl+rotellina lì non fa niente). Barra
  laterale, "Vai a" (centrato sul riquadro attivo), Incolla, Nuova cartella, Alt+P e Alt+Shift+P
  agiscono sul riquadro attivo.
- **Richiudere:** l'ultima scheda di un riquadro lo chiude; lo spazio va al riquadro accanto
  nell'albero, che diventa attivo. L'ultima scheda dell'ultimo riquadro chiude la finestra.
- **Riquadri non attivi:** si aggiornano da soli (osservatore della lista e di quella mostrata
  dall'anteprima) e in Icone hanno le loro miniature, come quello attivo; le code di sfondo di
  miniature e icone servono prima il riquadro attivo. Le dimensioni delle cartelle e le destinazioni
  dei collegamenti si contano per il riquadro attivo (la coda è una per finestra: negli altri
  compaiono quando lo si attiva). Con più finestre la coda delle dimensioni segue la finestra
  attiva: una in secondo piano finisce il conto quando si torna da lei.
- **Osservatore perso nei riquadri:** un osservatore perso (unità tolta) riparte quando l'unità
  torna, in tutti i riquadri, con una rilettura: una lista che si vede non resta vecchia senza
  dirlo. Dove Windows non lo segnala, riparte quando si attiva il riquadro. Un'unità che arriva o va
  via rilegge "Questo PC" in ogni riquadro che lo mostra, non solo nell'attivo.
- **Avvisi dei riquadri:** un avviso compare nella barra in fondo del riquadro da cui viene, anche
  se non è attivo: si legge dove serve.

- **Lista** (la tabella del motore: righe, cursore, colonne, intestazione, menu delle colonne, dei
  gruppi e del filtro, gruppi, campo del filtro in `docs/core/DESIGN.md` §7, "La tabella"; qui le
  colonne dei file e ciò che è solo di [z]f):
  - colonne, da sinistra, in ordine fisso: Nome, Destinazione, Tipo, Data modifica, Data creazione,
    Dimensione, Attributi (quali si vedono lo dice il menu delle colonne). Nome prende lo spazio che
    avanza, le altre stanno a destra, larghe quanto scelto (predefinite `TYPE_W` 110, `DATE_W` 150
    per le due date, `SIZE_W` 100, `ATTR_W` 80, minimo `COL_MIN` 48). Dimensione allineata a
    destra, le altre a sinistra. Il nome tiene
    sempre almeno `COL_NAME_MIN` (160) dall'inizio della lista: se la finestra si stringe cedono,
    una dopo l'altra fino al minimo, Destinazione, Attributi, Data creazione, Tipo, Data modifica e
    Dimensione;
  - **Tipo**: l'estensione in maiuscolo ("JPG"), "Cartella" per le cartelle, vuota per i file
    senza estensione (".gitignore" non ne ha);
  - in Questo PC: colonne Nome, Tipo (il tipo di unità, "Disco locale") e, con un'unità o un
    percorso di rete, Destinazione (se è tra le colonne scelte). Il nome è quello di Windows e della
    barra laterale ("Windows (C:)", "Disco locale (C:)" senza etichetta, "Condivisione (G:)", il
    nome di un percorso di rete); finché la barra non l'ha letto, la lettera ("C:\"). Se non ci sta,
    " (C:)" resta (§4, `drawTextKeepTail`; in Icone il nome va a capo come gli altri). Filtro e
    ordine per nome usano la voce vera: la lettera, e per i percorsi di rete il percorso;
  - **Data creazione** come Data modifica; **Attributi** come lettere, nell'ordine R (sola
    lettura), H (nascosto), S (sistema), A (archivio), C (compresso), E (crittografato);
  - **estensioni nascoste** (opzione "Estensioni dei file nei nomi", accesa di solito): spenta, il
    nome dei file finisce prima dell'ultimo punto in Dettagli, Elenco e Icone. Restano interi
    tooltip, titolo dell'anteprima e rinomina (che seleziona già il nome senza estensione); il
    filtro cerca anche nell'estensione;
  - **colonna Destinazione** (`lnk.cpp`, `links.cpp`): tra Nome e Data, solo nelle cartelle con
    almeno un collegamento (.lnk), larga `LINK_W` (300) o quanto scelto (`colonna_destinazione`),
    mai più larga di Nome (`LINK_MAX`, metà dello spazio tra l'inizio della lista e la colonna
    dopo): con la finestra stretta le due colonne crescono e calano insieme, e il bordo
    Nome|Destinazione trascinato a sinistra si ferma a metà.
    - ogni collegamento mostra il percorso a cui porta, in `C_DIM`; i collegamenti senza percorso
      (app dello Store) e gli altri file lasciano la cella vuota;
    - sopra il testo (non sullo spazio vuoto della colonna) il fondo `C_HOVER_STRONG`, arrotondato
      `R_S`, largo il testo più `GAP_S` per lato, alto la riga meno `GAP_XS` sopra e sotto: è un
      controllo piccolo dentro la riga. Il cursore è la manina di Windows (`IDC_HAND`), l'unico
      testo della lista che è un collegamento (non durante il rettangolo o un trascinamento);
    - clic: la cartella che contiene la destinazione, con la destinazione selezionata ("Apri
      percorso file", anche nel menu del collegamento); clic centrale: in una nuova scheda; il
      doppio clic non apre altro. Il clic vale al rilascio, quindi trascinando da lì parte il
      rettangolo; Ctrl e Shift selezionano come altrove;
    - tooltip: il percorso intero e "Clic: apri percorso file · clic centrale: nuova scheda";
    - si ordina dalla A, senza destinazione in fondo in tutti e due i versi;
    - in Questo PC porta dove vanno le unità e i percorsi di rete (`\\server\condivisione`), con lo
      stesso controllo; lì il clic apre la destinazione stessa e il tooltip dice "Clic: apri · clic
      centrale: nuova scheda";
  - **dimensione delle cartelle** (`dirsize.cpp`, opzione `dimensione_cartelle`): nella colonna il
    totale di tutto il contenuto, in `C_DIM`; il parziale mentre si conta in `C_FAINT`; una
    cartella illeggibile resta vuota. Si conta in background, una cartella alla volta nell'ordine
    della vista; ordinando per Dimensione le cartelle usano il totale già noto. Nel tooltip la riga
    "Dimensione" ("2,9 GB  (3.128.245.592 byte) · 17.812 file"; mentre conta "almeno 1,2 GB…";
    "accesso negato").
- **Intestazione colonne** (le regole comuni in `docs/core/DESIGN.md` §7, "La tabella"): tooltip
  "Ordina per tipo" (e le altre colonne).
  - **menu delle colonne** (tasto destro sull'intestazione, in ogni vista): Destinazione, Tipo,
    Data modifica, Data creazione, Dimensione, Attributi.
    - le colonne scelte valgono per tutte le cartelle e le schede (`colonne` in
      `impostazioni.txt`; predefinite Destinazione, Tipo, Data modifica, Dimensione); Destinazione
      compare comunque solo nelle cartelle con collegamenti e in Questo PC con un'unità o un
      percorso di rete;
    - in Questo PC Tipo è spuntato e spento (lì si vede sempre); le altre restano attive per
      scegliere quelle delle cartelle;
    - l'anteprima di una cartella in basso ha le stesse colonne (senza Destinazione), a destra solo
      Dimensione;
    - nascondere la colonna per cui la lista è ordinata la riordina per Nome dalla A in ogni
      scheda, anche in quelle non attive;
    - un clic che nella vista attuale non cambia niente (Destinazione in una cartella senza
      collegamenti o in Elenco e Icone; in Questo PC ogni colonna tranne Destinazione con un'unità
      o un percorso di rete) dà un avviso che dice dove vale: "Colonna Data modifica mostrata nelle
      cartelle", "Colonna Destinazione nascosta in Dettagli, nelle cartelle con collegamenti"
      ("Colonna" davanti, così il participio va bene per tutte, anche Tipo e Attributi);
  - **bordi tra le colonne:** allargando una colonna, lo spazio lo cede Destinazione, fino al suo
    minimo. Le larghezze valgono per tutte le cartelle e le schede (`colonna_tipo`,
    `colonna_data`, `colonna_creazione`, `colonna_dimensione`, `colonna_attributi`,
    `colonna_destinazione` in `impostazioni.txt`, px a scala 100%);
  - clic su un'intestazione: date e Dimensione partono dal più recente e dal più grande, le altre
    dalla A (Tipo: le estensioni in ordine alfabetico, poi il nome);
  - **filtro per colonna** su Tipo, Data modifica, Data creazione, Dimensione, Attributi; non Nome,
    che ha il filtro della barra di stato, né Destinazione. Tooltip "Filtra per tipo" (data di
    modifica, data di creazione, dimensione, attributi);
  - **menu del filtro**, i valori nell'ordine del menu:
    - **Tipo**: "Cartelle", "Senza estensione", poi le estensioni in maiuscolo come nella colonna,
      dalla A; in Questo PC i tipi di unità;
    - **date**: "Data futura", "Oggi", "Ieri", "Questa settimana" (da lunedì), "Settimana scorsa",
      "Questo mese", "Mese scorso", "Quest'anno", poi un valore per anno, dal più recente; "Senza
      data" (creazione dentro uno zip). Ogni voce va nel primo che le corrisponde, in ora locale; a
      mezzanotte (e se cambia l'ora di Windows) la lista filtrata o raggruppata per data si
      aggiorna da sola;
    - **Dimensione**: "Vuoti", "Fino a 16 KB", "Fino a 1 MB", "Fino a 128 MB", "Fino a 1 GB",
      "Fino a 4 GB", "Oltre 4 GB". Le cartelle stanno nella fascia del loro totale se la dimensione
      delle cartelle è accesa e il totale è già contato (la lista si aggiorna quando arriva, e
      quando l'opzione si accende o si spegne), altrimenti in "Cartelle", prima delle fasce. Le
      cartelle si contano anche se "Cartelle" non è scelto o il suo gruppo è chiuso, così entrano
      quando arriva il totale;
    - **Attributi**: un valore per attributo, nell'ordine delle lettere ("Sola lettura (R)",
      "Nascosto (H)", "Sistema (S)", "Archivio (A)", "Compresso (C)", "Crittografato (E)"), poi
      "Nessun attributo"; una voce con più attributi sta in ognuno;
  - **colonna filtrata:**
    - in Elenco e Icone l'etichetta di una colonna filtrata è in `C_ACCENT` con l'imbuto dopo il
      titolo; il menu si apre solo in Dettagli;
    - i filtri delle colonne sono della scheda: restano con le ricariche, l'ordinamento e il cambio
      di vista, e si tolgono cambiando cartella, come il filtro per nome (§8, Esc).
  - **Raggruppa per…** (in ogni vista): Tipo, Data modifica, Data creazione, Dimensione.
    - in Questo PC solo Tipo (i tipi di unità);
    - Attributi non c'è: una voce ha più attributi, e in un gruppo deve starci una volta sola;
    - il raggruppamento è della cartella, come la vista: si ricorda per cartella (`viste.txt`), le
      cartelle mai raggruppate non hanno gruppi.
- **Gruppi** (Dettagli, Elenco, Icone; non nell'anteprima di una cartella; le regole comuni in
  `docs/core/DESIGN.md` §7, "La tabella"): i valori sono quelli del menu del filtro ("Oggi", "Fino
  a 1 MB", "JPG", "Cartelle").
  - **ordine:** date dal più recente, Tipo dalla A dopo "Cartelle" e "Senza estensione",
    Dimensione dalla più piccola; ordinando per Dimensione dal più grande il primo gruppo è "Oltre
    4 GB";
  - in **Dettagli** e **Icone** l'intestazione è una riga a sé (in Icone l'ultima riga di un gruppo
    può restare a metà); in **Elenco** sta nella prima riga in alto, sopra la prima colonna del
    gruppo;
  - un gruppo chiuso non conta neanche in "Filtra N elementi";
  - i gruppi chiusi sono della scheda: restano con le ricariche, l'ordinamento e il cambio di
    vista; si riaprono tutti cambiando cartella o raggruppamento (non si ritrova una cartella con
    voci nascoste da giorni), o quando un altro programma chiede di mostrare una voce della
    cartella (`/select`), insieme ai filtri che si tolgono;
  - sull'intestazione un rilascio di file vale per la cartella aperta;
  - **tastiera:** ↑ ↓ in Icone, ← → in Elenco passano alla riga o alla colonna accanto; da tastiera
    i gruppi non si chiudono anche perché ← → sono già delle viste.
- **Viste e zoom** (Ctrl+rotellina · controllo della vista nella barra di stato · Ctrl+Shift+2 per
  Dettagli, 3 per Elenco, 4/5/6 per le icone piccole, medie, grandi · menu dello sfondo → "Mostra
  come icone"/"Mostra come dettagli", `thumbs.cpp`): un solo livello di zoom per cartella sceglie la
  vista. **0% Dettagli** (la lista con le colonne), **10% Elenco**, **da 20% a 100% Icone**, a passi
  di 10% (`ZOOM_*`, `THUMB_PX`). Ctrl+rotellina cambia un livello per scatto e tocca solo la lista:
  barre, menu e testo restano come sono.
  - la stessa lista in altre forme: stesse voci, ordine, filtro, selezione, cursore, rettangolo,
    trascinamento, rinomina, tooltip e anteprima accanto. Le voci stanno su linee (righe; in Elenco
    colonne) e tutte le viste passano dalle stesse funzioni (`itemRect`, `itemAt`, `itemBg`);
  - **Elenco**: icona e nome come in una riga di Dettagli (stesse posizioni, stesso segnaposto), in
    colonne larghe `LIST_COL_W` (300) con tante righe quante ne stanno nell'altezza della lista.
    - la barra di scorrimento è orizzontale, in fondo alla lista; a destra non c'è la barra
      verticale e le colonne arrivano fino al bordo;
    - si scorre in orizzontale: la rotellina di una colonna a scatto; ↑ ↓ una voce, ← → una
      colonna; nomi lunghi in "…" alla fine della colonna;
    - fondo di hover e selezione con `GAP_XS` di margine ai lati (le colonne non si toccano, le
      righe sì); il rettangolo prende le voci di cui tocca il fondo; vicino ai bordi sinistro e
      destro la lista scorre, come in alto e in basso nelle altre viste;
    - intestazione come in Icone; le colonne tagliate a destra non entrano nell'anteprima;
  - **Icone, voce**: riquadro quadrato di lato `THUMB_PX` (da 64 a 256 per i nove livelli; 96, 160
    e 256 per piccole, medie e grandi) a `GAP_M` dai bordi della voce, poi a `GAP_S` il nome su due
    righe centrate (va a capo dopo uno spazio, un punto, un trattino o un trattino basso; la seconda
    riga finisce in "…"). Le voci di una riga si dividono in parti uguali la larghezza della lista:
    niente spazio avanzato a destra;
  - **miniatura** centrata in orizzontale e appoggiata al fondo del riquadro, mai ingrandita, senza
    cornice. Entra con la dissolvenza delle icone (`DUR_ICON`); lo spazio è fisso, quindi niente si
    sposta quando arriva. Per i tipi che avranno una miniatura (immagini, video, documenti) il
    riquadro resta vuoto finché arriva; per gli altri tipi, e se la miniatura non c'è, l'icona
    grande della shell larga `THUMB_ICON` (metà) del riquadro, centrata;
  - stati come le righe (§6): hover e selezione arrotondati `R_S` su tutta la voce, con un margine
    di `GAP_XS`; cursore con la pillola `PILL_W` a sinistra della voce più il contorno se non è
    selezionata; nascosti col nome in `C_FAINT` e l'immagine al 43%;
  - **intestazione**: resta, allineata a quella dell'anteprima, con Nome e le colonne che si vedono
    in Dettagli (senza Destinazione; "Nome · Tipo · Data modifica · Dimensione") a sinistra, a
    `GAP_XL` l'uno dall'altro, in `C_DIM` con la freccia sull'ordinamento. Clic ordina, di nuovo
    inverte. Nessun bordo da trascinare;
  - **tastiera**: ← → una voce, ↑ ↓ una riga (dalla prima o dall'ultima riga non si esce), PagSu
    PagGiù una schermata, Home Fine; Shift e Ctrl come nell'elenco;
  - **mouse**: il trascinamento dei file parte da miniatura e nome di una voce selezionata; da ogni
    altro punto parte il rettangolo, che prende le voci di cui tocca miniatura o nome;
  - rotellina: una riga di voci a scatto;
  - lo zoom si ricorda per cartella (`viste.txt`); le cartelle mai cambiate sono in Dettagli.
- **Archivio zip** (`zip.cpp`, `zipout.cpp`): non è un elemento nuovo, è una cartella. Doppio clic
  o Invio su uno zip lo apre nella lista; il percorso continua oltre l'archivio ("Disco locale (C:)
  › Download › foto.zip › 2024") e tutto il resto (segmenti, "›", ↑, schede, filtro, ordinamento,
  viste, tooltip, anteprima) è quello di sempre. Le differenze:
  - colonna Dimensione: le cartelle hanno il totale dall'archivio, in `C_DIM` (non c'è un conteggio
    in corso), se è accesa l'opzione delle dimensioni delle cartelle;
  - **sola lettura**: nel menu Taglia, Rinomina, Sposta nel Cestino, Incolla, Nuova cartella e Nuovo
    file restano, disattivate (si applicano, ma qui non si può); Proprietà, Apri con, "Apri
    terminale qui" e "Altre opzioni…" non ci sono (la shell non vede dentro lo zip), e Shift+tasto
    destro apre il nostro menu. Da tastiera l'avviso di errore "L'archivio zip è in sola lettura" o
    "Non disponibile dentro un archivio zip". Un trascinamento sopra lo zip non ha destinazione
    (divieto);
  - aprire, copiare e trascinare usano copie estratte su un thread: se l'estrazione supera
    `LOADING_AFTER`, l'avviso informativo "Estrazione dall'archivio…" resta finché finisce;
    - Copia dà "Estratto e copiato: foto.jpg" / "Estratti e copiati 3 elementi"; un errore dice cosa
      e perché ("Impossibile estrarre a.txt: è danneggiato (e altri 2)");
    - il trascinamento parte quando i file ci sono, col tasto ancora premuto, ed è sempre una copia;
    - uno zip dentro uno zip si apre nella lista solo se è l'ultima apertura chiesta e si è ancora
      dove la si è chiesta ("Avvisi": l'esito di un lavoro non porta via); un file si apre comunque;
  - un file cifrato o compresso in un modo che [z]f non conosce si lascia a Windows: avviso
    informativo ("a.txt è cifrato: si apre in Esplora file") ed Esplora file selezionato sulla voce.
- **Rettangolo di selezione** (`listmouse.cpp`):
  - parte trascinando da qualsiasi punto della lista, **nome compreso**, tranne icona e nome di una
    voce **già selezionata**, da dove parte il trascinamento dei file (per trascinare un file non
    selezionato prima lo si clicca). Comincia oltre la soglia di trascinamento di Windows: prima è
    un clic normale, che vale subito;
  - prende le righe che tocca in altezza e le seleziona mentre si muove. Senza tasti sostituisce la
    selezione, Ctrl alterna le righe toccate, Shift le aggiunge. Alla fine il cursore è sulla riga
    del mouse e l'ancora su quella di partenza;
  - aspetto: fondo `C_MARQUEE`, contorno 1 px `C_SEL_EDGE`, angoli squadrati; disegnato dentro la
    lista, sopra le righe. Durante il rettangolo niente hover e niente tooltip;
  - vicino ai bordi (una riga) o oltre la lista scorre di `DRAG_SCROLL` righe a passo, più veloce
    quanto più il mouse è lontano, fino a `MARQUEE_SCROLL_MAX` volte. Il punto di partenza resta
    attaccato alla sua riga;
  - Esc lo annulla e rimette la selezione di prima del clic;
  - una ricarica della stessa cartella (un file arrivato da fuori) non lo chiude: la selezione di
    prima del clic si ritrova per nome e il rettangolo continua dalla voce dove era partito, anche
    se prima arrivano o spariscono voci (o un totale sposta le voci tra i gruppi). Dallo spazio
    vuoto segue la voce più vicina solo lungo le linee; sparita o nascosta, resta dov'era;
  - un file nuovo dopo l'ultima voce, col rettangolo partito dallo spazio vuoto sotto, entra nel
    rettangolo disegnato e si seleziona: il rettangolo prende ciò che copre;
  - partito dallo spazio vuoto, si chiude tenendo la selezione fatta se la vista passa tra Elenco e
    Dettagli o Icone (Ctrl+rotellina col tasto premuto): le linee cambiano asse e il punto di
    partenza non ha più dove stare;
  - durante il rettangolo gli altri ingressi non fanno niente, tranne la rotellina, che scorre la
    lista, e Ctrl+rotellina, che cambia lo zoom: servono ad allungarlo oltre la parte visibile;
  - se finisce col tasto ancora premuto (Esc, un'altra cartella, il cambio di vista), fino al
    rilascio niente hover e niente tooltip;
  - clic sullo spazio vuoto sotto le righe, senza trascinare: toglie la selezione (il cursore resta).
- **Barra del titolo** (sempre visibile): a sinistra ⚙ (`IC_SETTINGS`), che apre direttamente le
  opzioni, senza menu (tooltip "Opzioni · Ctrl+,"); poi il pulsante dei profili (sotto) e ▯ (la barra
  laterale, spostato qui dalla riga del percorso), tutti e tre sopra la barra laterale; poi le
  schede e "+", che cominciano a `GAP_S` dal bordo del loro riquadro; a destra – □ × della
  cornice (DESIGN comune §7, "Cornice").
  - tasto destro su ⚙, sul pulsante dei profili, su ▯ e su "+": niente menu; sulle schede il loro
    (nuova scheda, nuova finestra, Dividi a destra, Dividi in basso, chiudi); sullo spazio vuoto
    quello di sistema;
  - dello spazio vuoto, che trascina la finestra come in ogni cornice, resta sempre almeno
    `DRAG_MIN`;
  - scheda attiva in `C_BAR` con barra `C_ACCENT` in alto; schede inattive in `C_TABBAR`, separate da un trattino `C_LINE`;
  - la × compare solo sulla scheda attiva o sotto il mouse;
  - **scheda trascinata:** si afferra una scheda (non la × né il +) e si trascina oltre la soglia di
    Windows (`SM_CXDRAG`); la scheda si attiva già alla pressione, come oggi:
    - sopra la fila di schede di un riquadro (anche un altro) una **linea d'inserimento** tra due
      schede: la pillola dei preferiti messa in verticale, larga `EDGE`, alta quanto la scheda, in
      `C_SEL_EDGE`; al rilascio la scheda sta lì (nella sua fila cambia posto, in un'altra passa a
      quel riquadro e lì diventa attiva). Non c'è linea dove la scheda resterebbe dov'è;
    - le **guide**: appena parte il trascinamento, al centro del corpo di ogni riquadro (lista e
      anteprima, sotto la riga del percorso) una **croce** di riquadretti in primo piano, con la
      dissolvenza dei pannelli (`panelEnter`): sinistra, destra, sopra, sotto e, al centro,
      **sposta qui**. Spariscono al rilascio e con Esc;
    - ogni riquadretto è un piccolo pannello (`drawPanel`, `R_M`), un quadrato di `GUIDE_SIDE` (40) a
      `GUIDE_GAP` (6) dagli altri, con l'icona della direzione (`drawUiIcon`: le frecce di sistema
      ← → ↑ ↓ e "sposta nella cartella" al centro, in `C_TEXT`). Una guida si sceglie solo col
      mouse sopra di lei: il resto del corpo non è una destinazione;
    - la guida sotto il mouse si colora in `C_ACCENT_60` (`C_ACCENT` al 60%, la trasparenza di
      `C_SEL_EDGE_PARENT`), con il passaggio di colore dei menu (`TAU_HOVER_IN/OUT`); non si
      mostra l'area che occuperà il riquadro nuovo: la guida dice già il lato. Una guida sotto il
      pannello F12 non c'è;
    - al rilascio su una guida di lato il riquadro si divide da quel lato e la scheda sta da sola
      nel riquadro nuovo, attivo. Dove una metà scenderebbe sotto la misura minima (`paneSplitOk`),
      o la scheda è l'unica del suo riquadro e lo si dividerebbe da solo, quella guida non c'è;
    - al rilascio su **sposta qui** la scheda passa in fondo alla fila di quel riquadro e lì diventa
      attiva, come rilasciata sulla sua fila; nel riquadro della scheda questa guida non c'è (la
      scheda resterebbe dov'è);
    - se la scheda era l'ultima del suo riquadro, il riquadro si chiude (come con la ×);
    - con la scheda attaccata al mouse un cartellino col suo titolo (come l'azione del trascinamento
      dei file: `drawPanel`, `TIP_PAD`), cursore di divieto fuori da ogni destinazione;
    - **rilasciata fuori dalla finestra:** la scheda lascia la sua fila e la sua cartella si apre in
      una **finestra nuova**, nello stesso processo (come Ctrl+N, "Più finestre"), dove si è
      lasciato il mouse: sulla sua fila di schede, a `TAB_WINDOW_GRAB` dal bordo sinistro, della
      misura della finestra di partenza ("Questo PC" resta Questo PC);
    - alla finestra nuova arriva solo il percorso (selezione, filtro e cronologia no). Con un'unica
      scheda e un unico riquadro non c'è da dove staccarla: cursore di divieto;
    - con la scheda in mano il tasto destro, il centrale, la rotellina (anche di lato), i tasti
      laterali e la tastiera (tranne Esc) non fanno niente; il tooltip di una scheda e le opzioni
      dicono che si trascina;
    - Esc annulla (anche con la scheda solo premuta, e senza svuotare selezione o filtro);
      rilasciata altrove (sul corpo di un riquadro fuori dalle guide, su un menu, sotto "Vai a", le opzioni o F12) non
      succede niente, la scheda resta dov'è;
  - chiudendo schede col mouse sulla barra (×, clic centrale, Ctrl+W), le schede restano larghe
    com'erano e il nome del profilo, se dipende dalle schede (barra laterale nascosta), non cresce
    finché il mouse non esce dalla barra: la × della
    scheda dopo arriva sotto il mouse, già visibile, e si chiudono più schede di fila senza
    muoverlo, anche con clic rapidi (il doppio clic conta come due clic). Rimettono le larghezze
    anche ridimensionare la finestra, cambiare scala o testo, passare a un'altra app;
  - un clic in una serie rapida (il secondo, il terzo…, entro il tempo del doppio clic dal
    precedente) non chiude l'ultima scheda: la finestra si chiude solo con un clic non in fretta,
    perché un clic in fretta non deve farla sparire;
  - con un menu o "Vai a" aperti il clic centrale li chiude e basta, e il secondo clic rapido non
    chiude la scheda sotto; "Vai a" chiuso da tastiera conta allo stesso modo, come col tasto
    sinistro.
- **Profili** (pulsante dopo ⚙ · Ctrl+Shift+P, `profiles.cpp`): tutte le finestre aperte salvate con
  un nome, per passare da un lavoro all'altro con un clic;
  - *cosa salva, per ogni finestra:* il suo posto (posizione, misure, ingrandita o no), la barra
    laterale (aperta, larghezza, Preferiti e Unità aperti), la vista delle cartelle nell'anteprima e
    la divisione in riquadri, con le misure; per ogni riquadro le schede (cartelle, ordine, voce
    selezionata, scheda attiva) e l'anteprima (aperta, posizione, larghezza e altezza). Aprire il
    profilo ricrea la disposizione, e il riquadro che era attivo lo resta;
  - *ordine:* la prima finestra del profilo è quella che l'ha salvato, poi le altre dall'alto in
    basso;
  - *profili di prima:* uno senza posto (una finestra) si apre come prima; uno senza riquadri in un
    riquadro solo, con la sua anteprima; uno senza barra laterale e vista delle cartelle tiene
    quelle della finestra, o di `impostazioni.txt` all'avvio;
  - il pulsante: icona `IC_PROFILE` in `C_TEXT`, il nome del profilo in uso (aperto o salvato da
    questa finestra, com'è salvato; troncato a `PROFILE_NAME_MAX`, intero nel tooltip) e ˅ in
    `C_DIM`; senza profilo solo icona e ˅. Fondo sotto il mouse, e anche a tendina aperta (come ˅
    accanto a ◨). Tasto destro: niente menu, come su ⚙. Il tooltip dice anche cosa fanno i glifi
    della tendina ("Sulla voce");
  - il nome prende lo spazio che resta della larghezza della barra laterale, dopo ⚙ e ▯ (anche con
    la barra nascosta, così ▯ non si sposta quando la si nasconde o mostra, salvo con così tante
    schede che nasconderla le stringe), fino a sparire (a `SIDE_MIN` col testo predefinito il
    blocco, a 100%, sta in circa 115 px; con un testo più grande il blocco può uscire dalla barra e
    le schede cominciano dopo di lui);
  - con la barra nascosta il nome si accorcia anche per lasciare le schede aperte (ognuna larga
    `TAB_MIN`), "+" e `DRAG_MIN`; chiudendo schede torna, quando il mouse lascia la barra. Le schede
    non scendono sotto `TAB_MIN`: in una finestra al minimo con molte schede le ultime finiscono
    sotto riduci, ingrandisci e chiudi, e va bene così: si allarga la finestra;
  - la finestra non scende sotto `SIDE_MIN` più `PANE_MIN_W`, anche con un riquadro solo (490 px
    logici; nascosta la barra resta `WINDOW_MIN_W`): sotto, la fila non avrebbe posto per una scheda
    e lo spazio per trascinare. La barra laterale si restringe fino a `SIDE_MIN` per lasciare
    `PANE_MIN_W` al riquadro, e mostrandola (▯, Ctrl+B) in una finestra più stretta, questa si
    allarga; passando a un monitor con un'altra scala il minimo è già quello della scala nuova;
  - un profilo in uso eliminato da un'altra finestra (o a mano) lascia il pulsante alla rilettura;
    le schede restano;
  - la tendina è un menu (largo almeno `PROFILE_MENU_W`, sotto il pulsante): i profili, con la
    spunta su quello in uso, poi "Crea profilo…", senza separatore perché con molti profili il menu
    scorre;
  - sulla voce attiva, a destra, due glifi quadrati alti una riga, che entrano con la dissolvenza
    della voce, in `C_DIM_SEL` (sotto il mouse `C_TEXT` con il fondo `C_HOVER_STRONG` in
    dissolvenza e la manina, come il cestino dei preferiti):
    - **salva** (`IC_SAVE`) aggiorna il profilo con le finestre di adesso ("Profilo Lavoro
      aggiornato"), che mostrano tutte il suo nome;
    - **elimina** (`IC_DELETE`), con la conferma sul posto del motore (DESIGN comune §7, "Conferma
      sul posto", con le sue regole per annullarla): il primo clic lo fa `C_ERR` con "Elimina?" al
      posto di salva, il secondo, sul glifo o sulla domanda, elimina ("Profilo Lavoro eliminato").
      Da tastiera Canc due volte (due pressioni: Canc tenuto premuto non conferma); Invio e Spazio
      con la conferma attiva la tolgono e basta, perché aprirebbero il profilo a chi voleva
      confermare;
  - **"Crea profilo…"** diventa nella tendina stessa una casella di testo ("Nome del profilo"):
    Invio salva ("Profilo Lavoro salvato"; un nome che c'è già, anche con altre maiuscole, aggiorna
    quel profilo), Esc torna alla voce e il menu resta, ↑ ↓ tornano alle voci;
  - **aprire un profilo** (clic, Invio), secondo l'opzione "Un profilo si apre" (Finestra):
    - "Al posto delle schede" (predefinito): la finestra prende la prima finestra del profilo, le
      altre finestre aperte, dall'alto, quelle dopo; ognuna va al suo posto, chiude le sue schede e
      mette quelle del profilo, in attesa come le schede aperte in background, con la sua anteprima.
      Le finestre che mancano si aprono, quelle in più si chiudono: dopo, sullo schermo c'è il
      profilo. La finestra da cui lo si apre resta davanti e attiva, anche se un'altra si
      ingrandisce; una finestra chiusa che aspetta la fine di una copia, o appena aperta e ancora
      senza le sue schede, non conta;
    - "In una finestra nuova": tutte le finestre del profilo si aprono nuove, accanto a quelle che
      ci sono, la prima davanti.

    Nessun avviso: il cambio si vede;
  - i profili stanno in `profili.txt`, modificabile a mano; si rileggono a ogni apertura della
    tendina, così c'è anche un profilo salvato in un'altra finestra.
- **Versione e aggiornamento** (`core/update.cpp`, il pulsante `updAction` in `options.cpp`): nel piede delle opzioni, a sinistra, la versione
  ("[z]f 1.0.0-beta.5") in `C_DIM`, seguita da un'icona di stato larga quanto il font di icone.
  La versione è un collegamento alla sua Release su GitHub (novità e download): sotto il mouse il
  fondo `C_HOVER_PANEL` arrotondato `R_S`, largo il testo più `GAP_S` per lato, e la manina di
  Windows (`IDC_HAND`), come la destinazione di un collegamento nella lista. L'icona di stato:
  - non ancora controllato o errore: frecce circolari (`IC_SYNC`) in `C_FAINT`;
  - controllo in corso: l'anello di punti in `C_DIM` (§5), per almeno un giro (`SPIN_PERIOD`): un
    controllo dura 300–800 ms e altrimenti si vedrebbe solo un lampo;
  - aggiornato: cerchio pieno con la spunta (`IC_DONE`) in `C_DIM`;
  - versione nuova pronta: freccia di download (`IC_DOWNLOAD`) in `C_ACCENT`, e il testo diventa
    "Aggiorna a [z]f …" (da scaricare a mano: "Scarica [z]f …") in `C_TEXT`, cliccabile insieme
    all'icona. Sul pulsante ⚙ compare un pallino `C_ACCENT` di `BADGE` (6) px, a `BADGE_INSET`
    (8) px dall'angolo in alto a destra, e il suo tooltip aggiunge la stessa frase.

  Un clic sull'icona controlla di nuovo con le opzioni aperte (l'anello, poi l'icona del
  risultato); con una versione pronta chiude e riapre tutte le finestre di [z]f con le loro schede.
  L'esito arriva come avviso nella barra di stato ("… o subito dalle opzioni"), mai con un dialogo.
- **Più finestre:** una finestra nuova (Ctrl+N, una scheda trascinata fuori, una cartella aperta da
  fuori) nasce sempre nello stesso processo; le finestre della build di prova (`z-f-dev`) sono un
  processo a parte perché sono un altro exe. Una cartella aperta da fuori va alla finestra di [z]f
  più in alto, quella usata per ultima.
  - *Impostazioni:* quelle generali (tema, testo, animazioni, estensioni, colonne, opzioni,
    formattazione e carattere dell'anteprima) sono una per [z]f e arrivano subito a tutte le
    finestre. Barra laterale e anteprima (aperte, misure, posizione, sezioni della barra, vista
    delle cartelle nell'anteprima) sono della finestra e vanno nel suo profilo e in `schede.txt`; un
    profilo o un file di prima, senza queste righe, segue `impostazioni.txt`.
- **Finestre riaperte** (`tabs.cpp`): le finestre del processo principale, con le loro schede e il
  loro posto, si salvano mentre si lavora, un secondo dopo l'ultimo cambio (schede, cartella, posto
  o misura della finestra, profilo, divisione in riquadri, bordo trascinato, anteprima). Una
  finestra con più riquadri si riapre con la stessa divisione e le stesse misure, ognuno con le sue
  schede e la sua anteprima, e con lo stesso riquadro attivo (in ogni riquadro non attivo si apre la
  scheda attiva; le altre restano in attesa, come quelle aperte in background);
  - Con "Schede riaperte all'avvio" si riaprono tutte, com'erano quando si è chiusa l'ultima
    (chiudere una finestra mentre le altre restano la toglie). Una finestra chiusa che aspetta la
    fine di un'operazione sui file non conta come ultima: vale l'ultima che si vedeva.
  - Dopo un crash o una chiusura forzata si riaprono tutte anche con l'opzione spenta, e la prima
    dice "[z]f non si era chiuso bene: finestre e schede riaperte" (avviso d'errore, §7 "Avvisi").
  - Se [z]f cade di nuovo nei primi 10 s dopo averle riaperte, all'avvio dopo non si riaprono (una
    cartella che lo fa cadere non lo farebbe cadere a ogni avvio): una finestra sola, con "[z]f si
    era chiuso di nuovo riaprendo le finestre: non riaperte".
  - Mentre un altro [z]f principale è ancora aperto (non ha risposto in tempo a chi avviava il
    secondo) non si riapre niente.
  - La prima finestra si apre dove la mette Windows, le altre dov'erano e dietro di lei.
  - Una finestra salvata più piccola della somma dei minimi dei suoi riquadri (un altro schermo, una
    scala diversa), qui o in un profilo, si allarga quanto serve, ma non oltre l'area di lavoro
    dello schermo; se è ingrandita, o se l'area non basta, i riquadri si stringono in proporzione, e
    nessuna divisione si perde. Un file che non torna (un albero che non combacia con i riquadri, un
    riquadro senza schede) non fa perdere le schede: vanno tutte in un riquadro solo.
- **Barra del percorso:** percorso a segmenti ("Questo PC › Disco locale (C:) › Users › utente").
  - segmenti con hover come le voci; antenati in `C_DIM`, cartella corrente in `C_TEXT`, separatore "›" in `C_FAINT`;
  - clic su un segmento: ci va; su "›": menu delle sottocartelle (il "›" resta evidenziato finché il menu è aperto); clic centrale: nuova scheda; spazio vuoto: "Vai a" dalla cartella aperta (vedi "Vai a");
  - nomi come altrove: unità con la loro etichetta, preferiti con il loro nome;
  - se non c'è spazio i primi livelli finiscono in "…", che li elenca in un menu;
  - a sinistra ← → ↑, a destra ☆ ˅ ◨. ▯ (barra laterale, icona DockLeft) è nella barra del titolo,
    con ⚙ e profili (vedi "Composizione"); ◨ (anteprima, DockRight; DockBottom quando l'anteprima è
    in basso, e allora non sta sopra un bordo) è in fondo alla riga di ogni riquadro: in `C_TEXT` se
    il pannello è aperto e `C_DIM` se è chiuso. ◨ apre e chiude l'anteprima dove sta;
  - subito a sinistra di ◨, come la metà di un pulsante doppio, **˅** (ChevronDown, `C_DIM`, largo
    `NAV_MENU_W` righe): un clic apre sotto di lui, allineato al suo bordo destro, il menu della
    posizione dell'anteprima ("A destra", "In basso", con la spunta su quella attuale); ˅ ha il
    fondo `C_HOVER` finché il menu è aperto, come "›" nel percorso. La vista non sta qui: è nella
    barra di stato.
- **Pannello di anteprima** (Alt+P · ◨, `preview.cpp`): non è un
  pannello sovrapposto ma una parte della finestra, in una di due **posizioni** (˅ accanto a ◨,
  Alt+Shift+P che le alterna, o "Posizione dell'anteprima ‹ A destra ›" nelle opzioni;
  `anteprima_posizione`). Nel menu di ˅ la scorciatoia sta sulla voce della posizione non attiva,
  dove porterebbe. Alt+Shift+P ad anteprima chiusa non mostra niente, quindi lo dice un avviso:
  "Anteprima spostata in basso: si aprirà lì" ("a destra"). Le posizioni:
  - **a destra** (predefinita): a destra della lista, dall'intestazione al fondo della finestra,
    come la barra laterale; lista, barra dei tempi e barra di stato finiscono alla sua sinistra
    (`A.listR`);
  - **in basso**: sotto la barra di stato della lista, dal bordo della barra laterale a quello
    della finestra, fino in fondo; lista e barre finiscono sopra di lei (`A.footY`). Tutto il
    resto è uguale.
  - fondo `C_BG` come la lista, separatore 1 px `C_LINE` (verticale a destra, orizzontale in
    basso); in alto un'intestazione alta una riga (a destra allineata a quella delle colonne;
    `C_HEADER`, linea `C_LINE` sotto) con il nome della voce in `C_TEXT` (è il contenuto, non
    un'etichetta);
  - contenuto a `PAD_X` dai lati e `GAP_M` sotto l'intestazione;
  - **banda in fondo**, sempre, come la barra di stato e con le sue stesse parti (`drawBarBand`,
    `drawBarCount`, `drawBarView` in `core/draw.cpp`): fondo `C_BAR` alto `statusH`, linea `C_LINE`
    in alto, alla stessa altezza della barra di stato. All'estremo destro il **tipo di contenuto**,
    disegnato come il controllo della vista: per una cartella è la **sua vista** ("Dettagli",
    "Elenco", "Icone", con le loro icone) e si sceglie come quella della lista (fondo `C_HOVER`
    sotto il mouse e col menu aperto; clic: lo stesso menu delle viste, con la spunta su quella
    dell'anteprima; la rotellina sopra cambia lo zoom); per gli altri contenuti non si sceglie
    (dipende dalla voce) e non ha fondo: "Testo" (Document), "Immagine" (Photo), "Informazioni"
    (Info: gli altri file e le unità). Largo quanto il nome di vista più largo, come il controllo
    della vista della lista (`barViewW`): per una cartella i contatori non si spostano cambiando
    vista e con l'anteprima in basso sono sotto quelli della barra di stato. Un nome più largo
    ("Immagine", "Informazioni") allarga solo il suo blocco. Prima, dopo la barretta, i **dati** in
    `C_DIM`: per una cartella i contatori di cartelle e file con le icone, come la lista ("+"
    dopo i numeri se la lettura si è fermata prima del fondo); per un testo codifica · righe ·
    dimensione; per un'immagine larghezza × altezza · dimensione · formato. Una cartella ha a
    sinistra anche il campo del filtro (sotto). Informazioni non ha
    dati (sono già nelle righe), e senza dati non c'è la barretta. Il totale di una cartella non
    c'è: sta nella colonna Dimensione e nel tooltip;
  - **immagine**: centrata nello spazio, 1:1 (la decodifica la riduce già alla misura), mai
    ingrandita; nessuna cornice, nessuna scacchiera dietro la trasparenza;
  - **testo**: carattere dell'anteprima (sezione 4), `C_TEXT`, a capo sulle parole, interlinea
    `LINE_GAP`; tabulazioni ogni 4 spazi, caratteri di controllo come spazi; "File vuoto" in
    `C_DIM`. Si seleziona (sezione 8): fondo `C_SEL_TEXT` per tutta l'altezza della riga
    (interlinea compresa, così le righe selezionate si toccano) con la tastiera nell'anteprima,
    `C_SEL` senza, come una voce selezionata della lista che non ha la tastiera; una selezione
    che continua oltre la fine di una riga prende anche il suo a capo, largo uno spazio. Cambiando
    voce la selezione si perde; lo stesso file riletto (un log che cresce) la tiene;
  - **testo formattato** (JSON e JSONC, XML; con l'opzione "Anteprima formattata", accesa
    all'inizio; `anteprima_formattata`):
    - **colori della sintassi**: chiave `C_SYN_KEY`, stringa `C_SYN_STRING`, numero
      `C_SYN_NUMBER`, true/false/null `C_SYN_LITERAL`, punteggiatura e commenti `C_DIM`, una
      parola che non è JSON `C_TEXT`. Un file non valido o tagliato a 256 KB si colora fin dove si
      capisce; un `.txt` con dentro un JSON resta testo semplice (decide l'estensione);
    - **XML**, con gli stessi colori, come gli editor: nome di un tag (anche di `<?xml …?>` e
      `<!DOCTYPE …>`) `C_SYN_LITERAL`, nome di un attributo `C_SYN_KEY`, valore `C_SYN_STRING`,
      entità (`&amp;`, `&#169;`) `C_SYN_NUMBER`, testo tra i tag e contenuto di un CDATA
      `C_TEXT`, i segni `< > / = ?`, `<![CDATA[ ]]>` e i commenti `C_DIM`. Nel tema chiaro tag e
      attributi sono due blu vicini, ma si distinguono. Le estensioni (`kXmlExt`): `.xml .xaml
      .svg .config .manifest .csproj .vcxproj .vbproj .fsproj .props .targets .filters .resx
      .nuspec .natvis .xsd .xsl .xslt .plist .xlf`; anche qui decide l'estensione (un `.txt` con
      dentro un XML resta semplice, un `.config` che non è XML resta testo);
    - **nodi richiudibili**: un oggetto o un array che va a capo, o un elemento XML con il tag che
      chiude su un'altra riga, ha a sinistra della riga che lo apre un **quadratino con −
      (aperto) o + (chiuso)**, in una colonna larga `NODE_BOX` + `GAP_M` che sposta tutto il
      testo. Senza nodi (un JSON su una riga) la colonna non c'è;
      - lato `NODE_BOX` (9) reso dispari, bordo 1 px `C_FAINT`, segno 1 px `C_DIM` a `GAP_XS` dal
        bordo; solo nella prima riga visiva della riga;
      - è un'**eccezione per gli alberi di testo**, perché il segno dice cosa fa il clic: gruppi e
        barra laterale restano con ˅/›;
    - un nodo chiuso è una riga sola, che non va a capo: il testo fino alla parentesi che apre,
      " … N voci " in `C_DIM` (1 voce, N voci: le chiavi di un oggetto, i valori di un array), il
      testo dalla parentesi che chiude alla fine della sua riga: `"scripts": { … 4 voci },`;
      - se la riga non ci sta nel pannello, il testo prima della parentesi che apre si taglia con
        "…" (`"scrip…{ … 4 voci },`): "{ … N voci }" e la parentesi che chiude (nell'XML il tag che
        chiude) restano sempre dentro, e si cliccano;
      - nell'XML un tag che chiude più largo del pannello si taglia anch'esso con "…" e divide lo
        spazio con quello che apre (`<Elemen…> … 2 voci </Elemen…`): metà ciascuno
        (`XML_CLOSE_SHARE`), o il più corto intero;
    - nell'XML il nodo chiuso ha il testo fino al `>` del tag che apre (fino alla fine della sua
      prima riga, se il tag va a capo) e dal tag che chiude:
      `<PropertyGroup> … 2 voci </PropertyGroup>`. Le voci sono gli elementi figli e i pezzi di
      testo non vuoti (i commenti no, come nel JSONC), così un elemento con solo testo su più righe
      dice "… 1 voce". Un elemento che si chiude da solo (`<path … />`) non è un nodo, anche su
      più righe;
    - **clic sul quadratino** (tutta la colonna, alta quanto la riga) o su "… N voci" di un nodo
      chiuso: si chiude o si apre; il resto della riga si seleziona come il testo. Sotto il mouse,
      in dissolvenza (§6), fondo `C_HOVER` sulla riga da bordo a bordo, quadratino `C_DIM`, segno
      `C_TEXT`, manina. Come sull'intestazione di un gruppo: il secondo clic di un doppio clic non
      fa niente, niente tastiera, tooltip con "Oggetto", "Array" o "Elemento", le voci e "Clic:
      chiudi l'oggetto" (o apri, o l'array, o l'elemento);
    - scorrimento, a capo e barra di scorrimento saltano le righe dei nodi chiusi; la riga in cima
      resta dov'è. Passando a un altro file e tornando si riapre tutto; lo stesso file riletto
      tiene chiusi i nodi che cominciano nella stessa riga;
    - la selezione attraversa un nodo chiuso: si copia anche il testo nascosto, com'è nel file;
  - **Markdown letto** (`.md`, `.markdown`; con la stessa opzione "Anteprima formattata", spenta
    è testo semplice): letto e non sorgente colorato, perché un `.md` si apre per leggerlo. È la
    seconda eccezione alla sezione 4, dopo il carattere a spaziatura fissa: titoli più grandi e
    grassetto sono contenuto del file, non interfaccia.
    - **caratteri**: il testo nel carattere dell'interfaccia (Segoe UI, o quello scelto), alla sua
      dimensione, `C_TEXT`; il grassetto (`**`, `__`) e i titoli in Semibold, come i titoli di
      Windows 11; il corsivo (`*`, `_`) in corsivo; grassetto e corsivo insieme in Semibold
      corsivo;
      - titolo di livello 1 a `MD_H1` (1,5) volte il testo, di livello 2 a `MD_H2` (1,25), dal 3 al
        6 alla misura del testo. Codice nel carattere dell'anteprima (sezione 4);
      - ogni carattere si crea la prima volta che serve e si libera quando l'anteprima passa ad
        altro;
      - tabulazioni e caratteri di controllo sono spazi: nel codice come nel testo semplice, negli
        altri caratteri uno spazio solo (Segoe UI ha un glifo per 0x0C e un riquadro per gli altri);
    - **i segni non si vedono**: `#`, `**`, `_`, `` ` ``, `>`, `[ ](url)`, `\` davanti a un
      segno. Le righe di un paragrafo si uniscono e vanno a capo sulle parole alla larghezza del
      pannello (un a capo da solo nel file è uno spazio); due spazi o `\` alla fine della riga
      vanno a capo;
    - **spazi tra i blocchi**: `GAP_M` tra due blocchi (paragrafi, elenchi, citazioni, codice);
      `GAP_L` sopra un titolo, tranne in cima; interlinea `LINE_GAP` dentro un blocco, come il
      testo; le voci di un elenco senza spazio tra loro;
    - **elenchi**: il segno (• al primo livello, ◦ al secondo, ▪ dal terzo; il numero con il punto
      per quelli numerati) in `C_DIM`, allineato a destra in una colonna larga `MD_INDENT` (24),
      a `GAP_S` dal testo; ogni livello rientra di `MD_INDENT`. Le voci da spuntare (`- [ ]`,
      `- [x]`) restano testo (proposta per dopo);
    - **citazioni** (`>`): una barra larga `EDGE` in `C_FAINT`, a pillola, alta quanto il blocco;
      il testo a `GAP_L` dalla barra, in `C_DIM`. Una citazione dentro una citazione rientra di
      nuovo;
    - **codice**: in linea (`` `x` ``) nel carattere dell'anteprima su un fondo `C_CODE` (scuro
      come `C_BAR`, chiaro `#EEEEEE`) con angoli `R_S` e `GAP_XS` di margine a sinistra e a
      destra; un blocco (` ``` ` o rientro di 4 spazi) su un fondo `C_CODE` largo tutto il
      pannello, angoli `R_S`, `GAP_M` di margine dentro, a capo sulle parole come il testo
      semplice, senza colori della sintassi. L'intestazione YAML in cima (`---`) si vede come nel
      file, nel carattere dell'anteprima e senza fondo;
    - **tabelle** (quelle di GitHub: `| a | b |` con la riga `| --- |` sotto), con la griglia di
      GitHub, perché chi apre un README se lo aspetta come lo vede lì:
      - **griglia**: un bordo di 1 px `C_LINE` intorno a ogni cella, angoli vivi; le righe del
        corpo alterne (la seconda, la quarta…) su un fondo `C_CODE`; l'intestazione senza fondo,
        in Semibold. Ogni cella ha `GAP_M` di margine a sinistra e a destra e `GAP_S` sopra e
        sotto. La tabella è larga quanto il suo testo, non quanto il pannello, e rientra con
        elenchi e citazioni come gli altri blocchi;
      - **celle**: il testo nel carattere dell'interfaccia, con gli stili in linea (grassetto,
        corsivo, codice, link); `\|` è una barra, anche nel codice. L'allineamento della colonna
        viene dalla riga `| --- |` (`:---` a sinistra, `:---:` al centro, `---:` a destra); se non
        c'è, il corpo è a sinistra e l'intestazione al centro. In verticale il testo è a metà della
        riga; le righe di testo sono alte uguali in tutta la tabella, così in una riga le celle
        hanno la stessa linea di base;
      - **più larga del pannello**: prima le colonne si stringono, di più quelle col testo più
        lungo e mai sotto la parola più lunga, e il testo va a capo sulle parole nella cella;
        quando neanche le parole più lunghe ci stanno, ogni colonna resta alla sua parola più
        lunga e la tabella scorre di lato: le parole non si spezzano;
      - **scorrimento di lato**: la tabella si sposta dentro la parte che si vede, dal suo
        rientro al bordo destro del testo, e lì è tagliata (non passa sotto il segno di un elenco
        o la barra di una citazione). Si scorre con la rotellina orizzontale, con
        Maiusc+rotellina (in giù verso destra) e con la barra; la rotellina senza Maiusc resta
        verticale. Uno scatto sposta `WHEEL_LINES` righe di testo, come in verticale. Ogni
        tabella ha il suo scorrimento, da 0: si azzera cambiando file e resta, entro il massimo
        nuovo, a un cambio di larghezza;
        - **barra**: solo il cursore, `C_SCROLL`, spesso `EDGE` come la barra verticale
          dell'anteprima, perché le due barre dello stesso pannello siano uguali; `GAP_S` sotto
          la griglia, sul binario largo quanto la parte che si vede. Si vede **solo col mouse
          sopra la tabella** (dissolvenza dell'hover), perché a riposo la pagina resta pulita; lo
          spazio sotto la tabella (`GAP_S` + `EDGE`) c'è anche quando non si vede, se no la barra
          coprirebbe l'ultima riga. Si prende in una striscia alta `SCROLL_W` (fino a `GAP_S`
          sotto la barra): sul cursore lo si trascina, sul binario il cursore salta lì e si
          trascina da lì, come la barra di Elenco; un doppio clic lì conta come un clic;
        - **ombra al bordo** dove la tabella continua, a sinistra e a destra: `C_BG` sempre più
          fitto verso il bordo, largo `GAP_L`, sopra il testo tagliato; più leggera quanto meno
          resta da scorrere, sparisce arrivati in fondo: la barra si vede solo col mouse sopra, e
          l'ombra dice anche senza mouse che di lato c'è altro;
        - **selezione trascinata oltre il bordo** sinistro (prima del rientro) o destro della
          tabella in cui si seleziona: la tabella scorre, più veloce quanto più il mouse è
          lontano, come il testo in verticale; intanto si vede la sua barra.
          Il mouse prende solo quello che si vede: oltre i bordi della parte visibile il punto è
          al bordo;
      - **come le legge GitHub**: le celle che mancano in una riga sono vuote, quelle in più non
        si vedono; una riga senza `|` è una riga con una cella; la tabella finisce a una riga
        vuota o dove comincia un altro blocco; se le celle dell'intestazione non sono quante quelle
        della riga `| --- |`, non è una tabella (resta un paragrafo);
      - **selezione**: si seleziona il testo delle celle, riga di testo per riga di testo, come
        nel resto; il doppio clic resta nella cella, il triplo prende la riga della tabella. Ctrl+C
        mette una tabulazione tra due celle e un a capo tra due righe: incollata in un foglio di
        calcolo, ogni cella va nella sua. Tabulazione e a capo non hanno un segno selezionato (lì
        c'è il bordo);
    - **link** (`[testo](url)`, `<https://…>` e gli indirizzi scritti per intero): il testo in
      `C_ACCENT`, l'indirizzo non si vede. Il clic e il tooltip con l'indirizzo sono per dopo;
    - **immagini** (`![testo](file)`): il testo alternativo in `C_DIM` (il nome del file se è
      vuoto); l'immagine non si mostra;
    - **barrato** (`~~`): il testo in `C_DIM` con una linea di 1 px a metà dell'altezza delle
      minuscole; **linea** (`---`, `***` da soli): 1 px `C_LINE` largo tutto il pannello, a metà
      di una riga;
    - l'HTML dentro il Markdown resta testo, com'è nel file;
    - **scorrimento**: le righe hanno altezze diverse, quindi lo scorrimento è in pixel: uno scatto
      della rotellina sposta `WHEEL_LINES` righe di testo normale; la barra di scorrimento misura i
      pixel;
    - **selezione**: si seleziona quello che si vede, come il testo semplice (stessi colori, doppio
      e triplo clic sulla parola e sul paragrafo); Ctrl+C copia **il testo che si vede**, senza i
      segni nascosti (le righe di un paragrafo unite, un a capo tra i blocchi): è l'eccezione alla
      copia uguale al file degli altri testi. Nella copia l'a capo è quello di Windows (CR LF):
      - il fondo copre il testo selezionato per tutta l'altezza della riga; dentro un blocco le
        righe selezionate si toccano (interlinea compresa), tra due blocchi resta lo spazio; sopra
        il fondo di un codice in linea c'è la selezione;
      - un a capo vero selezionato (fine di un blocco, a capo forzato, riga del codice) è largo
        uno spazio dopo la fine della riga, anche su una riga vuota o una linea: è l'a capo che si
        copia (nelle tabelle no: sopra);
      - pallini, numeri delle voci e barre delle citazioni non si selezionano e non si copiano;
      - il mouse non si ferma sui segni nascosti, e il **doppio clic** li attraversa: in
        `un**bel**lo` prende "unbello", come si vede;
      - il **triplo clic** prende il testo fino agli a capo veri, col suo a capo: un paragrafo
        intero anche se a schermo occupa più righe; nel codice, nelle tabelle e dopo un a capo
        forzato (due spazi o `\`) la riga. È la regola del testo semplice (la riga del file)
        applicata a quello che si vede.
  - **cartella**: è una **seconda lista**, la stessa della finestra (`ListPane` in un
    `PaneScope`, `drawListItems`), con le righe allineate a quelle della lista sotto
    l'intestazione. Non si scende nelle sue sottocartelle, ma sulle voci si agisce come nella
    lista:
    - **vista** del pannello, una per tutte le cartelle che mostra (`anteprima_vista`): Dettagli
      (a destra icona, nome, dimensione in `C_DIM`: niente Data né Destinazione, il pannello è
      stretto; in basso, largo quanto la lista, anche Data, con le larghezze e le regole di
      restringimento delle colonne della lista; la Destinazione dei collegamenti resta della
      lista), Elenco, Icone con le miniature, come le viste della lista. Si sceglie dal suo
      controllo nella banda, con Ctrl+rotellina sopra il pannello e, con la tastiera
      nell'anteprima, con le scorciatoie delle viste;
    - hover, selezione (clic, Ctrl, Shift, rettangolo), tooltip, menu col tasto destro (delle
      voci e dello sfondo: Incolla, Nuova cartella e Nuovo file valgono per la cartella mostrata),
      trascinamento verso fuori e rilascio sopra (su una sua sottocartella o nella cartella
      mostrata), rinomina nella cella: come nella lista;
    - **doppio clic** (e Invio): un file si apre; una cartella (o uno zip) **in una nuova scheda
      in background**, come col clic centrale. Nell'anteprima non si scende e la lista non si
      sposta: una navigazione dentro l'anteprima vorrebbe una sua barra del percorso;
    - **tastiera**: un clic nel pannello (o Tab) gli dà la tastiera; la riprende la lista con un
      clic nella lista, con Tab o con Esc (che prima toglie la selezione). Il **cursore** (pillola
      e contorno) si vede solo nella lista che ha la tastiera; la selezione resta in tutte e due.
      Con la tastiera nell'anteprima agiscono lì frecce, PagSu/PagGiù, Home/Fine, Invio, Canc,
      Ctrl+A/C/X/V, F2, F5, Alt+Invio e il menu; restano della finestra schede, cronologia, Vai a,
      pannelli, annulla e ripeti. Le lettere scrivono nel **filtro dell'anteprima**;
    - **filtro**: a sinistra nella banda in fondo, lo stesso campo della barra di stato della lista
      (`drawBarFilter`, stesse misure: largo `FILTER_W`, al massimo `FILTER_MAX` del pannello, mai
      sopra i contatori, nascosto sotto `FILTER_MIN`), con "Filtra N elementi…", la
      sottolineatura `C_ACCENT` e la × quando è attivo. È dell'anteprima: si scrive con la tastiera
      nell'anteprima (un clic nel campo gliela dà), filtra solo le sue voci e i suoi contatori,
      resta quando la stessa cartella si rilegge e si toglie quando l'anteprima passa a un'altra
      voce. Esc e Backspace come nella lista;
    - si rilegge da sola quando la cartella cambia (operazioni fatte lì o da fuori, sulle unità
      locali; in rete solo dopo le operazioni di [z]f e della shell fatte da [z]f, e con F5),
      tenendo selezione, cursore e scorrimento; dopo Annulla o Ripeti il cursore va sull'elemento
      tornato, e dopo una copia nella stessa cartella ("nome (2)") sulla copia, come nella lista;
    - scorre con la rotellina come la lista (scorrimento morbido) e ha la sua barra di
      scorrimento; voci ritagliate al corpo del pannello;
  - **altri file, unità**: icona grande della shell (`PREVIEW_ICON`, 96, mai ingrandita) centrata
    in alto, poi le righe del tooltip (etichetta `C_DIM`, valore `C_TEXT`, note `C_DIM`);
  - il testo scorre con la rotellina sopra il pannello (tre righe a scatto, senza animazione,
    come i menu che scorrono) e mostra la barra `EDGE` di `drawPanelScroll`;
  - **cambio di voce senza animazione**: con le frecce sarebbe solo rumore. Il contenuto
    precedente resta finché arriva il nuovo; se tarda più di `LOADING_AFTER` si vedono il nome e
    "caricamento…" in `C_DIM` (come "File vuoto" e gli errori);
  - **larghezza**: predefinita `PREVIEW_W` (360), minima `PREVIEW_MIN` (220), al massimo
    `PREVIEW_MAX` (metà) della finestra. Il bordo con la lista si afferra come quelli delle
    colonne (fascia `COL_GRIP` verso il pannello, `GAP_XS` verso la lista per non prendere la
    barra di scorrimento): cursore ↔, separatore in `C_SEL_EDGE` mentre lo si trascina, Esc torna
    a prima, doppio clic torna a `PREVIEW_W`; si salva al rilascio (`anteprima_larghezza`);
  - **altezza** (in basso), con una misura sua, così ognuna delle due posizioni ritrova la sua:
    predefinita `PREVIEW_H` (280), minima `PREVIEW_HMIN` (140), al massimo `PREVIEW_MAX` della
    finestra e quanto lascia alla lista l'intestazione con `PREVIEW_LIST_ROWS` (4) righe e le
    barre; sotto il minimo sparisce come a destra (avviso "troppo bassa"). Il bordo si afferra
    allo stesso modo (fascia `COL_GRIP` verso il pannello, `GAP_XS` verso la barra di stato),
    cursore ↕, stesso Esc e doppio clic (`PREVIEW_H`); si salva al rilascio (`anteprima_altezza`);
  - **finestra stretta**: il pannello tiene la larghezza scelta e cedono le colonne (prima
    Destinazione, poi Data e Dimensione, come sopra); il pannello si stringe solo quando le colonne
    sono tutte al minimo, e sotto `PREVIEW_MIN` sparisce, ma resta aperto e torna quando c'è
    spazio. Aprendolo senza spazio: avviso. Se il pannello cedesse per primo, ogni colonna
    stretta col mouse lo allargherebbe, e allargare una colonna sarebbe impossibile.
- **Barra laterale:** superficie, larghezza e bordo, nascosta, titolo di sezione, voce (fondo,
  pillola, spazio libero, barra d'uso) e scorrimento sono del motore, con le regole del DESIGN
  comune §7, "Barra laterale"; qui il contenuto di [z]f e ciò che è solo suo:
  - la sezione "Preferiti" ha il titolo in `C_DIM` (`C_TEXT` sotto il mouse) e una freccia ˅/› a destra; clic sul titolo: la sezione si chiude o si apre (ricordato);
    le voci stanno sotto il titolo rientrate di `SIDE_INDENT`, come le unità sotto Questo PC (lo
    sfondo di hover e selezione resta largo quanto la barra);
  - **preferiti col mouse**: il clic vale al rilascio, così una voce si trascina tra le altre
    (oltre la soglia di trascinamento di Windows): linea d'inserimento `C_SEL_EDGE` alta `EDGE`,
    la stessa di quando si rilasciano cartelle da fuori; Esc annulla. Cambia solo l'ordine, mai la
    cartella vera;
    - sotto il mouse la voce ha a destra, nella colonna delle frecce dei titoli, un cestino
      (`C_DIM`, `C_TEXT` sopra di esso con il fondo `C_HOVER_STRONG` e il cursore a manina, in
      dissolvenza con l'hover; il fondo ha la sua, anche passando dalla voce al cestino; lo stesso
      il fondo del glifo "unità scollegata" sotto il mouse);
    - **conferma sul posto, niente dialoghi** (quella del motore, DESIGN comune §7, con le sue regole
      per annullarla): il primo clic lo fa diventare `C_ERR` con "Togli?" accanto; il secondo, sul
      cestino o su "Togli?" (manina e tooltip anche lì), toglie la voce (avviso "Tolta dai
      preferiti"). Canc con "Togli?" acceso toglie solo la domanda: non arriva alla lista, dove
      manderebbe nel Cestino i file selezionati;
  - voci con icona e nome; le unità hanno lo spazio libero a destra in `C_DIM` e la barra d'uso
    sotto; un nome che non ci sta perde le lettere prima di " (C:)" (sezione 4);
  - **file tra i preferiti**: "Aggiungi ai preferiti" anche nel menu di un file della lista (non
    dentro uno zip né in Questo PC), o trascinandolo tra i preferiti; avvisi al maschile ("Aggiunto
    ai preferiti", "Tolto dai preferiti"). La voce ha l'icona del file com'è nella lista e il nome
    del file con l'estensione;
    - clic: lo apre con la sua app, come il doppio clic nella lista; clic centrale o Ctrl+clic: la
      cartella che lo contiene in una nuova scheda in background, con il file selezionato ("nuova
      scheda" vuol dire la stessa cosa ovunque);
    - menu: Apri, **Apri percorso file** (la stessa cartella nella scheda attuale, come per un
      collegamento), Sposta su e giù, Togli dai preferiti; niente "Apri in nuova scheda". Tooltip:
      il percorso e "Clic: apri · clic centrale: la sua cartella in nuova scheda";
    - un file che non c'è più dà l'avviso come una cartella ("Percorso non trovato: …"); su una rete
      spenta lo dice il glifo. Mentre il clic aspetta, nella colonna del glifo c'è l'anello, con o
      senza glifo (la rete appena caduta non l'ha ancora), dopo `LOADING_AFTER` come "caricamento…"
      di una cartella, così un file che si apre subito non lampeggia;
    - un file diventato cartella si corregge e si apre come cartella; se intanto si è andati altrove
      si resta lì e l'avviso lo dice ("Il preferito … ora è una cartella: si apre con un altro
      clic");
    - trascinando sui preferiti, ciò che non si aggiunge (sparito, rete) lo dice l'avviso d'errore
      col primo scartato, il motivo e quanti altri ("Impossibile aggiungere ai preferiti note.txt:
      percorso non trovato (codice 2) (e altri 2)"; con una parte aggiunta "Aggiunta ai preferiti;
      resta fuori …"; un errore senza un testo suo, "non si legge" col codice);
    - un preferito nascosto (file o cartella) ha l'icona attenuata come nella lista;
    - uno zip si apre come una cartella (clic, nuova scheda, "Vai a"), ma è un file per l'icona, gli
      avvisi al maschile (anche con Ctrl+D a zip aperto) e i file trascinati, che non riceve; "Vai
      a" non elenca i preferiti-file. I file trascinati da uno zip aperto in [z]f (copie temporanee)
      non si rilasciano tra i preferiti;
  - dopo i preferiti, a `GAP_L`, "Questo PC" (icona della shell) come nodo dell'albero, con le
    unità sotto rientrate di `SIDE_INDENT`. Ha a destra la
    freccia ˅/› dei titoli (`C_FAINT`, `C_DIM` sotto il mouse): clic sulla freccia, il ramo delle
    unità si chiude o si apre (ricordato); clic sul resto della voce, ci va. È evidenziata quando
    è aperta; a ramo chiuso porta la pillola `C_SEL_EDGE_PARENT` se la cartella aperta è su
    un'unità. Non riceve file trascinati. Menu (anche col tasto destro sulla freccia): Apri, Apri
    in nuova scheda, Connetti unità di rete…, Aggiungi percorso di rete…, Proprietà;
  - preferiti vuoti: una riga con la scorciatoia che li aggiunge, in `C_DIM`;
  - unità di rete: il nome della condivisione, come in Windows ("Condivisione (G:)", o quello dato
    dall'utente), non l'etichetta del disco sul server; `\\server\condivisione` nel tooltip
    ("Percorso di rete"). Nel loro menu, prima di Proprietà, "Disconnetti";
  - unità di rete e ottiche, percorsi di rete e preferiti su di loro arrivano dopo le voci locali,
    una alla volta: intanto hanno il nome generico ("Unità di rete (G:)", senza spazio né barra
    d'uso) o quello della lettura precedente. Niente "caricamento…": la voce c'è già e si completa;
  - **voci non raggiungibili**: un'unità o un percorso di rete che non si apre (server spento,
    credenziali rifiutate), un preferito lì sopra o su una lettera che non c'è più hanno nella
    colonna delle frecce dei titoli il glifo "unità scollegata" (`IC_OFFLINE`, DisconnectDrive) in
    `C_ERR`, al posto dello spazio libero e della barra d'uso;
    - in un preferito sotto il mouse il glifo resta fermo e il cestino entra alla sua sinistra, a
      `GAP_M`, con la stessa dissolvenza (il nome si accorcia di una colonna in più): si vedono
      tutti e due, e niente si sposta sotto il mouse, così il clic arrivato sul glifo apre il suo
      menu anche mentre il cestino entra;
    - il posto del cestino si decide quando il mouse entra nella voce: se il glifo, o l'anello di un
      preferito-file che si apre, arriva dopo, va lui alla sinistra del cestino (e di "Togli?", che
      resta accanto al cestino), e torna nella colonna quando il cestino è uscito;
    - il tooltip della voce ha in testa "Stato" col motivo ("scollegato: il server non risponde",
      "non raggiungibile: il server non accetta le credenziali", "non raggiungibile: condivisione
      non trovata", "scollegato: l'unità Q: non c'è") e in fondo "Clic: riprova";
    - aprendo la voce (o una cartella lì dentro) senza riuscirci, nessun avviso: lo dice la voce.
      L'avviso resta se la voce non si vede (barra nascosta, sezione chiusa, riga fuori dalla parte
      scorsa della barra) o se l'errore riguarda solo quella cartella ("Percorso non trovato" su G:
      si dice anche se G: ha il glifo; non su una lettera che non c'è, dove ogni errore viene da
      lì);
    - una cartella che si apre toglie il glifo dalle voci che la contengono e dai preferiti sulla
      stessa unità o condivisione. Se la rete cade con una cartella lì dentro aperta, la rilettura
      che non riesce lascia la lista com'è (la cartella non è sparita) e lo dice la voce; F5
      riprova;
  - **il glifo si clicca**: cursore a manina e, sotto il mouse, il fondo `C_HOVER_STRONG` del
    cestino; tooltip "Ricollega o togli" con lo stato e "Clic: scegli". Il doppio clic sul glifo
    conta come un clic;
    - il clic apre sotto il glifo (se sotto non ci sta, sopra la riga: mai sul glifo, dove cadrebbe
      il secondo clic di un doppio clic) un menu: "Ricollega…" (non per una lettera che non c'è) e
      il "togli" della voce, lo stesso del menu col tasto destro e del titolo del tooltip quando non
      c'è niente da ricollegare (`sideRemove`): "Togli dai preferiti", "Disconnetti" (unità di
      rete), "Elimina percorso di rete";
    - "Elimina percorso di rete" lo mette nel Cestino e si annulla con Ctrl+Z (avviso "Percorso di
      rete nel Cestino"); se il Cestino non c'è, la shell chiede se eliminarlo per sempre e l'avviso
      è "Percorso di rete eliminato definitivamente": la parola dice da sola che Ctrl+Z non lo
      rimette. Ctrl+Z e Ctrl+Y di un percorso di rete aggiornano subito la barra;
    - "Ricollega…" è anche nel menu col tasto destro della voce. Mentre un'operazione di rete è in
      corso (ricollega, connetti, disconnetti) "Ricollega…", "Connetti unità di rete…" e
      "Disconnetti" sono spente;
    - mentre ricollega, al posto del glifo l'anello di `drawSpinner` (almeno un giro; senza
      animazioni, solo finché lavora); se Windows chiede le credenziali è la sua finestra;
    - riuscito, il glifo sparisce subito e la voce si apre se la scheda è ancora nella cartella in
      cui era al clic, altrimenti si resta lì e l'avviso dice "Unità G: ricollegata" o "Condivisione
      `\\server\condivisione` ricollegata" ("Avvisi": l'esito di un lavoro non porta via); un
      preferito-file invece si apre con la sua app anche se intanto si è andati altrove (un'app non
      porta via dalla cartella);
    - fallito, l'avviso con il motivo e la condivisione (è un'azione chiesta: si dice anche se la
      voce mostra già il glifo); annullato nella finestra di Windows, niente;
    - un menu della barra agisce sulla voce per cui si è aperto anche se intanto la barra è stata
      riletta (una lettera in più sposta le altre); se la voce non c'è più, l'avviso "La voce non è
      più nella barra laterale";
  - **percorsi di rete** di Windows (una condivisione senza lettera, da "Aggiungi un percorso di
    rete"): dopo le unità, sotto Questo PC. Icona di cartella (quella di Windows, senza chiederla
    alla rete), il nome dato in Windows, spazio libero e barra d'uso
    come le unità quando arrivano; la pillola come le unità, sulla voce che contiene la cartella
    aperta. Tooltip: Tipo "Percorso di rete", `\\server\condivisione`, spazio. Menu: Apri, Apri in
    nuova scheda, Elimina percorso di rete, Proprietà. In "Questo PC" nella lista hanno il tipo
    "Percorso di rete";
  - arriva in fondo alla finestra, con il bordo `C_LINE` per tutta l'altezza, e resta tutta per
    le sue voci;
  - **larghezza**: predefinita `SIDE_W` (210), minima `SIDE_MIN` (150), al massimo `SIDE_MAX`
    della finestra. Il bordo si afferra come quello dell'anteprima e delle colonne (fascia
    `COL_GRIP` per lato, per tutta l'altezza): cursore ↔, bordo in `C_SEL_EDGE` mentre lo si
    trascina, Esc torna a prima, doppio clic torna a `SIDE_W`; si salva al rilascio
    (`barra_laterale_larghezza`). Una barra più larga toglie spazio prima all'anteprima.
- **Barra di stato** (sotto la lista, tra barra laterale e anteprima, o sopra l'anteprima in basso):
  - a sinistra il **campo del filtro** (`docs/core/DESIGN.md` §7, "La tabella"): "+" nel numero
    quando la cartella dell'anteprima è letta in parte; in una cartella vuota niente suggerimento;
  - all'estremo destro, prima del bordo dell'anteprima, il **controllo della vista**: icona della vista (BulletedList, List,
    ViewAll) in `C_FAINT` e nome ("Dettagli", "Elenco", "Icone") in `C_DIM`, largo sempre
    quanto il nome di vista più largo (`barViewW`, come nella banda dell'anteprima): cambiando
    vista non si sposta niente, il nome finisce dove finiscono le colonne e con l'anteprima in
    basso le parti delle due barre stanno una sopra l'altra. Sotto il mouse, e finché
    il suo menu è aperto, fondo `C_HOVER` arrotondato `R_S` come i pulsanti della riga del
    percorso. Clic: menu delle viste, sopra il controllo e allineato al suo bordo destro (Icone
    grandi, medie, piccole, Elenco, Dettagli con le scorciatoie: dalla più grande alla più
    piccola, così Dettagli è accanto al controllo; la vista attuale col segno di spunta). La rotellina sopra il controllo cambia lo zoom come Ctrl+rotellina. Nessuna
    percentuale: lo zoom si vede dalla lista;
  - prima, a `GAP_M`, una barretta verticale 1 px `C_LINE` alta quanto il campo del filtro meno
    `GAP_XS` per parte; poi, a `GAP_L`, i contatori di cartelle e file (con le icone, della vista:
    rispettano il filtro) e, prima, la selezione in `C_ACCENT` ("3 selezionati  12 KB   ·   ");
  - dopo il filtro, a `GAP_L`, avvisi e "caricamento…", che finiscono in "…" a `GAP_L` dalla
    parte destra.
- **Barra dei tempi** (opzione "Barra dei tempi", `barra_tempi`, spenta di solito): sopra la barra
  di stato, alta una riga, stessa larghezza; i tempi misurati in `C_DIM` da `PAD_X`, con il
  tooltip che li spiega. Accesa, la lista si accorcia di una riga; l'anteprima no.
- **Avvisi** di [z]f (le regole comuni in `docs/core/DESIGN.md` §7, "Avvisi"):
  - **l'esito di un lavoro non porta via da dove si è andati nel frattempo:** un lavoro il cui esito
    apre una cartella (uno zip dentro uno zip estratto, una voce di rete ricollegata) la apre solo se
    si è ancora nella scheda e nella cartella da cui lo si è chiesto (`hereNow`, `stillAt`);
    altrimenti si resta dove si è. Chiesto mentre un'altra cartella si stava aprendo, si è ancora lì
    finché quella si sta aprendo, o se non si apre; non se si è aperta;
    - allo stesso modo la **copia nella stessa cartella** ("nome (2)", un nome che l'utente non ha
      scelto) porta il cursore sulla copia solo se intanto lì non si è cambiato cursore o selezione
      (`selMark`), e la cartella riaperta durante la copia (un clic sul suo preferito) conta come
      cursore cambiato: la copia non lo prende (il cursore è dell'utente, e dopo una navigazione una
      copia non lo porta via);
    - se la copia c'è ma un filtro o un gruppo chiuso la nasconde, un avviso col suo nome e il
      motivo ("Copia creata: note (6).txt, nascosta dal filtro", "…, in un gruppo chiuso"), anche
      quando il cursore non ci va perché nella stessa lista si è cambiata selezione: si sa sempre
      dov'è la copia. Una copia solo fuori dalla parte visibile della lista non ha avviso: si trova
      scorrendo;
  - **annulla e ripeti** danno sempre un avviso, perché possono agire in un'altra cartella: cosa
    e dove ("Annullato lo spostamento: 3 elementi di nuovo in Download", "Annullata la copia di
    a.txt: nel Cestino", "Ripetuta la rinomina: di nuovo foto.jpg"). Se qualcosa non si è potuto
    fare, è un errore che dice cosa e perché, con il primo motivo e "(e altri N)":
    "Annullato lo spostamento solo in parte (2 su 3): a.txt non esiste più", "Impossibile
    annullare la copia: e.txt è stato modificato dopo". Se il motivo può passare (file in uso,
    Annulla nella finestra della shell, permessi) gli elementi restano da annullare e l'avviso
    finisce con "; si può riprovare";
  - un avviso che spiega un cambio di cartella ("La cartella è stata eliminata o spostata") resta
    anche dopo l'arrivo della cartella nuova; gli altri spariscono quando si cambia cartella,
    tranne quelli arrivati mentre la cartella nuova si stava aprendo (l'esito di un lavoro partito
    prima: dicono qualcosa di nuovo, non della cartella che si lascia);
  - un incolla o un rilascio nell'anteprima di una cartella ha l'esito sotto gli occhi: niente "N
    elementi copiati in …", come nella lista principale; resta l'avviso della copia nascosta dal
    filtro.
- **Menu contestuale** di [z]f (le regole comuni in `docs/core/DESIGN.md` §7, "Menu contestuale"):
  - si apre in un frame. Contiene solo le azioni essenziali; il menu completo della shell sta
    dietro "Altre opzioni…", sempre ultima voce dove esiste. Con l'opzione "Menu completo di
    Windows col tasto destro" (`menu_completo`) i ruoli si scambiano nella lista: il tasto destro
    apre il menu della shell, Shift+tasto destro il nostro; schede, barra laterale e percorso
    tengono sempre il nostro;
  - "Nuova cartella" e "Nuovo file" ci sono sia sullo sfondo sia sulle voci (in un gruppo loro,
    prima di Rinomina): valgono sempre per la cartella mostrata, e in una cartella piena non serve
    cercare uno spazio vuoto. "Nuovo file" (Ctrl+Shift+F) crea "Nuovo file.txt", vuoto, e parte in
    rinomina con selezionato "Nuovo file", come Nuova cartella. Con quella rinomina aperta
    Ctrl+Shift+F e Ctrl+Shift+N vanno alla casella e non creano niente: la tastiera è della casella,
    e la seconda voce nascerebbe confermando un nome non scelto;
  - **sul testo dell'anteprima** (tasto destro, anche con Shift, o tasto Menu con la tastiera nel
    testo, aperto sotto la prima riga): "Copia" (disattivata senza selezione) e "Seleziona tutto",
    come in ogni testo di Windows, con le scorciatoie Ctrl+C e Ctrl+A. Il tasto destro dà la
    tastiera all'anteprima e non tocca la selezione;
  - il menu completo della shell compare quando Windows l'ha costruito (200–450 ms): lo fa un
    thread suo e intanto l'interfaccia continua. Un clic o un tasto in quell'attesa lo annulla:
    l'utente è passato ad altro e un menu che compare dopo sarebbe una sorpresa;
  - Shift+Canc, Proprietà (di una o più voci, della cartella aperta, delle voci della barra
    laterale) e "Apri con…" passano dallo stesso thread: la finestra di Windows (conferma,
    Proprietà, Apri con) compare quando la shell è pronta (20.000 file: circa 3 s per la
    conferma; una condivisione lenta: quanto la rete) e l'interfaccia intanto continua. Un clic
    nell'attesa non la annulla: l'ha chiesta l'utente, ed è una finestra che aspetta. Se Windows
    non trova l'elemento la finestra non compare, e un avviso di errore dice cosa e perché
    ("Impossibile aprire le Proprietà di Condivisione (G:): percorso di rete non trovato (codice 53)");
  - **dialoghi Apri e Salva degli altri programmi** (`filedlg.cpp`, opzione `dialoghi`): non
    sono nostri e non si disegnano, ma entrano nella cartella aperta nell'ultima finestra di [z]f
    usata, appena si aprono e quando ci si torna dopo aver cambiato cartella in [z]f. Nessun avviso
    (è un'azione che si vede nel dialogo stesso); la scelta di una cartella non si tocca;
  - in "Questo PC": "Connetti unità di rete…" e "Aggiungi percorso di rete…" nel menu dello
    sfondo, "Disconnetti" su un'unità di rete. Il dialogo per connettere è quello di Windows (con
    la nostra finestra come proprietaria); dopo la connessione si apre l'unità. Anche la
    procedura per aggiungere un percorso di rete è quella di Windows, in una finestra a sé;
    quando la si chiude la barra laterale si rilegge e il percorso nuovo compare sotto Questo PC.
    I nomi delle due voci sono quelli di Windows;
  - **annulla e ripeti:** la voce dice cosa annulla ("Annulla spostamento", "Annulla nuova
    cartella"); senza niente da annullare è "Annulla", disattivata. Nel menu dello sfondo stanno
    subito dopo Incolla: "Annulla …" sempre, "Ripeti …" solo quando c'è.
- **Launcher: l'icona nell'area di notifica e il suo menu** (`launcher.cpp`): i preferiti a portata
  di un clic anche senza una finestra di [z]f aperta.
  - **L'icona** (quella di [z]f, vicino all'orologio) la tiene un processo leggero a parte
    (`z-f.exe --icona`): solo l'icona, nessuna finestra, niente Direct3D. Ce n'è una sola (un secondo
    avvio esce subito). Il tooltip è "[z]f". Un clic, col tasto sinistro o col destro, apre il menu;
    un clic mentre il menu sta partendo non ne apre un secondo. Se Explorer si riavvia l'icona
    ricompare da sola; se all'accesso a Windows l'area di notifica non è ancora pronta, riprova ogni
    `ICON_RETRY_MS`, al massimo `ICON_RETRY_MAX` volte, poi il processo esce.
  - **Si accende** solo con l'opzione "Icona di [z]f all'avvio di Windows" (spenta di predefinito,
    nella sezione Avvio e aggiornamenti del pannello delle opzioni, sopra): accenderla scrive la voce
    `Run` di Windows e avvia subito l'icona, spegnerla toglie la voce e l'icona. "Chiudi" nel menu
    toglie solo l'icona, fino al prossimo accesso. Per ora l'opzione c'è solo nella build di prova:
    nella versione pubblicata la riga manca.
  - **L'interruttore** è come quello di "[z]f al posto di Explorer": la scrittura è su un thread,
    l'esito è un avviso ("Icona di [z]f accesa a ogni avvio di Windows", "Icona di [z]f tolta
    dall'avvio di Windows"; se l'icona non compare, "Icona di [z]f non partita", con la voce già
    scritta), un secondo clic mentre lavora dà "Modifica del registro in corso".
  - **Stati a metà:** se la voce c'è ma con un altro eseguibile (un [z]f spostato, una copia)
    l'interruttore è spento e la spiegazione, in `C_ACCENT`, dice che un clic la assegna a questo. In
    `z-f-dev` scrive una chiave di prova che Windows non legge, e la spiegazione, sempre in `C_ACCENT`,
    lo dice.
  - **Il menu** è il nostro: pannello `C_MENU` come il menu contestuale (voci alte una riga, voce
    attiva `C_SEL` in dissolvenza, separatori `C_LINE`, ombra e contorno di `drawPanel`), ma in una
    finestra senza cornice vicino all'icona, dentro l'area di lavoro dello schermo (a destra e sotto
    il punto del clic, se non ci sta dall'altra parte; le voci che non ci stanno scorrono). Si chiude
    con Esc, un clic fuori o la perdita del fuoco; frecce, Invio e mouse come nel menu contestuale.
  - **Compare già disegnato**, senza l'entrata in dissolvenza del pannello (è la finestra a comparire),
    con gli angoli arrotondati di Windows 11.
  - **Le voci:** i preferiti nell'ordine della barra laterale, con l'icona e il nome che hanno lì;
    poi un separatore, le voci fisse **Nuova finestra** e **Opzioni…**, un altro separatore e
    **Chiudi**, che toglie e sta in un gruppo suo come le altre azioni che tolgono (`docs/core/DESIGN.md`
    §7, "Menu contestuale"); testi come in §9, "…" perché apre altra interfaccia.
    - una cartella si apre come una cartella aperta da fuori ("Più finestre": la finestra di [z]f più
      in alto; con [z]f spento, una finestra nuova); un file con la sua app, come il clic sulla barra
      laterale; se il file non c'è, l'avviso d'errore di sempre compare nella finestra di [z]f che si
      apre al suo posto (mai un dialogo); un errore della shell lo dice Windows da sé;
    - **Nuova finestra** apre una finestra di [z]f come Ctrl+N; **Opzioni…** una finestra con il
      pannello delle opzioni aperto; **Chiudi** toglie solo l'icona, le finestre di [z]f restano.
  - **[z]f spento:** il clic avvia [z]f in sola modalità menu: nessuna finestra, solo il menu, con
    WARP (nessun driver della GPU: il menu è piccolo). Il processo finisce quando il menu si chiude;
    con una scelta che apre una finestra avvia prima un [z]f normale (con il suo avvio grafico, il
    mutex e `schede.txt`) e finisce, senza diventare lui il processo principale. Con [z]f acceso il
    menu lo disegna il processo che c'è, in una finestra in più sua.
  - **Il menu è piatto**: niente cartelle di preferiti né sottomenu.
- **Pannello delle opzioni** di [z]f (il pannello in `docs/core/DESIGN.md` §7):
  - sezioni: Aspetto (tema, dimensione del testo, carattere, animazioni), Finestra (barra laterale,
    anteprima, sua posizione, carattere dell'anteprima, "Anteprima formattata", "Un profilo si apre"), Integrazione con Windows ("[z]f al posto
    di Explorer", "Una finestra per ogni cartella aperta da fuori", menu completo, dialoghi), File
    ("Annullamento anche dopo il riavvio", dimensione delle cartelle, "Estensioni dei file nei
    nomi"), Avvio e aggiornamenti
    ("Schede riaperte all'avvio", "Icona di [z]f all'avvio di Windows",
    "Aggiornamenti automatici" con l'ora dell'ultimo controllo nella
    spiegazione, "Versioni beta"), Scorciatoie e, dopo tutto il resto, Diagnostica ("Barra dei
    tempi"), che serve a chi misura. Scrivendo nella ricerca restano solo le Scorciatoie;
- **Trascinamento dei file** (`drag.cpp`):
  - la destinazione sotto il mouse prende l'hover del suo elemento (`C_HOVER`, in dissolvenza) e un
    bordo 1 px `C_SEL_EDGE` arrotondato `R_S`; lo spazio vuoto della lista (la cartella aperta) ha
    solo il bordo, attorno a tutta la lista;
  - tra i preferiti, una **linea d'inserimento**: pillola alta `EDGE` in `C_SEL_EDGE`, larga come le
    voci; si inserisce nella fascia `DRAG_GAP` (un quarto) in alto o in basso di una voce, o sul
    titolo "Preferiti" (in fondo); al centro della voce si rilascia nella cartella (un preferito-file,
    anche uno zip, non riceve niente); si aggiungono cartelle e file, come dal menu; le copie
    temporanee di file trascinati da uno zip non si rilasciano;
  - l'azione si scrive accanto al cursore con le parole di Windows ("Sposta in %1", "Copia in %1",
    "Crea collegamento in %1", "Aggiungi ai preferiti"), sotto l'immagine trascinata di Windows. Se
    la sorgente non la mostra, la scriviamo noi in un pannello come il tooltip;
  - l'immagine trascinata da [z]f è quella della shell (le miniature delle voci); da 500 voci in su,
    dove la shell impiegherebbe mezzo secondo a prepararla, è l'icona grande del primo elemento;
  - dove non si può rilasciare: niente evidenziazione, cursore di divieto;
  - fermi `DRAG_SPRING` (500 ms) su una scheda, la scheda si apre; vicino ai bordi la lista scorre
    (`DRAG_SCROLL` righe a passo);
  - **con più riquadri** la destinazione è la voce, lo spazio vuoto della lista, il segmento del
    percorso, la scheda o l'anteprima del riquadro sotto il mouse, non solo di quello attivo: stesse
    regole, stesso aspetto (in un riquadro non attivo il fondo `C_HOVER` della voce non è in
    dissolvenza, e il bordo è lo stesso), la lista scorre e la scheda si apre dove si è. Il riquadro
    attivo non cambia; stessa cartella da cui vengono i file: niente, come sempre;
  - col tasto destro, al rilascio, il menu Copia qui / Sposta qui / Crea collegamento qui / Annulla,
    con la voce che farebbe un trascinamento normale già evidenziata.
- **Pannello F12** (DESIGN comune §7): in [z]f sta tra la riga del percorso e le barre in fondo
  della lista; con l'anteprima in basso, quelle dell'anteprima, sopra la quale si stende.
- **"Vai a"** (Ctrl+P · Ctrl+G · clic sul percorso vuoto, `goto.cpp`): pannello sovrapposto (`drawPanel`,
  `R_M`, compare come il menu) centrato in orizzontale, appena sotto la riga del percorso, largo
  al massimo `GOTO_W` (600). Il resto della finestra non si attenua: è un'azione rapida, come un menu.
  - in alto una casella di testo (`TextField`, `drawField`) a `GAP_M` dai bordi; vuota mostra
    "Vai a una cartella…" in `C_FAINT`;
  - sotto, le voci come quelle di un menu di elenco (`drawPanelItem`): alte una riga, icona della
    cartella o dell'unità, voce attiva `C_SEL`; al massimo `GOTO_ROWS` (12) visibili, poi si scorre
    con la barra `EDGE` (`drawPanelScroll`). Il pannello è alto quanto le voci;
  - ogni voce: il nome in `C_TEXT`, poi a `GAP_M` la cartella che lo contiene in `C_DIM` (`C_DIM_SEL` sulla voce attiva; il
    percorso intero se il nome mostrato non è quello della cartella, come "Documenti"). Il nome
    prende al massimo `GOTO_NAME_MAX` (60%) dello spazio. Nascoste in `C_FAINT`;
  - **lettere trovate in `C_ACCENT`** (il colore del filtro), nel nome o nel percorso
    (`drawTextMarked`). Solo le lettere trovate da una ricerca (qui e nelle scorciatoie delle
    opzioni) cambiano colore dentro un testo;
  - senza voci una riga in `C_DIM`: "Nessuna cartella", "caricamento…" (dopo `LOADING_AFTER`),
    "Impossibile leggere la cartella";
  - campo vuoto: le cartelle recenti, dalla più usata e recente;
  - **file e comandi** (come Esegui di Windows): se il testo è un file (con i parametri, anche tra
    virgolette) o un comando (`notepad`, `cmd /k dir`), in cima compare una riga `Esegui:` col comando
    intero in `C_DIM` (`C_DIM_SEL` se attiva) e l'icona del file. È la voce attiva, quindi Invio la
    lancia (Ctrl+Invio, clic e clic centrale uguale: non aprono una nuova scheda); ↓ passa alle
    cartelle, Tab sulla riga non fa niente. Una cartella resta una navigazione;
  - con la riga `Esegui:` non c'è la voce che ripete il testo scritto come percorso (icona di una
    cartella su un file) e nemmeno le note "Impossibile leggere la cartella" o "caricamento…": la
    lista ha una voce. Senza, per un testo che non esiste, resta quella voce e Invio dà l'avviso
    "Percorso non trovato";
  - la riga compare un istante dopo il tasto (la verifica va su un thread) e sparisce se il testo
    cambia e non è più un comando. Se nel frattempo si è già scelta un'altra voce, resta quella;
  - i nomi senza percorso si cercano nella cartella aperta, poi nel PATH e tra i programmi registrati;
    con un percorso il file deve esistere com'è scritto. Il programma parte con la cartella aperta come
    cartella di lavoro (in Questo PC e negli zip, con il profilo dell'utente);
  - un errore è un avviso nella barra di stato, con il perché. Tooltip: programma, parametri, cartella
    di lavoro;
  - **dal percorso** (clic sullo spazio vuoto della barra del percorso, Ctrl+L, F4): si apre con
    il percorso della cartella aperta e "\" in fondo, tutto selezionato, quindi la cartella stessa
    e le sue sottocartelle. Scrivendo si sostituisce (ricerca su tutto); Fine o un clic per
    continuare il percorso. Con il pannello già aperto queste scorciatoie rimettono il percorso;
    in Questo PC il campo resta vuoto. È l'unico modo di scrivere un percorso: niente casella
    nella barra;
  - tastiera: ↑ ↓ PagSu PagGiù muovono la voce attiva, il resto va alla casella; Invio apre,
    Ctrl+Invio apre in una nuova scheda in background, Tab completa con la voce attiva e ne mostra
    le sottocartelle, Esc prima svuota il testo e poi chiude;
  - mouse: la voce sotto il mouse diventa attiva; clic apre, clic centrale o Ctrl+clic in una
    nuova scheda; clic fuori chiude e basta, come i menu; tooltip con il percorso completo.
- **Icona dell'applicazione** (`app\z-f\z-f.ico`, risorsa di `app\z-f\z-f.rc`): "[f]", nel DESIGN
  comune (`docs/core/DESIGN.md` §7, "Icona dell'applicazione": disegno, misure, come si rigenera con
  `python strumenti\icona.py z-f`).

---

## 8. Interazione

Mouse e tastiera di base e i tooltip in `docs/core/DESIGN.md` §8; qui i gesti e i tasti di [z]f.

### Mouse
| Gesto | Significato, ovunque |
|---|---|
| doppio clic | apre; una cartella nell'anteprima in una nuova scheda in background |
| clic sulla destinazione di un collegamento | la cartella che la contiene, con la destinazione selezionata |
| clic centrale | apre in una nuova scheda in background; su una scheda la chiude; con un menu o "Vai a" aperti li chiude e basta |
| Ctrl+clic | nella lista alterna la selezione; su un preferito apre in nuova scheda (un file: la sua cartella, col file selezionato) |
| Shift+tasto destro | il menu completo della shell (con "Menu completo di Windows": il nostro) |
| trascina da icona o nome di una voce selezionata | sposta sulla stessa unità, altrimenti copia; Ctrl copia, Shift sposta, Alt collega |
| trascina da un altro punto della lista (anche dal nome di una voce non selezionata) | rettangolo di selezione; Ctrl alterna, Shift aggiunge |
| trascina un bordo nell'intestazione | larghezza della colonna; doppio clic: adatta al contenuto |
| tasto destro sull'intestazione | il menu delle colonne: quali si vedono, "Raggruppa per…" |
| clic sull'imbuto accanto al titolo di una colonna | il menu del filtro della colonna, con i valori presenti |
| clic sull'intestazione di un gruppo | chiude o apre il gruppo |
| clic sul quadratino di un nodo (o su "… N voci") nell'anteprima di un JSON o XML | chiude o apre l'oggetto, l'array o l'elemento |
| trascina nel testo dell'anteprima | seleziona i caratteri (oltre il bordo alto o basso il testo scorre; nel Markdown letto, oltre il bordo sinistro o destro di una tabella più larga del pannello, la tabella scorre di lato); doppio clic la parola, triplo clic la riga (nel Markdown letto il paragrafo), Shift+clic allunga la selezione; il clic dà la tastiera all'anteprima |
| trascina il bordo della barra laterale o dell'anteprima | larghezza del pannello (altezza dell'anteprima in basso); doppio clic: predefinita |
| trascina il bordo tra due riquadri | le loro misure, fino al minimo di ognuno; doppio clic: metà e metà |
| clic (anche destro, centrale o laterale) in un riquadro non attivo | lo rende attivo, e il clic vale lì |
| clic su ˅ accanto a ◨ | posizione dell'anteprima: a destra o in basso |
| clic sul pulsante dei profili (dopo ⚙) | la tendina dei profili: apri, salva, elimina, "Crea profilo…" |
| trascina una scheda | la riordina, la porta nella fila di un altro riquadro, su una guida di lato divide un riquadro da quel lato (su "sposta qui" la porta in quel riquadro), fuori dalla finestra la apre in una finestra nuova; Esc annulla |
| trascina un preferito | lo sposta tra gli altri preferiti (solo l'ordine); Esc annulla |
| cestino a destra di un preferito | primo clic: "Togli?"; secondo clic, sul cestino o su "Togli?": lo toglie dai preferiti |
| trascina col tasto destro | al rilascio, un menu chiede cosa fare |
| Ctrl+rotellina | zoom della lista: Dettagli, Elenco, Icone da 20 a 100% (solo la lista; il testo con Ctrl +/−); sopra l'anteprima di una cartella, la vista dell'anteprima |
| rotellina orizzontale, Maiusc+rotellina | sopra una tabella del Markdown letto più larga del pannello, la fa scorrere di lato (Maiusc+rotellina in giù: verso destra); altrove la rotellina orizzontale non fa niente e Maiusc+rotellina è la rotellina |
| tasti laterali; tasti Indietro/Avanti della tastiera; gesti del touchpad "Spostamento indietro/avanti" di Windows | indietro / avanti (sopra le opzioni e "Vai a": niente) |

### Tastiera
- **Eccezione alla scorciatoia per ogni comando:** il menu del filtro di una colonna si apre solo col mouse (l'imbuto
  nell'intestazione); da tastiera Esc toglie i filtri.
- **Esc toglie un livello alla volta:** scheda (anche solo premuta), rettangolo, colonna, bordo,
  preferito o cursore della barra di scorrimento trascinato (si torna a prima), conferma sul posto (cestino o profilo) → menu →
  modifica in corso → filtro per nome → filtri delle colonne → selezione → (nell'anteprima) la
  tastiera torna alla lista. Nel testo dell'anteprima: selezione del testo → la tastiera torna
  alla lista. Nei pannelli
  con una ricerca (opzioni, "Vai a"): prima svuota la ricerca, poi chiude.
- **Indietro e Avanti ritrovano la voce:** ogni passo della cronologia ricorda la voce sotto il
  cursore lasciando la cartella, e tornandoci il cursore è lì (e la lista scorre fino a lei), da
  qualunque salto si torni (Su, preferito, "Vai a", una cartella aperta). Se la voce non c'è più, il
  cursore è sulla prima.
- **Digitare filtra** la lista che ha la tastiera:
  la lista principale o l'anteprima di una cartella, ognuna col suo campo.
- **Tab** passa la tastiera tra la lista e l'anteprima di una cartella; la lista che ce l'ha
  mostra il cursore (Ctrl+Tab resta il cambio di scheda).
- **Il testo dell'anteprima** prende la tastiera col clic: Ctrl+C copia la selezione (com'è nel
  file: tabulazioni e a capo compresi; del Markdown letto il testo che si vede), Ctrl+A seleziona tutto il testo letto; gli altri tasti
  restano della lista (le frecce cambiano voce). Un clic nella lista ridà la tastiera alla lista
  e Ctrl+C copia di nuovo i file.
- **Durante una rinomina la tastiera resta alla casella:** il tasto destro, che lì non apre menu,
  non la passa al testo o all'anteprima; Invio, Esc e Ctrl+A restano della rinomina. Il clic
  altrove la conferma.

---

## 9. Testi

In `docs/core/DESIGN.md` §9.

---

## 10. Elementi previsti

Un elemento previsto si descrive qui prima di costruirlo, poi passa nella sezione 7. Ora non ce
n'è nessuno.
