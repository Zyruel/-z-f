# [z] — regole comuni di interfaccia e di design

Come sono fatte le app della suite [z] ([z]f, [z]t) e come devono continuare a essere fatte. Qui le regole
comuni; ciò che è di un'app è nel suo DESIGN (`docs/z-f/DESIGN.md` per [z]f, `docs/z-t/DESIGN.md` per
[z]t), con gli stessi numeri di paragrafo. Ogni elemento nuovo si costruisce con i
componenti, i colori, le misure e i comportamenti che ci sono già; si inventa solo per un elemento
davvero nuovo, e lo si aggiunge qui.

I valori stanno in `core/theme.h`, con un nome per ognuno; questo file dice quando usarli. Se i due
non coincidono, si corregge uno dei due nello stesso momento.

---

## 1. Principi

1. **Leggerezza.** Niente framework, dipendenze o processi in più. Ogni byte e ogni millisecondo
   all'avvio va giustificato.
2. **Prestazioni misurate, non presunte.** Ogni operazione importante ha un tempo misurato (barra
   di stato, F12, `z-f-log.txt`). Un cambiamento che peggiora un tempo si discute prima di tenerlo.
3. **Il thread dell'interfaccia non tocca mai il disco** e non aspetta niente di lento (shell, rete,
   unità): tutto ciò che può bloccare va su un thread, l'interfaccia mostra quello che ha.
4. **Zero CPU a riposo.** Si ridisegna solo dopo un input o finché qualcosa si muove.
5. **Pulizia.** Poco testo, poche linee, nessuna decorazione senza funzione: un elemento che non
   aiuta a capire o a fare qualcosa non c'è.
6. **Coerenza.** Lo stesso concetto ha sempre lo stesso aspetto, nome e scorciatoia.
7. **Mai interrompere.** Niente finestre di dialogo nostre né conferme: si agisce e si avvisa nella
   barra di stato. Anche chiudere non chiede niente: con un'operazione sui file in corso la
   finestra sparisce subito e il processo esce a operazione finita. Eccezioni:
   - le conferme della shell di Windows (per esempio l'eliminazione definitiva);
   - la conferma sul posto, che non è una finestra: il secondo gesto sull'elemento stesso (§7);
   - se Direct3D non parte all'avvio, un `MessageBox` (non c'è altro modo);
   - solo nella build di prova, lo stato di una finestra usato da un thread di lavoro: un
     `MessageBox` non in primo piano sulle altre app, poi [z]f si chiude (`winStateMissing`,
     `base.h`). È un errore di programmazione, da un thread che non può dare un avviso.

---

## 2. Colori

Due temi, **scuro** e **chiaro**, più **Come Windows** (il predefinito), che segue la modalità delle
app di Windows e cambia con lei, senza riavviare. Il tema si sceglie nelle opzioni (Aspetto, "Tema")
e cambia tutto subito, anche la cornice e il menu completo di Windows.

- Solo i colori di `theme.h`: un colore nuovo entra nella tabella `ZF_COLORS`, con un nome che dice
  a cosa serve e **i due valori**, scuro e chiaro.
- Il chiaro tiene i rapporti di contrasto dello scuro: lo sfondo della lista è il più chiaro, le
  barre un po' più scure; gli stati del mouse (`C_HOVER`, `C_HOVER_STRONG`, `C_HOVER_PANEL`) sono
  nero trasparente, così si vedono uguali su sfondo, barre e barra laterale.
- I contrasti scritti qui sotto sono del tema scuro.

| Nome | Uso |
|---|---|
| `C_INPUT` | fondo delle caselle di testo |
| `C_TABBAR` | barra delle schede, barra laterale (contorno, più scuro dello sfondo) |
| `C_BG` | sfondo della lista |
| `C_HEADER` | intestazione delle colonne |
| `C_BAR` | barra del percorso, barra di stato, scheda attiva |
| `C_MENU` | menu, tooltip, pannelli sovrapposti |
| `C_LINE` | separatori e bordi, sempre 1 px |
| `C_SHADOW` | ombra dei pannelli sovrapposti |
| `C_HOVER` | elemento sotto il mouse |
| `C_HOVER_STRONG` | sotto il mouse, su un controllo piccolo dentro un elemento già evidenziato (la × della scheda, la destinazione di un collegamento) |
| `C_HOVER_PANEL` | sotto il mouse nei pannelli sovrapposti: su `C_MENU` si vede quanto `C_HOVER` sullo sfondo (1,2:1); `C_HOVER` lì sarebbe invisibile (1,04:1) |
| `C_SEL` | selezionato; elemento corrente (cartella corrente nella barra laterale, voce attiva di un menu) |
| `C_SEL_HOVER` | selezionato e sotto il mouse |
| `C_SEL_EDGE` | cursore da tastiera |
| `C_SEL_TEXT` | testo selezionato in una casella di testo, e nel testo dell'anteprima che ha la tastiera (senza: `C_SEL`) |
| `C_MARQUEE` | fondo del rettangolo di selezione (`C_SEL_EDGE` trasparente) |
| `C_SCROLL` | barra di scorrimento, barra d'uso delle unità |
| `C_TEXT` | testo primario |
| `C_DIM` | testo secondario: date, dimensioni, etichette, scorciatoie; ogni testo da leggere che non è primario (spiegazioni, titoli di sezione, note dei tooltip, messaggi) |
| `C_DIM_SEL` | `C_DIM` sopra `C_SEL` (voce selezionata, voce attiva di un menu o di "Vai a"): lì `C_DIM` scende a 3,5:1 (2,9 su `C_SEL_HOVER`), questo è 5,4 e 4,4 |
| `C_FAINT` | voci disattivate, file nascosti, suggerimento a casella vuota ("Cerca…"): ciò che si può non leggere. Contrasto 2,5–3:1, sotto il minimo per il testo: mai per un testo che porta un'informazione |
| `C_ACCENT` | stato attivo, informazione, filtro, scheda attiva |
| `C_ERR` | errori, spazio su disco oltre il 90%, voci non raggiungibili della barra laterale |
| `C_FOLDER`, `C_FILE` | segnaposto delle icone |
| `C_ICON`, `C_ICON_HIDDEN` | icone e immagini come sono (bianco, che moltiplica la texture); file nascosti al 43% |
| `C_CLOSE`, `C_ON_CLOSE` | pulsante chiudi della finestra sotto il mouse: il rosso di Windows (#C42B1C), simbolo bianco |
| `C_KNOB_ON` | pallino di un interruttore acceso, sul fondo `C_ACCENT` |
| `C_SEL_EDGE_PARENT` | pillola dell'unità che contiene la cartella aperta (`C_SEL_EDGE` al 60%) |
| `C_ACCENT_60` | guida scelta di una scheda trascinata (`C_ACCENT` al 60%) |
| `C_GRAPH_2` | seconda serie di un grafico (scrittura, invio), sola linea sopra l'area `C_ACCENT`: un arancio, *Proposta* #FFA94D scuro, #B35A00 chiaro (sopra 3:1 su `C_INPUT` nei due temi, il minimo per una grafica) |
| `C_SYN_KEY`, `C_SYN_STRING`, `C_SYN_NUMBER`, `C_SYN_LITERAL` | sintassi nell'anteprima formattata: nel JSON chiave, stringa, numero, true/false/null; l'XML usa gli stessi (`docs/z-f/DESIGN.md` §7, "Pannello di anteprima"). Tutti sopra 4,5:1 nei due temi (il più vicino al minimo: il numero nel chiaro, 4,6:1) |
| `C_CODE` | fondo del codice nel Markdown letto (in linea e a blocchi) e delle righe alterne delle tabelle |

**Gerarchia del testo: si fa con il colore** (`C_TEXT` → `C_DIM` → `C_FAINT`), mai con la
dimensione o con il grassetto.

---

## 3. Misure

In pixel a scala 100%, nel codice con `px()`: moltiplica per la scala DPI e arrotonda per difetto,
così i bordi cadono su pixel interi.

- **Spaziature:** `GAP_XS` 2 · `GAP_S` 4 · `GAP_M` 8 · `GAP_L` 12 · `GAP_XL` 16. Un valore fuori
  scala va motivato.
- **Riga:** altezza del testo + `ROW_EXTRA` (9), arrotondata al pixel più vicino invece che per
  difetto (unica eccezione a `px()`): così le righe restano alte come sempre a 150%, 175% e 250%. È
  l'unità verticale di tutto:
  - righe della lista, voci di menu, voci della barra laterale, intestazione e barra di stato sono alte una riga;
  - la barra del percorso è alta `PATH_BAR` (1,45) righe, la barra delle schede `TAB_BAR` (1,35).
- **Margine orizzontale dei contenuti:** `PAD_X` (12).
- **Barre d'accento** (cursore, scheda attiva, barra d'uso): `EDGE` (2).
- **Linee e bordi:** 1 px, anche ad alta risoluzione.
- **Forme: angoli arrotondati come Windows 11** (linee guida Fluent, "Geometry in Windows 11"):
  - `R_M` (8): contenitori sovrapposti e di primo livello: menu, pannello delle opzioni, pannello F12, scheda attiva (solo gli angoli in alto);
  - `R_S` (4): elementi nella pagina: sfondo delle righe e delle voci, pulsanti, caselle di testo, campo del filtro; anche i tooltip, perché piccoli;
  - pillole (raggio = metà dell'altezza): interruttori, barre di scorrimento, barre d'uso, indicatore del cursore e della scheda attiva;
  - squadrati: i pulsanti di sistema (riduci, ingrandisci, chiudi), a filo come in Windows;
  - squadrato: il rettangolo di selezione, che segue il mouse e non è un elemento della pagina;
  - i rettangoli arrotondati li disegna lo shader (`rrect`: distanza dal bordo, 1 px di antialiasing), anche solo come contorno.
- **Pannelli sovrapposti** (menu, tooltip, pannello delle opzioni, pannello F12, "Vai a"): fondo
  `C_MENU`, bordo 1 px `C_LINE`, ombra spostata di `SHADOW_X`/`SHADOW_Y` (2, 3) in `C_SHADOW`. Li
  disegna tutti `drawPanel`; compaiono con `panelEnter` (§5).

---

## 4. Testo

- **Un solo carattere e una sola dimensione** in tutta l'interfaccia: Segoe UI, 13 px a scala
  100%. L'utente li cambia con Ctrl +/−, Ctrl+0, `impostazioni.txt` (Ctrl+rotellina è lo zoom della
  lista, non il testo). Le eccezioni di un'app sono nel suo DESIGN, §4.
- **Testo su più righe** (tooltip, testo nell'anteprima, spiegazioni delle opzioni): interlinea
  `LINE_GAP` (3); a capo dopo l'ultimo spazio che ci sta (`textLineEnd`); un percorso a capo anche
  dopo un `\` (i caratteri di rottura sono un parametro di `textLineEnd`, `L" \\"`; il tooltip di
  [z]f resta a capo solo dopo gli spazi).
- **ClearType** se Windows lo usa, altrimenti scala di grigi.
- **Testo troncato** con "…" alla fine; il testo completo nel tooltip (anche per le etichette delle
  opzioni, che finiscono a `GAP_M` dal loro controllo).
- **Allineamento:** numeri a destra (dimensioni), tutto il resto a sinistra.

---

## 5. Movimento

Le animazioni ci sono **solo con uno scopo**: dire da dove arriva una cosa, dove è andata, o che è
cambiata. Mai per decorazione, mai così lente da farsi aspettare.

- **Durata:** sotto i 150 ms. L'input funziona sempre, anche a metà animazione.
- **Due meccanismi soltanto:**
  - *avvicinamento esponenziale* (`approach`, costante di tempo `TAU_*`) per i valori che
    inseguono un obiettivo: hover, cursore, scorrimento, indicatore della scheda;
  - *durata fissa con ease-out* (`easeOut`, `DUR_*`) per ciò che compare: pannelli (`panelEnter`), icone.
- **Cosa compare:** dissolvenza più uno spostamento di `ENTER_DY` (4 px).
- **Cosa sparisce:** di colpo. Non si aspetta mai che una cosa se ne vada.
- **Dissolvenze leggere**: ciò che compare a video di colpo (un fondo sotto il mouse, un glifo, una
  voce che si accende) entra con una dissolvenza leggera, che attutisce l'apparizione:
  - solo con i meccanismi di sopra: ciò che segue mouse o cursore con `hoverFadeUpdate`/
    `hoverAlpha` (`TAU_HOVER_*`), ciò che compare con `easeOut` e un `DUR_*`; mai tempi o curve
    scritti sul posto, e una costante nuova entra in `theme.h` e nella tabella qui sotto;
  - costa solo i frame della dissolvenza (`A.animActive`), nessuno a riposo; ogni dissolvenza nuova
    si misura nel pannello F12;
  - l'input non la aspetta: il clic va a ciò che si vede in quell'istante;
  - solo per ciò che compare: un pannello o un glifo che sparisce va via di colpo; il fondo lasciato
    dal mouse esce come ogni hover (`TAU_HOVER_OUT`);
  - quando le voci di un elenco si rifanno (ricerca, rilettura) la voce attiva resta accesa
    (`hoverFadeMoved`) e non resta un fondo su un'altra voce;
  - con `animazioni=0` non c'è.
- **Salti lunghi:** niente animazione. Se il cursore deve fare più di una schermata e mezza, si
  sposta e basta.
- **Dopo una pausa** il primo frame avanza di un vsync, non del tempo trascorso, altrimenti le
  animazioni partirebbero già finite.
- **Tutto è disattivabile** con `animazioni=0`: i valori arrivano subito all'obiettivo.
- **Un'eccezione, l'anello di punti** (`drawSpinner`, `core/draw.cpp`): l'unica animazione continua.
  - solo mentre un lavoro è davvero in corso, e almeno per un giro (`SPIN_PERIOD`), così un lavoro
    breve non è un lampo;
  - solo dove l'utente guarda (il controllo degli aggiornamenti accanto alla versione);
  - `SPIN_DOTS` (8) punti tondi fermi su un cerchio: gira solo la luminosità (dal 100% della testa
    a `SPIN_MIN_ALPHA` della scia); niente glifi ruotati, che con l'atlante rasterizzato diritto si
    vedrebbero male;
  - con `animazioni=0` è fermo.

| Cosa | Valore |
|---|---|
| hover: entrata / uscita | τ 20 / 50 ms |
| cursore tra le righe | τ 24 ms |
| cartella nuova che entra | τ 35 ms, parte da 25% di opacità e 6 px più in basso |
| cambio di scheda | come la cartella nuova, da 55% di opacità |
| indicatore della scheda attiva | τ 30 ms |
| pallino dell'interruttore | τ 30 ms |
| scorrimento con la rotellina | τ 45 ms |
| menu / tooltip / icona | 90 / 80 / 110 ms |
| anello di punti: un giro | 900 ms, finché il lavoro è in corso e almeno un giro |

---

## 6. Stati di un elemento

Valgono per righe, voci della barra laterale, schede e voci di menu.

| Stato | Aspetto |
|---|---|
| normale | nessun fondo |
| sotto il mouse | `C_HOVER`, in dissolvenza; nei pannelli sovrapposti (fondo `C_MENU`) `C_HOVER_PANEL` |
| selezionato | `C_SEL`; sotto il mouse `C_SEL_HOVER`; il testo secondario (date, dimensioni) in `C_DIM_SEL` |
| corrente (cartella aperta, scheda attiva) | `C_SEL` nella barra laterale; per le schede fondo `C_BAR` e barra `C_ACCENT` in alto |
| cursore da tastiera | pillola verticale `PILL_W` a sinistra in `C_SEL_EDGE` (metà dell'altezza della riga), più un contorno 1 px arrotondato se l'elemento non è selezionato |
| disattivato | testo `C_FAINT`, nessun hover |
| nascosto (file) | testo `C_FAINT`, icona al 43% di opacità |
| in caricamento | "caricamento…" nella barra di stato, solo dopo `LOADING_AFTER` (150 ms) |

L'hover segue anche il contenuto che si sposta sotto il mouse fermo:
i posti di ogni app sono nel suo DESIGN, §6.

---

## 7. Componenti

Se serve un componente nuovo, prima si guarda se uno esistente basta con una piccola estensione.

- **Pulsanti a icona** (⚙, ▯, ← → ↑, ☆, ◨, pulsanti di sistema): quadrati o larghi `NAV_W` righe,
  icona centrata, hover come le voci. Disattivati in `C_FAINT` (← senza cronologia). Uno stato
  attivo si mostra col colore dell'icona (☆ piena in `C_ACCENT` se la cartella è tra i preferiti).
  - il doppio clic ripete il comando solo su ← → ↑ (due passi); su ⚙ ▯ ☆ ˅ ◨ e sul pulsante dei
    profili conta come un clic;
  - nel pannello delle opzioni il secondo clic conta come un clic, tranne sulla versione e
    sull'icona dell'aggiornamento (aprirebbero la pagina due volte) e su ‹ › dei selettori a due
    valori, posizione dell'anteprima e "Un profilo si apre" (riporterebbero il valore di prima);
  - se il primo clic chiude le opzioni (fuori, ×, Apri cartella), il secondo non va a ciò che c'è
    sotto; chiuse da tastiera (Esc, Ctrl+,) un doppio clic subito dopo vale com'è.
- **Icone:** dal font di icone di Windows (Segoe Fluent Icons, Segoe MDL2 Assets su Windows 10),
  scala di grigi, dimensione 1,15 × testo; codici in `text.cpp` (`IC_*`). Niente immagini nel
  programma. Le icone di file e cartelle restano quelle della shell.
  - **Icona grande della shell** (`iconBigForKey`, `drawIconBig`): `BIG_ICON` (32, al più 64 px alla
    scala), per l'intestazione di un pannello. Le chiavi sono quelle della riga; la shell la dà a
    48 px, quindi sopra i 48 px è un po' ingrandita (la vera icona jumbo di [z]f, `pvBigIcon`, è
    un'altra cosa: l'anteprima). Poche tessere che girano (una riga in cima all'atlante): serve per
    un'icona alla volta; finché non arriva dal thread non si disegna niente.
- **Avvisi** (`notice`, disegnati da `drawNotice` in `core/notice.h`): una riga a sinistra nella
  barra di stato.
  - informazione in `C_ACCENT` per 2,5 s, errore in `C_ERR` per 4 s;
  - un avviso può avere un'icona prima del testo (`IC_*`, per ciò che il font del testo non ha: lo
    scudo `IC_SHIELD` dei diritti di amministratore): larga quanto l'altezza del testo e centrata
    nella barra come le icone della barra di stato, dello stesso colore del testo, che la segue a
    `GAP_S`;
  - ogni azione che non ha un effetto visibile immediato dà un avviso ("Percorso copiato", "Aggiunta ai preferiti");
  - copiare negli appunti non riesce sempre (un altro programma li tiene aperti): l'esito arriva da
    un thread e l'avviso lo dà `clipSetNotice` (il testo è quello comune: "Impossibile copiare il
    percorso: gli appunti sono aperti da rdpclip.exe (codice 5)"), solo per l'ultima copia chiesta.
- **Conferma sul posto** (`confirm*`, `UI.confirm`, `core/draw.cpp`): niente finestre di dialogo
  (§1, "Mai interrompere"). Il primo gesto cambia l'elemento in una domanda in `C_ERR` ("Elimina?",
  "Togli?"), a destra del nome o accanto al glifo, che l'app disegna con `confirmDraw`; il secondo la
  conferma, con un clic sulla domanda (`confirmAt`) o con il tasto che l'ha chiesta. Una sola per
  finestra, con le stesse regole in ogni app:
  - **si annulla** uscendo dall'elemento o dalla finestra col mouse (`confirmHover`), con Esc o con
    un altro tasto (`confirmKey`), premendo altro (`confirmPress`: solo un clic sulla domanda
    conferma). `confirmCancel` per ciò che l'app sa annullare da sé;
  - un tasto **tenuto premuto** non annulla né conferma (la ripetizione automatica non conta);
  - il secondo clic di un **doppio clic** non conferma e non annulla: il primo ha armato.
- **Barra laterale** (`sidebar*`, `UI.sidebar`, `core/sidebar.cpp`): la colonna a sinistra della
  finestra, sotto le righe in alto e fino in fondo; le barre in fondo stanno alla sua destra. Il
  motore la disegna e ne tiene lo stato; il contenuto (sezioni, voci, che cosa fa un clic) è dell'app.
  - **superficie** `C_TABBAR` con il bordo di 1 px a destra, `C_LINE` (`C_SEL_EDGE` mentre si
    trascina); larghezza `SIDE_W` (210), da `SIDE_MIN` (150) al 35% della finestra (`SIDE_MAX`) e a
    quello che lascia l'app; ricordata in `impostazioni.txt` (`barra_laterale_larghezza`), per
    finestra. Il bordo si trascina con il gesto dei bordi della tabella (fascia `COL_GRIP` per lato,
    cursore ↔, Esc torna a prima, si salva al rilascio); doppio clic: la larghezza predefinita;
  - **si nasconde** (in [z]f ▯ e la sua scorciatoia): `barra_laterale`, per finestra;
  - **titolo di sezione** alto `SIDE_SECTION_H` righe: il nome in `C_DIM` (`C_TEXT` sotto il mouse)
    e a destra la freccia ˅ (aperta) o › (chiusa) in `C_FAINT` (`C_DIM` sotto il mouse); il clic
    apre e chiude, e l'app lo ricorda. La stessa colonna delle frecce serve a una voce che apre un
    ramo e a ciò che l'app mette in fondo alla voce;
  - **voce** alta una riga, margine `SIDE_PAD`, rientro `SIDE_INDENT` per un livello dell'albero:
    icona della shell e nome in `C_DIM`; la corrente ha il fondo `C_SEL`, il nome in `C_TEXT` e la
    pillola `C_SEL_EDGE` (`PILL_W`, alta mezza riga); una voce che contiene la corrente ha solo la
    pillola, `C_SEL_EDGE_PARENT`. Il fondo sotto il mouse (`C_HOVER`) entra in dissolvenza, largo
    quanto la barra anche per le voci rientrate. Il nome si accorcia con "…", o tiene le sue ultime
    lettere (in [z]f " (C:)");
  - **testo a destra** in `C_DIM` (`C_DIM_SEL` sulla corrente) e **barra d'uso** sotto il nome,
    alta `EDGE`, dal nome al margine, con le estremità arrotondate: binario `C_LINE`, pieno
    `C_SCROLL`, `C_ERR` oltre il 90%. Con la barra, nome e testo salgono di `GAP_XS`;
  - una sezione senza voci può avere una **nota** in `C_DIM` (in [z]f la scorciatoia che aggiunge un
    preferito);
  - **la rotellina** scorre la barra se il contenuto non ci sta; la voce che arriva sotto il mouse
    fermo prende l'hover.
- **Menu di elenco** (sottocartelle, livelli nascosti): stesso pannello del menu contestuale, con
  icona per voce; gli elementi nascosti in `C_FAINT`; l'elemento corrente già evidenziato. Se le
  voci non stanno nella finestra il menu scorre voce per voce (rotellina, frecce, PagSu/PagGiù),
  con una barra di scorrimento `EDGE` a destra. Lo stesso ogni menu, anche con i separatori (il
  menu di un file in una finestra bassa): lì il menu prende tutta l'altezza che ha, scorso non
  comincia mai con un separatore, e la barra si misura in pixel (il cursore è lungo sempre uguale).
- **Menu contestuale:**
  - pannello `C_MENU`; voci alte una riga, con l'etichetta a sinistra e la scorciatoia a destra in `C_DIM` (`C_DIM_SEL` sulla voce attiva);
  - separatori `C_LINE`; voce attiva `C_SEL`, in dissolvenza come l'hover (§5, `TAU_HOVER_*`), col
    mouse e con le frecce; anche in "Vai a" (`drawPanelItem`);
  - le voci che non si applicano a quel tipo di elemento non compaiono (Taglia su un'unità); quelle
    che si applicano ma ora non sono possibili restano, disattivate (Incolla senza file negli appunti);
  - le azioni che tolgono qualcosa ("Sposta nel Cestino", "Togli dai preferiti", "Disconnetti",
    "Elimina percorso di rete") stanno in un gruppo loro, tra separatori, dopo tutte le altre nostre
    e prima di "Proprietà" e "Altre opzioni…": non si prendono per sbaglio al posto della voce
    accanto. L'interruttore "Aggiungi/Togli dai preferiti" del menu della lista resta al suo posto,
    per non far saltare la voce secondo lo stato;
  - aperto dalla tastiera (tasto Menu) ha evidenziata la prima voce attiva, mai quella che il mouse
    aveva in un menu usato prima;
  - lo chiude Esc o un altro tasto, ma non Shift, Ctrl e Alt da soli: Shift tenuto al clic su una
    voce ("Sposta nel Cestino") non deve chiuderlo prima del clic;
  - **voci a spunta che non chiudono** (`MenuItem::keep`, il menu del filtro di una colonna): il
    clic, Invio o Spazio cambiano la spunta della voce e il menu resta aperto, con la voce ancora
    attiva, per sceglierne altre; lo chiudono Esc, un altro tasto (non un modificatore da solo) o il clic fuori. Il doppio clic
    sulla voce conta come due clic. Si usano solo dove si sceglie più di un valore insieme; le scelte
    singole (vista, posizione dell'anteprima, colonne da mostrare) chiudono il menu come sempre.
- **Tooltip:**
  - pannello `C_MENU`: titolo in `C_TEXT`, se serve su più righe; poi coppie etichetta (`C_DIM`) / valore (`C_TEXT`); le note senza etichetta in `C_DIM`;
  - larghezza massima `TIP_MAX_W` (520).
- **Casella di testo:** fondo `C_INPUT`, selezione `C_SEL_TEXT`, margine interno `FIELD_PAD` (6).
  Una sola implementazione (`TextField`) per rinomina, ricerca delle opzioni, "Vai a" e
  ogni campo futuro. Il suggerimento a casella vuota è in `C_FAINT`, `GAP_S` dopo il cursore.
  Col mouse come le caselle di Windows: sopra il cursore per scrivere (`IDC_IBEAM`); il clic mette
  il cursore tra le due lettere più vicine (con Maiusc allunga la selezione), trascinando si
  seleziona, il doppio clic seleziona la parola (tra i separatori di Ctrl+frecce). La tastiera
  resta a chi l'aveva.
- **Barra di scorrimento:** solo il cursore, `C_SCROLL`, largo `SCROLL_W` (10) con margine; alto
  almeno `THUMB_MIN` (24). Nelle liste (la tabella) il cursore si prende e segue il mouse; un clic
  sulla traccia lo porta lì, centrato sotto il mouse, e lo prende, così si continua a trascinare.
  Esc durante il trascinamento torna allo scorrimento di prima.
- **La tabella** (`core/table.h`, `core/table-cols.cpp`, `core/table-rows.cpp`): righe, colonne,
  intestazione, filtri e gruppi, uguali in ogni app. Quali colonne ci sono, i loro valori, i testi
  e dove si ricordano le scelte li dice il DESIGN dell'app (in [z]f §7, "Lista").
  - **righe** alte una riga: icona a `PAD_X`, poi la prima colonna (il nome), poi le altre; lo sfondo
    di hover e selezione è arrotondato `R_S`, con un margine di `GAP_S` ai lati (stati in §6); i
    testi delle altre colonne in `C_DIM` (`C_DIM_SEL` sulla selezione). Virtualizzata: si
    disegnano solo le righe visibili;
  - **cursore** (§6) che scivola tra le voci (`TAU_CURSOR`); con una lista nuova o un salto più
    lungo di una volta e mezza la lista si sposta e basta. Senza la tastiera non si vede, e quando
    torna compare dov'è, senza scivolare;
  - **colonne:** la prima prende lo spazio che avanza, le altre stanno a destra nell'ordine
    dell'app, larghe quanto scelto (minimo `COL_MIN`); con la finestra stretta cedono una dopo
    l'altra fino al minimo, nell'ordine dell'app. Lo spazio tra due testi sta nella colonna di
    sinistra, tranne dopo una allineata a destra, dove sta in quella di destra;
  - **intestazione:** testo `C_DIM`, freccia ↑/↓ sulla colonna di ordinamento (sulla prima se
    quella non si vede). Clic per ordinare, di nuovo per invertire; il primo clic parte dal più
    grande o recente nelle colonne che l'app dice (date, dimensioni), dalla A nelle altre. Tooltip:
    "Ordina per …", l'ordine attuale se è quella colonna, "Tasto destro: colonne da mostrare e
    raggruppamento";
  - **menu delle colonne** (tasto destro sull'intestazione): le colonne dopo la prima, con la
    spunta su quelle che si vedono; il clic ne mostra o nasconde una. La prima non c'è: si vede
    sempre. Nascondere la colonna per cui la lista è ordinata la riordina per la prima dalla A (la
    freccia non resta sulla prima con le voci in un altro ordine); nascondere una colonna ne toglie
    il filtro (un filtro che non si vede non resta);
  - **bordi tra le colonne** (a sinistra di ogni colonna dopo la prima), a metà dello spazio tra i
    testi; si afferrano solo qui, in una fascia di `COL_GRIP` (4) per lato. Sopra la fascia:
    cursore ↔ di Windows e una linea verticale 1 px `C_LINE`, `C_SEL_EDGE` mentre la si trascina.
    Un clic sulla fascia non ordina.
    - ogni bordo comanda la colonna alla sua destra e segue il mouse (le colonne a sinistra si
      spostano intere); Esc durante il trascinamento rimette la larghezza di prima;
    - doppio clic sul bordo: la colonna si adatta al testo più largo tra intestazione (con la
      freccia) e voci della vista;
    - le larghezze valgono per tutte le liste della finestra e si salvano al rilascio;
  - **filtro per colonna** (le colonne che l'app dice): col mouse sopra l'intestazione compare
    accanto al titolo l'**imbuto** (Filter, `C_DIM`, lo stesso del campo del filtro), a `GAP_XS`
    dal testo: a destra del titolo, a sinistra in una colonna allineata a destra, così il titolo
    non si sposta mai.
    - sopra l'imbuto il fondo `C_HOVER`, arrotondato `R_S`, e l'imbuto in `C_TEXT`, come i
      pulsanti a icona; il fondo resta finché il suo menu è aperto;
    - il clic sull'imbuto apre sotto l'intestazione, allineato a lui, il **menu del filtro**; il
      clic sul resto del titolo ordina;
    - tooltip "Filtra per …", con i valori scelti se la colonna filtra, nell'ordine del menu (non
      in quello dei clic);
  - **menu del filtro:** prima "Tutti", poi i valori presenti tra le voci, ognuno col numero di
    voci a destra (al posto della scorciatoia, `C_DIM`) e la spunta se è scelto; "Tutti" ha la
    spunta quando la colonna non filtra.
    - il numero conta le voci che passano gli altri filtri (per testo e delle altre colonne), non
      quello della colonna stessa: così non cambia mentre si spunta;
    - il clic su un valore lo aggiunge o lo toglie e **il menu resta aperto** (voci a spunta, qui
      sopra, "Menu contestuale"); la lista cambia subito. Si vedono le voci con almeno uno dei
      valori scelti; togliere l'ultimo, o "Tutti", toglie il filtro della colonna;
    - un valore scelto che non c'è più (dopo una ricarica) resta nel menu con 0, per poterlo
      togliere;
    - niente separatori, così un elenco lungo scorre;
  - **colonna filtrata:** imbuto e titolo in `C_ACCENT` (il colore del filtro, come la
    sottolineatura del campo) e l'imbuto sempre visibile, anche senza il mouse. Più colonne
    filtrate valgono tutte insieme, e insieme al filtro per testo; Esc toglie prima il filtro per
    testo, poi quelli delle colonne. Con un filtro e nessun risultato la lista dice "Nessun
    risultato per il filtro";
  - **Raggruppa per…** (ultima voce del menu delle colonne, dopo un separatore): apre al suo posto
    il menu dei gruppi, con "Nessun gruppo", le colonne che raggruppano (non una in cui una voce
    sta in più valori) e la spunta sulla scelta attuale (una scelta sola: il clic chiude il menu).
    Si può raggruppare per una colonna che non si vede: il valore lo dice l'intestazione del
    gruppo;
  - **gruppi:** le voci si dividono per il valore della colonna scelta, con i valori e le parole
    del menu del filtro. Un gruppo c'è solo se ha voci (dopo i filtri).
    - **ordine:** quello del menu del filtro; se la lista è ordinata per la stessa colonna nel
      verso opposto, anche i gruppi si rovesciano. Dentro un gruppo le voci seguono l'ordinamento
      della lista;
    - **intestazione del gruppo:** alta una riga, larga quanto lo sfondo delle righe, come il
      titolo di una sezione della barra laterale: freccia ˅ (aperto) o › (chiuso) in `C_FAINT`
      nella colonna delle icone, il valore in `C_DIM` nella colonna dei nomi, poi " · " e il numero
      di voci in `C_DIM`; sotto il mouse nome in `C_TEXT` e freccia in `C_DIM`, senza fondo (il
      titolo che apre e chiude è un componente: vedi più sotto);
    - **posto dei gruppi:** prima di ogni gruppo tranne il primo, `GROUP_GAP` (8) di spazio vuoto
      lungo l'asse dello scorrimento. L'intestazione è una riga a sé sopra le voci del gruppo, che
      cominciano su una riga nuova; in una lista che scorre in orizzontale (in [z]f Elenco) la
      prima riga in alto è delle intestazioni: ogni gruppo comincia una colonna nuova, con
      l'intestazione larga quanto le sue colonne;
    - **chiudere e aprire:** clic sull'intestazione (il doppio clic conta come un clic, come ˅ dei
      titoli della barra laterale). Un gruppo chiuso mostra solo l'intestazione e le sue voci
      escono dalla vista come col filtro: non sono selezionate, Ctrl+A e il rettangolo non le
      prendono, i contatori non le contano (se erano le sole selezionate, si seleziona la voce al
      cursore); il numero sull'intestazione resta. Tooltip: il valore, le voci, "Clic: chiudi il
      gruppo" (o "apri");
    - **lista e cursore alla chiusura:** la lista non scorre (l'intestazione resta sotto il
      mouse); il cursore di un gruppo che si chiude passa alla prima voce dei gruppi dopo
      (all'ultima dei gruppi prima, se dopo sono tutti chiusi). Il clic vale al rilascio, se non è
      partito il rettangolo, anche se intanto la lista si è ricaricata (vale il gruppo, non la sua
      posizione);
    - sull'intestazione il tasto destro apre il menu dello sfondo e il rettangolo parte come dallo
      spazio vuoto: non è una voce;
    - **tastiera:** il cursore sta solo sulle voci; le frecce passano da un gruppo all'altro
      saltando le intestazioni (la linea accanto, nella stessa posizione o nell'ultima voce se è
      più corta); PagSu e PagGiù contano anche intestazioni e spazi. Salendo si mostra anche
      l'intestazione del gruppo della voce; Home porta la lista fino in cima e Fine fino in fondo,
      così si vedono anche le intestazioni dei gruppi chiusi prima del primo aperto e dopo l'ultimo.
      Da tastiera i gruppi non si chiudono: i tasti senza modificatori scrivono nel filtro;
  - **campo del filtro** a sinistra nella barra in fondo, a `GAP_S` dall'inizio della lista: largo
    `FILTER_W` (al massimo `FILTER_MAX` della barra), ma mai sopra i contatori, a `GAP_L` da loro;
    con la lista tanto stretta da lasciargli meno di `FILTER_MIN` (2) altezze del campo non si
    disegna (il filtro si scrive lo stesso);
  - **aspetto del campo del filtro:** fondo `C_INPUT`; l'imbuto sta nella colonna delle
    icone della lista e il testo in quella dei nomi; vuoto mostra "Filtra N elementi…" in
    `C_FAINT`, con N le voci della vista, il punto delle migliaia, "+" se la lista è letta in
    parte e il singolare per una ("Filtra 1 elemento…"); con la lista vuota niente suggerimento;
    attivo ha la sottolineatura `C_ACCENT` e la × per toglierlo. Si scrive in qualsiasi punto della
    lista (§8, "Digitare filtra subito"). Il tooltip del campo: "Filtro" ("Filtro: …" con il
    filtro scritto), come si filtra, "Togli il filtro" con i tasti e la ×.
- **Pannello delle opzioni** (⚙ · Ctrl+,): pannello sovrapposto
  centrato, con il resto della finestra attenuato da `C_SHADOW`.
  - barra del titolo con ×; sezioni col titolo in `C_DIM`, sul bordo sinistro del fondo delle righe (`GAP_M` prima delle etichette);
    righe con etichetta a sinistra e controllo a destra, a `GAP_M` dai bordi del fondo della riga;
    eventuale spiegazione sotto in `C_DIM`, a capo dove non entra (mai troncata). Una spiegazione
    che avvisa di uno stato a metà ("[z]f al posto di Explorer" attivo con un altro
    eseguibile o senza gli zip, con l'interruttore spento) è in `C_ACCENT`, come quella della
    build di prova, dove l'interruttore non cambia il registro (un clic lo dice con un avviso);
  - le righe con un interruttore si cliccano tutte (etichetta e spiegazione) e hanno il fondo
    `C_HOVER_PANEL` sotto il mouse; il contenuto che non entra scorre (rotellina, ↑↓, PagSu
    PagGiù) con la barra `EDGE` dei pannelli (`drawPanelScroll`);
  - scrivendo, la ricerca mostra solo le scorciatoie (casella e risultati in cima), con le lettere
    trovate in `C_ACCENT` (`drawTextMarked`, come in "Vai a"); una scorciatoia troncata ha il
    testo intero nel tooltip, un'alternativa per riga;
  - una riga di un'opzione che ha anche una scorciatoia (Dimensione del testo, Barra laterale,
    Anteprima, Posizione dell'anteprima) la dice nel tooltip: l'etichetta come titolo e la riga
    "Scorciatoia" (per la dimensione del testo anche "Predefinita", Ctrl+0), come in §8;
  - etichette, spiegazioni e descrizioni delle scorciatoie come in §9 (*Opzioni*, *Scorciatoie*);
  - in fondo la versione in `C_DIM` (collegamento alla sua Release), seguita dall'icona di stato
    dell'aggiornamento (cliccabile, vedi `docs/z-f/DESIGN.md` §7, "Versione e aggiornamento");
  - si chiude con Esc (prima svuota la ricerca), con la × o cliccando fuori.
- **Titolo che apre e chiude** (`drawFoldArrow`, `drawFoldName`, `drawFold`, `core/draw.cpp`):
  l'intestazione di un gruppo della tabella, il titolo di una sezione della barra laterale, un titolo
  con le sue righe sotto (in [z]t "File aperti", "Per processore"). Freccia ˅ (aperto) o › (chiuso) in
  `C_FAINT`, nome in `C_DIM`; sotto il mouse la freccia in `C_DIM` e il nome in `C_TEXT`, senza
  fondo. Il clic è dell'app, che ricorda lo stato.
  - **posto:** la freccia sta nella colonna che l'allineamento chiede (le icone nella tabella, le
    frecce a destra nella barra laterale): `drawFoldArrow` e `drawFoldName` separati;
  - **caso semplice:** `drawFold`, freccia larga una riga e nome a `GAP_XS`; dice dove finisce il
    nome, per il clic;
  - ogni titolo così si disegna con questi, non a mano.
- **Interruttore** (`drawSwitch`, `core/draw.cpp`): pillola 32×16 come in Windows 11: spento è un
  contorno `C_DIM` con il pallino `C_DIM`; acceso è pieno `C_ACCENT` con il pallino `C_KNOB_ON`
  (scuro nel tema scuro, bianco nel chiaro). Il pallino scorre (`TAU_SWITCH`); un interruttore che
  compare mostra il suo stato senza animarlo. Su una voce selezionata o che non c'è più l'app cambia
  i colori (in [z]t: selezionata, lo spento in `C_DIM_SEL`; che non c'è più, spento e acceso in
  `C_FAINT`). Il contorno è spesso quanto la scala (2 px dal 200%), un'eccezione ai bordi di 1 px
  (§3), come in Windows 11. Tutta la riga è cliccabile.
- **Grafico degli ultimi secondi** (`core/graph.cpp`): gli ultimi N campioni di una o due
  serie (in [z]t 60, uno al secondo: Prestazioni e i grafici del pannello di dettaglio, che
  prendono il posto delle barre di oggi).
  - **le funzioni:** la storia `GraphHist` è dell'app, una per grafico, e si usa solo dal thread
    dell'interfaccia: il thread che legge consegna il campione nuovo e la finestra lo aggiunge con
    `graphPush` (`graphInit` per N e le serie, `graphAt`, `graphMax`); la scala con `graphTop`; il
    disegno con `graphDraw`; il campione sotto il mouse con `graphAgeAt`; il tooltip con `graphTip`
    (`core/tooltip.cpp`, da `appTipBuild`). A ogni campione nuovo l'app rifà la linea e il tooltip sotto il
    mouse fermo (§6), e con `tipShow` il valore del tooltip che si vede;
  - **forma:** area piena leggera (`C_ACCENT` a `GRAPH_AREA_ALPHA`, *Proposta* 25%) con la linea in alto in
    `C_ACCENT` pieno, di 1 px alla scala (`GRAPH_LINE`: 2 px dal 200%, come il contorno
    dell'interruttore). Si leggono il valore e la tendenza, come nel task manager di Windows.
    *Deciso.* I tratti obliqui li disegna lo shader: un quadrato per coppia di campioni vicini
    (`graphQuad`, `core/gfx.cpp`) con il segmento in antialias e l'area sotto, non strisce
    verticali di `rect` larghe 1 px, che sono a gradini e costano di più (sotto, **costo**).
    *Deciso;*
  - **margine:** i dati stanno a `GAP_XS` dal bordo del fondo, così l'area non esce dagli angoli
    arrotondati. *Proposta;*
  - **scala:** fissa al 100% per le percentuali (CPU, GPU, memoria sul totale); sul massimo dei
    campioni a vista per i byte al secondo (I/O, rete), arrotondato in su a una cifra tonda (1, 2, 5
    × 10ⁿ), così non salta a ogni campione: 3% di CPU non sembra un picco, e la rete a 12 KB/s non è
    una linea piatta. Il componente accetta le due scale; sotto il minimo dell'app (in [z]t 1 KB/s)
    la scala non scende. *Deciso;*
  - **scala dei byte:** l'arrotondamento si fa nell'unità in cui il valore si scrive (KB/s, MB/s,
    da 1024; `graphTop` con `unit`): "su 5 MB/s", non "su 4,8 MB/s"; a 1000 di un'unità si passa a
    1 della dopo. *Proposta;*
  - **due serie** nello stesso grafico (lettura e scrittura, ricezione e invio): la prima con area e
    linea in `C_ACCENT`, la seconda solo linea in `C_GRAPH_2`, sopra; si confrontano a colpo
    d'occhio. *Deciso;*
  - **fondo e righe:** fondo `C_INPUT` arrotondato `R_S`; tre righe orizzontali di 1 px a 25, 50 e
    75% in `C_LINE`, niente assi e niente numeri dentro il grafico: si stima la metà senza rumore.
    *Deciso;*
  - **testo sopra** (lo scrive l'app, a sinistra e a destra di una riga): il nome in `C_DIM`, a
    destra il valore attuale e il massimo dei campioni a vista ("4,2% · max 12,0%") e, per le
    scale sul massimo, la scala in `C_DIM` ("su 2 MB/s"). *Proposta;*
  - **prima di N campioni** il grafico cresce da destra: i campioni che ci sono stanno a destra, il
    resto è solo fondo e righe; non si inventano valori. *Deciso;*
  - **il mouse:** sul campione sotto il mouse una linea verticale di 1 px in `C_DIM` e il tooltip
    del motore (`tipTrack`, `tipRow`): il valore (le due serie con il loro nome) e quanto tempo fa
    ("12 s fa"). Così si legge un picco passato senza stimarlo. *Deciso.* L'ultimo campione è
    "adesso". *Proposta;*
  - **movimento:** a ogni campione nuovo il grafico si sposta di un passo, senza animazione (niente
    scorrimento continuo: costerebbe un frame per vsync, §5). *Proposta;*
  - **costo** (`prove\grafico-misura.cpp`, scala 175%, Ryzen 9 7900 e RTX 5070 Ti, mediane): 8
    grafici da 60 campioni con due serie, 800 × 240 px, 977 quadrati, CPU 0,012–0,026 ms (tra un
    giro e l'altro) e GPU 0,030 ms; 32 grafici piccoli con una serie, 200 × 110 px, CPU
    0,025–0,055 ms e GPU 0,024 ms. Le strisce di `rect` per gli 8 grafici: 19.089 quadrati, CPU
    0,32–0,50 ms e GPU 0,11–0,13 ms.
- **Selettore:** "−  13 px  +" o "‹  Segoe UI  ›": su un fondo `C_INPUT` arrotondato `R_S`
  attorno a tutto il selettore, come una casella, così si vede che il valore si cambia; pulsanti
  quadrati alti una riga, testo `C_DIM`, hover `C_HOVER_PANEL`; il valore al centro in `C_TEXT`.
  La larghezza non cambia col valore (`OPT_VALUE_W`, `OPT_FACE_W`).
- **Cornice** (`core/chrome.cpp`): nessuna barra del titolo di Windows, l'app disegna la sua; ciò
  che contiene (pulsanti, schede) è nel DESIGN dell'app.
  - a destra – □ ×, larghi `CAPTION_W` (46), con la chiusura in rosso Windows (#C42B1C) sotto il
    mouse; su Windows 11 □ mostra gli snap layout;
  - lo spazio vuoto trascina la finestra (doppio clic: ingrandisci; tasto destro: il menu di
    sistema); il bordo superiore ridimensiona.
- **Pannello F12** (`core/stats.cpp`): diagnostica, stile dei pannelli sovrapposti, largo
  `STATS_W` (440); compare come il menu. In fondo "F12 chiude" in `C_DIM`. I "peggiore" ripartono
  da zero a ogni apertura e chiusura: dicono cosa succede da quando lo si guarda.
  - sta sempre nella finestra, tra le righe in alto e le barre in fondo (dove sono lo dice l'app):
    le righe che non ci stanno in una colonna vanno in colonne affiancate verso sinistra, larghe
    `STATS_W` (o quanto permette una finestra più stretta), a `GAP_XL` l'una dall'altra, della
    stessa altezza (un titolo non resta in fondo a una colonna); se neanche così ci stanno si
    perdono le ultime, mai le prime;
  - come negli altri pannelli sovrapposti, a ciò che sta sotto non arriva niente: né il tooltip
    (coprirebbe i valori), né hover, manina, clic e rotellina. Un gesto già cominciato (rettangolo,
    bordo trascinato) continua anche passandoci sopra.
- **Icona dell'applicazione** (`app\<app>\<app>.ico`, risorsa di `app\<app>\<app>.rc`): ogni app
  ha la sua lettera fra parentesi quadre, "[f]" per [z]f e "[t]" per [z]t, in `C_ACCENT` su un
  quadrato arrotondato `C_BG`, con i valori del tema scuro (l'icona è una sola per tutti e due i
  temi; `strumenti\icona.py` li legge da `theme.h`). Lo stesso colore per tutte le app della suite
  (*Deciso*, 12 dicembre 2026; motivo, mio e da confermare: l'icona resta riconoscibile come della
  suite e il colore sta in un posto solo). Forma geometrica, senza font: parentesi quadre con asta
  e grazie dello stesso spessore, la lettera minuscola centrata fra le due, dello stesso spessore
  dei tratti (disegno approvato da Zyruel sulle anteprime, 12 dicembre 2026):
  - "f": asta, gancio in cima a destra, traversa all'altezza della x. È più alta della "t" (0,46 della
    misura contro 0,42) e la traversa sta più in basso (0,26 dal fondo contro 0,32): fra gancio e
    traversa resta uno stacco di almeno 3 px da 24 px in su, senza il quale a 32 px la lettera si
    legge come una "T" (corretta il 12 dicembre 2026 su richiesta di Zyruel; 16 e 20 px, a pixel,
    erano già leggibili);
  - "t": asta, traversa all'altezza della x, piede in fondo a destra; l'asta parte un po' più in
    basso dell'ascendente della "f";
  - misure: quelle di ogni DPI comune, piccola e grande (100% 16/32, 125% 20/40, 150% 24/48, 175%
    28/56, 200% 32/64, 225% 36/72), più 256, tutte in PNG: una misura che manca Windows la
    ricaverebbe riducendone un'altra, con i bordi sfumati;
  - 16 e 20 hanno un disegno a pixel fatto a mano, tratti di 2 px tranne le grazie delle
    parentesi, di 1 px: ridotte da quello grande, le lettere diventerebbero una macchia. Dalla 24 in
    su la stessa geometria con i bordi agganciati ai pixel, angolo `0,22 ×` la misura; dalla 32 un
    margine trasparente di 1/32 della misura;
  - la finestra la prende alla misura del suo schermo (`winIconSet`, `core/chrome.cpp`), dopo il
    primo frame e a ogni cambio di DPI;
  - si rigenera con `python strumenti\icona.py z-f|z-t` (serve Pillow; `--anteprima <cartella>`
    scrive le misure ingrandite in un PNG e non il `.ico`). I due colori lo script li legge da
    `theme.h`: se cambiano lì, basta rigenerarla. Un'app nuova aggiunge la sua lettera a
    `LETTERE` e i suoi disegni a 16 e 20 px.

---

## 8. Interazione

### Mouse
| Gesto | Significato, ovunque |
|---|---|
| clic | seleziona o attiva |
| tasto destro | il nostro menu contestuale |
| rotellina | scorre l'elemento sotto il mouse, non quello attivo; le frazioni di scatto dei touchpad si sommano (negli elenchi a righe intere) |

### Tastiera
- **Ogni comando ha una scorciatoia**, mostrata nel menu e nel tooltip ed elencata in `kShortcuts`
  (`options.cpp`): la tabella che il pannello delle opzioni mostra e cerca. Una scorciatoia nuova
  si aggiunge lì; se esegue una voce di menu, la si collega alla voce e il menu la mostra da solo.
  - un tasto che esegue solo un comando si scrive nella tabella col suo codice e i modificatori
    (`K(M_..., KC | KS, 'N')`): la tabella lo esegue (con lo stesso codice della voce di menu) e ne
    scrive il nome ("Ctrl+Shift+N"). Vale solo con esattamente quei modificatori (Ctrl+Shift+W non
    chiude la scheda). In `onKey` restano scritti a mano solo i tasti che dipendono dal contesto.
- **Si seguono le convenzioni di Windows e dei browser:** Ctrl+C/X/V, F2, Canc, Alt+frecce,
  Ctrl+T/W/Tab, Ctrl+L, F5, Alt+P (il riquadro di anteprima di Explorer), Ctrl+Z e Ctrl+Y
  (anche Ctrl+Shift+Z) per annullare e ripetere le operazioni sui file. Dentro una casella di
  testo Ctrl+Z non tocca i file.
- **Digitare filtra subito:** nessun campo da attivare prima.

### Tooltip
- Compaiono dopo `TIP_DELAY` (500 ms) fermi su un elemento; passando a un elemento vicino entro
  `TIP_NEAR_WINDOW`, dopo `TIP_DELAY_NEAR` (60 ms).
- Spariscono a qualsiasi clic, tasto o rotellina, quando un'altra app passa davanti (Alt+Tab) e
  quando sotto il mouse fermo arriva un'altra voce (una ricarica che sposta le righe). Se dopo una
  ricarica sotto il mouse c'è la stessa voce, il tooltip resta, con i dati riletti (Download
  durante uno scaricamento: la dimensione che cresce).
- Solo a finestra attiva, come i tooltip di Windows: con un'altra app davanti che non copre il
  mouse (su un altro monitor) l'hover resta, il tooltip no.
- Le informazioni lente (dal disco) si leggono su un thread; il tooltip le aspetta al massimo
  `TIP_INFO_WAIT` (150 ms), così compare già completo invece di allargarsi sotto gli occhi.
- Ogni elemento interattivo ha un tooltip che dice cosa fa e la sua scorciatoia. La scorciatoia
  viene da `kShortcuts`, come nei menu: `shortcutsOf` dà tutte le alternative di un comando
  ("Alt+← · tasto Indietro del mouse o della tastiera"). Un comando senza voce di menu ha comunque un id (`M_BACK`,
  `M_SIDEBAR`…) per legarlo ai suoi tasti; nel tooltip va in una riga con l'etichetta
  ("Scorciatoia", "Modifica", "Togli il filtro").

---

## 9. Testi

- **Italiano**, frasi brevi, solo la prima lettera maiuscola ("Copia percorso", non "Copia Percorso").
- **Voci di menu:** il verbo all'imperativo o all'infinito, senza articoli: "Apri", "Nuova
  cartella", "Apri in nuova scheda". I puntini "…" solo se la voce apre altra interfaccia
  ("Apri con…", "Altre opzioni…").
- **Avvisi:** participio, cosa è successo: "Percorso copiato", "Tolta dai preferiti".
- **Errori:** cosa non va e su cosa, senza scuse né codici in evidenza. Il codice va tra
  parentesi alla fine, se c'è.
- **Scorciatoie:** `Ctrl+Shift+C` (tasti col "+", nessuno spazio; i modificatori nell'ordine di
  Windows, Ctrl, Alt, Shift: `Alt+Shift+P`); più alternative separate da " · ". La descrizione comincia con un verbo al presente ("Va indietro", "Apre le proprietà"),
  e dice abbastanza anche letta da sola ("Va alla cartella di quel segmento", non "Va a quella
  cartella").
- **Opzioni:** l'etichetta è il nome di ciò che l'interruttore accende ("Versioni beta",
  "Annullamento anche dopo il riavvio", non "Ricevi anche le beta"); la spiegazione è
  impersonale ("quando si torna", non "quando ci torni") e senza nomi di file interni.
- **Separatore tra valori** su una riga (tooltip, piede dell'anteprima, versione): lo stesso " · ",
  con uno spazio per parte ("25/11/2026 14:18 · 3 min fa", "UTF-8 · 120 righe · 4 KB"). La barra
  di stato ha la sua spaziatura, perché lì separa zone e non valori.
- **Numeri:**
  - virgola decimale e punto per le migliaia (`1,5 MB`, `212.388 byte`);
  - unità con spazio (`207 KB`, `16 px`); percentuali senza spazio (`70%`).
- **Date:** `gg/mm/aaaa hh:mm`; nei tooltip anche il tempo trascorso ("16 giorni fa").
- **Nomi di Windows** come li mostra Windows nella lingua dell'utente: "Documenti", "Disco
  locale", "Questo PC".
