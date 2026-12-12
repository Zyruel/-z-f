// [z]f — logica della vista: layout, selezione, filtro, navigazione, ricariche, formattazione.

// Una variabile d'ambiente, misurata prima: un valore lungo (un profilo oltre MAX_PATH, il PATH) non
// si perde. "" se manca o cambia tra le due letture
static std::wstring envVar(const wchar_t* name) {
    DWORD n = GetEnvironmentVariableW(name, nullptr, 0);
    if (!n) return {};
    std::wstring v(n, L'\0');
    DWORD got = GetEnvironmentVariableW(name, &v[0], n);
    v.resize(got < n ? got : 0);
    return v;
}
// La cartella dell'utente: dove si ripiega e dove parte ciò che si lancia senza una cartella aperta
static std::wstring userHome() { return envVar(L"USERPROFILE"); }

// Spazio per le colonne dopo il nome: tutto tranne il minimo del nome
static float colRoom() { return A.listR - A.sbW - A.padX - A.listX - px(ui::COL_NAME_MIN); }

// Larghezza massima di Destinazione con la colonna dopo in nextX: mai più larga di Nome. Senza
// questo limite, con la finestra stretta Nome restava al suo minimo e lo spazio in più andava tutto
// a Destinazione; così le due colonne crescono e calano insieme.
static float linkMax(float nextX) { return floorf((nextX - A.listX) * ui::LINK_MAX); }

// Larghezza dell'anteprima che la lista lascia libera con le colonne al minimo. L'anteprima tiene
// la larghezza scelta e le colonne si adattano allo spazio che resta: se l'anteprima prendesse
// solo quello che avanza dalle colonne alla larghezza scelta, ogni colonna stretta col mouse la
// allargherebbe, e allargare una colonna sarebbe impossibile (ci si scontra con l'anteprima).
// Si contano le colonne di Dettagli anche nelle altre viste: cambiando vista l'anteprima non salta.
static float previewRoom() {
    int n = 0;
    for (int c : kColOrder) n += colWanted(c, false);
    return floorf(A.paneX + A.paneW - A.listX - px(ui::COL_NAME_MIN) - px(ui::COL_MIN) * n - A.padX - A.sbW);
}

// In basso: l'altezza che lascia alla lista l'intestazione, PREVIEW_LIST_ROWS righe e le barre in fondo
static float previewRoomH() {
    return floorf(A.paneY + A.paneH - A.listTop - A.rowH * ui::PREVIEW_LIST_ROWS - A.footH);
}

// Anteprima: la misura scelta (larghezza a destra, altezza in basso), al massimo PREVIEW_MAX del
// riquadro e quello che la lista lascia (a destra con le colonne al minimo, in basso con
// PREVIEW_LIST_ROWS righe); sotto il minimo sparisce (resta aperta: torna quando c'è spazio).
static float previewSize() {
    if (!A.prevOpen) return 0;
    if (A.prevBottom) {
        float h = std::min({px(A.prevHeight), floorf(A.paneH * ui::PREVIEW_MAX), previewRoomH()});
        return h >= px(ui::PREVIEW_HMIN) ? h : 0;
    }
    float w = std::min({px(A.prevWidth), floorf(A.paneW * ui::PREVIEW_MAX), previewRoom()});
    return w >= px(ui::PREVIEW_MIN) ? w : 0;
}

// Punto dentro il pannello di anteprima (intestazione, corpo e banda in fondo)
static bool inPreview(int x, int y) {
    return A.prevW > 0 && x >= A.prevX && x < A.prevX + A.prevW && y >= A.prevY && y < A.prevY + A.prevH;
}
// Riga della barra in fondo alla lista di App: la barra di stato della lista principale (sopra
// l'anteprima, se è in basso) o, nel PaneScope dell'anteprima, la sua banda in fondo al riquadro
static float barTop() { return (g_inPane ? A.prevY + A.prevH : A.footY) - A.statusH; }
// Barra dei tempi e di stato della lista principale
static bool inListFoot(int x, int y) {
    return x >= A.listX && x < A.listR && y >= A.footY - A.footH && y < A.footY;
}

static float lineLen();
static float viewLen();
static bool cursorInView(float s, bool whole);
static void ensureVisible();
static void groupsPlace();

// La geometria di prima, presa prima di cambiare i bordi: il cursore che si vedeva resta in vista
// anche con quella nuova (l'anteprima che si apre stringe Elenco e la colonna del cursore uscirebbe
// a destra). Se l'utente ha scorso lontano dal cursore la lista non si muove.
struct LayoutKeep { bool cursor; int perLine; float line, view; };
static LayoutKeep layoutKeep() { return { cursorInView(A.scrollY, false), A.perLine, lineLen(), viewLen() }; }

// Geometria delle voci dentro listX…listR, da listTop per listH, nella vista di A.zoom: colonne e
// celle. La lista principale (layout) e l'anteprima di una cartella (preview.cpp, nel suo
// PaneScope), che in Dettagli non ha Destinazione e, a destra, solo Dimensione (noDate).
static void layoutItems(bool noDate, const LayoutKeep& k) {
    // Colonne, solo in Dettagli: Nome prende quello che avanza, le altre stanno a destra nell'ordine
    // di kColOrder. Se la finestra è stretta cedono nell'ordine di kColYield, ognuna fino al minimo
    // (senza salvare: tableColsPlace); Destinazione inoltre non supera Nome (linkMax).
    float mn = px(ui::COL_MIN);
    for (int c = 0; c < COL_COUNT; c++)
        A.colWd[c] = A.zoom == ZOOM_DETAILS && c != COL_NAME && colWanted(c, noDate) ? px(A.colW[c]) : 0;
    tableColsPlace(kCols, A, A.listR - A.sbW - A.padX, colRoom());
    if (A.colWd[COL_LINK] > 0) { // Destinazione è la prima da sinistra: si stringe verso destra
        float next = A.colX[COL_LINK] + A.colWd[COL_LINK];
        A.colWd[COL_LINK] = std::max(mn, std::min(A.colWd[COL_LINK], linkMax(next)));
        A.colX[COL_LINK] = next - A.colWd[COL_LINK];
    }
    A.nameEnd = A.colX[kColOrder[0]] - A.padX;
    // Voci: in Dettagli una colonna di righe. In Icone il riquadro della miniatura a GAP_M dai
    // bordi, sotto il nome su GRID_NAME_LINES righe; le voci di una riga si dividono la larghezza.
    // In Elenco colonne larghe LIST_COL_W di righe alte una riga, quante ne stanno sopra la barra di
    // scorrimento orizzontale (alta sbW, in fondo alla lista).
    float lw = itemsRight() - A.listX;
    if (gridView()) {
        float m = px(ui::GAP_S), pad = px(ui::GAP_M);
        A.thumbPx = px(ui::THUMB_PX[A.zoom - ZOOM_ICONS]);
        A.perLine = std::max(1, (int)((lw - m * 2) / (A.thumbPx + pad * 2)));
        A.cellW = floorf((lw - m * 2) / A.perLine);
        A.cellX = A.listX + m;
        A.cellH = pad * 2 + A.thumbPx + px(ui::GAP_S) + ui::GRID_NAME_LINES * (float)F.lineH +
                  (ui::GRID_NAME_LINES - 1) * px(ui::LINE_GAP);
    } else if (listView()) {
        float m = px(ui::GAP_XS); // più GAP_XS di fondo: le righe cominciano a GAP_S come in Dettagli
        A.thumbPx = 0;
        A.cellH = A.rowH;
        A.perLine = std::max(1, (int)((A.listH - A.sbW) / A.rowH) - (grouped() ? 1 : 0)); // con i gruppi la prima riga è delle intestazioni
        A.cellW = std::max(1.0f, std::min(px(ui::LIST_COL_W), lw - m * 2));
        A.cellX = A.listX + m;
    } else {
        A.thumbPx = 0;
        A.perLine = 1;
        A.cellW = lw;
        A.cellX = A.listX;
        A.cellH = A.rowH;
    }
    groupsPlace();
    mqFollow(false); // un rettangolo in corso: il suo inizio resta sulla sua voce nella geometria nuova
    bool changed = A.perLine != k.perLine || lineLen() != k.line || viewLen() != k.view;
    if (k.cursor && changed && viewLen() > 0 && !cursorInView(A.scrollTarget, true)) ensureVisible();
}

// Filtro all'inizio della barra in fondo, allineato alla lista di App (anche l'anteprima, nel suo
// PaneScope): la larghezza voluta, quella mostrata la decide il disegno (drawBarFilter)
static void fltLayout() { tableFilterBarPlace(A, lines()); }

static float sideKeep(); // più sotto: serve a titleLayout

// La fila di schede del riquadro di App: [⚙] [profili ˅] [▯] schede [+] · spazio per trascinare ·
// [–][□][×]. Il blocco ⚙ profili ▯ solo nel riquadro in alto a sinistra, sopra la barra laterale: le
// schede cominciano comunque a GAP_S dal bordo del loro riquadro, come negli altri; solo con la barra
// nascosta (non c'è un riquadro che cominci dopo il blocco) cominciano dopo di lui. I pulsanti di
// sistema solo nel riquadro in alto a destra, lo spazio per trascinare in ogni riquadro in alto
// (DESIGN §7, "Barra del titolo").
// Da layout, e da sola quando cambia il numero di schede (tabs.cpp) o finisce la tenuta
// (titleHoldRelease): la lista non va rifatta
static void titleLayout() {
    A.tabH = floorf(A.rowH * ui::TAB_BAR);
    A.tabY = A.paneY;
    A.btnW = A.tabH;
    A.capW = px(ui::CAPTION_W);
    float right = A.rowX1 - (A.lastPane ? A.capW * 3 : 0) - (A.topRow ? px(ui::DRAG_MIN) : 0) - A.rowH * ui::TAB_PLUS_W;
    float x0 = A.rowX0;
    if (A.firstPane) {
        // Profili: icona, nome del profilo in uso (se c'è, fino a PROFILE_NAME_MAX), ˅ (chrome.cpp).
        // Il blocco ⚙ profili ▯ sta sopra la barra laterale e il nome prende lo spazio che resta della sua
        // larghezza (a SIDE_MIN poco o niente: allora solo icona e ˅, il tooltip dice il nome). Con la barra
        // nascosta si conta la larghezza che avrebbe da visibile, così ▯ non scivola sotto il mouse quando
        // lo si clicca per mostrarla o nasconderla. Con la barra nascosta le schede vengono dopo il blocco: il nome prende al più lo
        // spazio che resta dopo le schede aperte, ognuna larga TAB_MIN, "+", DRAG_MIN e i pulsanti di sistema
        float profFixed = px(ui::GAP_S) * 2 + (float)F.lineH * 2 + px(ui::GAP_XS);
        float nameRoom = std::min(px(A.sidebar.width), sidebarMaxW(sideKeep())) - A.btnW * 2 - profFixed - px(ui::GAP_S);
        if (A.sidebar.w <= 0) {
            float tabsMin = px(ui::TAB_MIN) * (float)std::max<size_t>(1, A.tabs.size());
            nameRoom = std::min(nameRoom, right - x0 - A.btnW * 2 - profFixed - px(ui::GAP_S) * 2 - tabsMin);
        }
        A.profNameW = A.profile.empty() ? 0
                    : floorf(std::min({ px(ui::PROFILE_NAME_MAX), nameRoom, (float)textWidth(A.profile.c_str(), (int)A.profile.size()) }));
        if (std::min(px(ui::PROFILE_NAME_MAX), nameRoom) < (float)F.lineH) A.profNameW = 0; // lo spazio, non il nome: "Io" si vede
        if (A.profHoldW >= 0) A.profNameW = std::min(A.profNameW, A.profHoldW); // schede chiuse col mouse qui: non cresce
        A.profW = floorf(profFixed + (A.profNameW > 0 ? px(ui::GAP_S) + A.profNameW : 0));
        x0 += A.btnW * 2 + A.profW;
    }
    // Il primo riquadro comincia dopo la barra laterale (paneX), gli altri sono già a paneX (rowX0)
    A.tabStripX = std::max(A.paneX, x0) + px(ui::GAP_S);
    A.tabStripW = std::max(0.0f, right - A.tabStripX);
}

// Il mouse è sulla fila di schede del riquadro attivo (schede, spazio vuoto, pulsanti): le schede
// chiuse da qui tengono ferme le larghezze (tabClose). GetCursorPos: niente attese. WindowFromPoint:
// una finestra di un'altra app sopra la barra (sempre in primo piano, per esempio) non è la barra; a
// un'altra finestra non manda messaggi (WM_NCHITTEST solo a quelle di questo thread)
static bool titleMouseOver() {
    POINT p;
    if (!A.hwnd || !GetCursorPos(&p) || WindowFromPoint(p) != A.hwnd || !ScreenToClient(A.hwnd, &p)) return false;
    return p.x >= A.rowX0 && p.x < A.rowX1 && p.y >= A.tabY && p.y < A.tabY + A.tabH;
}

// Finita la serie di chiusure: schede e nome del profilo tornano alle loro larghezze. Anche quando
// cambia qualcosa che le larghezze tenute non sanno: una scheda nuova, un profilo aperto o salvato,
// le misure della finestra, la scala, la dimensione del testo, un'altra app davanti
static void titleHoldRelease() {
    if (A.tabHoldW <= 0 && A.profHoldW < 0) return;
    A.tabHoldW = 0;
    A.profHoldW = -1;
    titleLayout();
    A.dirty = true;
}

// Il mouse ha lasciato la barra del titolo. Dai movimenti e dalle uscite del mouse, nell'area
// client e fuori (input.cpp, chrome.cpp); senza tenuta esce subito
static void titleHoldCheck() {
    if (A.tabHoldW <= 0 && A.profHoldW < 0) return;
    if (!titleMouseOver()) titleHoldRelease();
}

// Lo spazio che la barra laterale lascia a destra (sidebarMaxW, sidebarLayout): i minimi dei riquadri
// (si ferma lei, non loro; con un riquadro solo, PANE_MIN_W)
static float sideKeep() {
    return A.paneTree.empty() ? px(ui::PANE_MIN_W) : paneMinW(0);
}

static void layout() {
    if (g_inPane) { g_paneAfter.push_back(layout); return; } // App è l'anteprima (PaneScope): all'uscita
    if (g_paneOther) { g_paneLayout = true; return; }        // un riquadro non attivo (PaneOn): all'uscita
    A.rowH = rowHeightNow();
    A.topH = (float)(int)(A.rowH * ui::PATH_BAR);
    A.headH = A.rowH;
    A.statusH = A.rowH;
    A.sbW = px(ui::SCROLL_W);
    A.padX = px(ui::PAD_X);
    // Dall'alto: [schede] [barra del percorso] poi [barra laterale | intestazione + lista |
    // anteprima]. I due pannelli arrivano in fondo alla finestra; tra loro, sotto la lista, la barra
    // dei tempi (se scelta) e quella di stato, con il filtro: sono del corpo centrale.
    // Le schede sono sempre visibili: se comparissero alla seconda, il contenuto salterebbe in
    // basso proprio mentre si sta cliccando.
    // Con più riquadri (DESIGN §7) a destra della barra laterale c'è l'albero delle divisioni: ogni
    // riquadro ha le sue schede, la sua riga del percorso, la sua lista e la sua anteprima (paneLayout)
    A.tabH = floorf(A.rowH * ui::TAB_BAR);
    A.navW = floorf(A.rowH * ui::NAV_W);
    A.navMenuW = floorf(A.rowH * ui::NAV_MENU_W);
    // Fino in fondo alla finestra: il filtro e le barre in basso stanno a destra (render.cpp)
    sidebarLayout(A.tabH + A.topH, (float)G.h, sideKeep());
    A.timesH = A.timesBar ? A.rowH : 0;
    A.footH = A.statusH + A.timesH;
    panesLayout(); // i rettangoli, poi paneLayout per ogni riquadro (quelli non attivi nel loro PaneOn)
}

// Il layout del riquadro di App nel suo rettangolo (paneX…, da panesLayout): schede, riga del
// percorso, lista, anteprima, barre in fondo
static void paneLayout() {
    LayoutKeep keep = layoutKeep();
    titleLayout();
    A.pathY = A.tabY + A.tabH;
    A.bodyY = A.pathY + A.topH;
    A.listX = A.paneX;
    A.listTop = A.bodyY + A.headH;
    float right = A.paneX + A.paneW, bottom = A.paneY + A.paneH;
    // Anteprima a destra: dall'intestazione al fondo, la lista alla sua sinistra. In basso: sotto le
    // barre della lista, larga quanto la lista, fino al fondo
    float ps = previewSize();
    if (A.prevBottom) {
        A.prevX = A.listX;
        A.prevW = ps > 0 ? right - A.listX : 0;
        A.prevH = ps;
        A.prevY = bottom - ps;
        A.listR = right;
    } else {
        A.prevW = ps;
        A.prevX = right - ps;
        A.prevY = A.bodyY;
        A.prevH = ps > 0 ? bottom - A.bodyY : 0;
        A.listR = A.prevX;
    }
    A.footY = A.prevBottom && A.prevW > 0 ? A.prevY : bottom;
    A.listH = std::max(0.0f, A.footY - A.listTop - A.footH);
    fltLayout();
    A.fltW = A.fltWant;
    layoutItems(false, keep);
}

// Bordo b tra due colonne: quello a sinistra della colonna b (COL_*, tableColBorderX del motore).
// Ogni bordo comanda la colonna alla sua destra: colChosen è il valore scelto (impostazioni.txt),
// colShown la larghezza mostrata adesso.
// Oltre ai bordi delle colonne si trascinano con lo stesso gesto quelli dei pannelli (barra
// laterale, anteprima): cursore ↔, Esc torna a prima, si salva al rilascio (listmouse.cpp).
enum { EDGE_SIDE = COL_COUNT, EDGE_PREVIEW };
static float& colChosen(int b) {
    return b < COL_COUNT ? A.colW[b] : b == EDGE_SIDE ? sidebarChosen() : A.prevBottom ? A.prevHeight : A.prevWidth;
}
static float colShown(int b) {
    return b < COL_COUNT ? A.colWd[b] : b == EDGE_SIDE ? sidebarShown() : A.prevBottom ? A.prevH : A.prevW;
}
// Bordo di un pannello sotto il mouse: EDGE_SIDE, EDGE_PREVIEW o -1. Barra laterale con
// sidebarEdgeAt del motore (la lista ha GAP_S di margine). Anteprima per tutto il suo lato:
// COL_GRIP verso il pannello, solo GAP_XS verso la lista per non prendere la barra di scorrimento
// (in basso, quella orizzontale di Elenco).
static int panelEdgeAt(int x, int y) {
    float grip = px(ui::COL_GRIP), in = px(ui::GAP_XS);
    if (sidebarEdgeAt(x, y)) return EDGE_SIDE;
    if (y < A.bodyY || A.prevW <= 0) return -1;
    if (A.prevBottom) {
        if (x >= A.prevX && x < A.prevX + A.prevW && y >= A.prevY - in && y < A.prevY + grip) return EDGE_PREVIEW;
    } else if (x >= A.prevX - in && x < A.prevX + grip && y < A.prevY + A.prevH) {
        return EDGE_PREVIEW;
    }
    return -1;
}
// Il bordo b si trascina in verticale (quello dell'anteprima in basso) e non in orizzontale
static bool edgeVertical(int b) { return b == EDGE_PREVIEW && A.prevBottom; }
static int colBorderAt(int x, int y) {
    if (A.zoom != ZOOM_DETAILS) return -1; // in Elenco e Icone l'intestazione ha solo le etichette per ordinare
    if (y < A.bodyY || y >= A.listTop || x < A.listX || x >= A.listR - A.sbW) return -1;
    return tableColBorderAt(kCols, A, x, A.padX);
}
// Colonna dell'intestazione sotto x; in Elenco e Icone l'etichetta (sortX, dal disegno), -1 fuori
static int colAt(int x) {
    if (A.zoom != ZOOM_DETAILS) {
        for (int i = 0; i < A.sortN; i++)
            if (x >= A.sortX[i] - px(ui::GAP_S) && x < A.sortX[i + 1] - px(ui::GAP_XL) + px(ui::GAP_S)) return A.sortC[i];
        return -1;
    }
    return tableColAt(kCols, A, x, A.padX);
}

// L'imbuto del filtro nell'intestazione di Dettagli, con le funzioni del motore (core/table-cols.cpp):
// il rettangolo cliccabile della colonna c, la colonna dell'imbuto sotto il punto (solo dove si vede)
// e la colonna con filtro la cui intestazione è sotto il punto (l'imbuto compare lì); -1 se nessuna
static Box colGlyphBox(int c) { return tableGlyphBox(kCols, A, A, colHead(), c, A.padX); }
static int colGlyphAt(int x, int y) {
    if (A.zoom != ZOOM_DETAILS) return -1;
    return tableGlyphAt(kCols, A, A, A, colHead(), x, y, A.padX, colFltMenu());
}
static int colFilterHeadAt(int x, int y) {
    if (A.zoom != ZOOM_DETAILS) return -1;
    return tableFilterHeadAt(kCols, A, A, colHead(), x, y, A.padX);
}

// Scorrimento automatico trascinando oltre un bordo (rettangolo della lista, selezione nell'anteprima):
// righe per passo del timer, col segno di d (dove sta il mouse rispetto al bordo), più veloce quanto più il
// mouse è lontano, fino a MARQUEE_SCROLL_MAX volte. unit: l'altezza di una riga
static float dragScrollRows(float d, float unit) {
    return (d < 0 ? -1 : 1) * ui::DRAG_SCROLL * std::min(ui::MARQUEE_SCROLL_MAX, 1 + fabsf(d) / unit);
}

// --- scorrimento e gruppi: le voci stanno su linee (righe; colonne in Elenco), che scorrono lungo un
// asse; ogni gruppo (tableGroupsBuild da applyFilter) è un'intestazione e le sue linee. La geometria è
// del motore (core/table-rows.cpp) sulla lista di App, con l'asse della vista di adesso (lines(),
// app.h): qui i nomi con cui la usa [z]f
static float lineLen() { return tableLineLen(lines()); }
static float viewLen() { return tableViewLen(lines()); }
static float groupHeadLen() { return tableGroupHeadLen(lines()); }
static int groupLines(const Group& g) { return tableGroupLines(lines(), g); }
static void groupsPlace() { tableGroupsPlace(A, lines()); }
static int groupOf(int vi) { return tableGroupOf(A, vi); }
static int groupAtLen(float a) { return tableGroupAtLen(A, a); }
static float itemAlong(int vi) { return tableItemAlong(A, lines(), vi); }
static float maxScroll() { return tableMaxScroll(A, lines()); }
static void clampScroll() { tableClampScroll(A, lines()); }
// Rotellina sulla lista di App (anche l'anteprima nel suo PaneScope), con lo scorrimento morbido.
// Icone: una riga di voci a scatto; Elenco: una colonna (scorre in orizzontale)
static void listWheel(float lines) {
    A.scrollTarget -= lines * (gridView() ? A.cellH : listView() ? A.cellW : A.rowH * ui::WHEEL_LINES);
    clampScroll();
    A.dirty = true;
}

// Di quanto lo scorrimento sposta le voci (pixel interi): in y, in Elenco in x
static void scrollOffset(float& ox, float& oy) { tableScrollOffset(A, lines(), ox, oy); }

// --- voci: un solo posto per "rettangolo di una voce" e "voce sotto il punto" ----------------
// Dettagli, Elenco e Icone passano da qui (in Dettagli: una colonna alta una riga).
// Rettangolo della voce vi nel contenuto, senza scorrimento: x come nella finestra, y da 0 =
// inizio della lista. Nella finestra: (x - ox, listTop + y - oy), con scrollOffset.
static Box itemRect(int vi) {
    int k = vi % A.perLine;
    float along = itemAlong(vi), cross = 0;
    if (!A.groups.empty()) { // k dall'inizio del gruppo; in Elenco sotto la riga delle intestazioni
        k = (vi - A.groups[groupOf(vi)].first) % A.perLine;
        if (listView()) cross = A.rowH;
    }
    if (listView()) return { A.cellX + along, cross + k * A.cellH, A.cellW, A.cellH };
    return { A.cellX + k * A.cellW, along, A.cellW, A.cellH };
}
// Fondo di hover, selezione e cursore: in Dettagli con un margine di GAP_S ai lati, in Elenco di
// GAP_XS ai lati (le colonne non si toccano, le righe sì), in Icone di GAP_XS tutto intorno
static Box itemBg(int vi) {
    Box b = itemRect(vi);
    if (A.zoom == ZOOM_DETAILS) return { A.listX + px(ui::GAP_S), b.y, b.w - px(ui::GAP_S) * 2, b.h };
    float m = px(ui::GAP_XS);
    if (listView()) return { b.x + m, b.y, b.w - m * 2, b.h };
    return { b.x + m, b.y + m, b.w - m * 2, b.h - m * 2 };
}
// Elenco: icona, inizio e fine del nome di una voce (x come itemRect). Icona e nome stanno nella
// colonna dove stanno nella riga di Dettagli (A.iconX, A.nameX, misurati dal disegno)
struct RowParts { float iconX, nameX, nameEnd; };
static RowParts listParts(int vi) {
    Box b = itemRect(vi), bg = itemBg(vi);
    float d = b.x - A.cellX;
    return { A.iconX + d, A.nameX + d, bg.x + bg.w - px(ui::GAP_S) };
}
// Griglia: riquadro della miniatura e spazio del nome di una voce (stesse coordinate di itemRect)
struct CellParts { Box thumb, name; };
static CellParts gridParts(int vi) {
    Box b = itemRect(vi);
    float pad = px(ui::GAP_M), tx = floorf(b.x + (b.w - A.thumbPx) * 0.5f), ny = b.y + pad + A.thumbPx + px(ui::GAP_S);
    return { { tx, b.y + pad, A.thumbPx, A.thumbPx }, { b.x + px(ui::GAP_S), ny, b.w - px(ui::GAP_S) * 2, b.y + b.h - pad - ny } };
}

// Voce sotto il punto (coordinate della finestra), -1 se nessuna
static int itemAt(int x, int y) {
    if (y < A.listTop || y >= A.listTop + A.listH || x < A.listX || x >= itemsRight()) return -1;
    float ox, oy;
    scrollOffset(ox, oy);
    float cx = x + ox - A.cellX, cy = y - A.listTop + oy;
    float along = listView() ? cx : cy, cross = listView() ? cy : cx;
    int first = 0, n = (int)A.view.size();
    if (!A.groups.empty()) { // il gruppo lungo l'asse; fuori dalle sue voci (intestazione, spazio tra i gruppi) nessuna
        const Group& g = A.groups[groupAtLen(along)];
        along -= g.at + groupHeadLen();
        if (listView()) cross -= A.rowH;
        if (along < 0 || cross < 0) return -1;
        first = g.first;
        n = g.n;
    }
    int line = (int)floorf(along / lineLen()), k = listView() ? (int)floorf(cross / A.cellH) : gridView() ? (int)floorf(cross / A.cellW) : 0;
    if (line < 0 || k < 0 || k >= A.perLine) return -1;
    int i = line * A.perLine + k;
    return i < n ? first + i : -1;
}
// Intestazione di gruppo sotto il punto (coordinate della finestra): l'indice in A.groups, -1 se nessuna
static int groupHeadAt(int x, int y) { return tableGroupHeadAt(A, lines(), x, y); }
// Le voci che stanno, anche in parte, tra a0 e a1 lungo l'asse (contenuto): da first a last escluso
static void itemsInSpan(float a0, float a1, int& first, int& last) { tableItemsInSpan(A, lines(), a0, a1, first, last); }
// Prima voce visibile (per tenerla in vista quando cambia la geometria)
static int firstVisibleItem() { return tableFirstVisible(A, lines()); }
static void scrollToItem(int vi) { tableScrollToItem(A, lines(), vi); }
// Il cursore, con lo scorrimento s, si vede tutto (whole) o almeno in parte
static bool cursorInView(float s, bool whole) { return tableCursorInView(A, lines(), s, whole); }
// Il cursore in vista, da tastiera e a ogni cambio di geometria (layoutItems)
static void ensureVisible() { tableEnsureVisible(A, lines()); }
// Il richiamo di tableEnsureVisible: una voce in rinomina più alta della lista (Icone grandi in una
// lista bassa) si mostra dal fondo, dove sta la casella sul nome
static bool appRowShowEnd(uint32_t row) { return A.renaming && gridView() && (int)row == A.renameEntry; }

// ---------------------------------------------------------------------------
// Selezione multipla
// ---------------------------------------------------------------------------

// La selezione è del motore (core/table-rows.cpp) sulla tabella di App: le righe sono le voci di
// A.cur, gli intervalli indici della vista
static inline bool isSel(uint32_t ei) { return tableIsSel(A, ei); }
static void selReset() { tableSelReset(A, A.cur ? A.cur->e.size() : 0); }
static void selClear() { tableSelClear(A); }
static int viewIndexOf(int ei) { return tableViewIndexOf(A, ei); }
static void selOnly(int vi) { tableSelOnly(A, vi); }
static void selRange(int a, int b) { tableSelRange(A, a, b); } // indici di vista, inclusi
// Le voci selezionate che si vedono e, con bytes, la loro dimensione (le cartelle non contano)
static int selCount(uint64_t* bytes) {
    if (!bytes) return tableSelCount(A);
    uint64_t b = 0;
    int n = tableSelEach(A, [&b](uint32_t ei) { if (!(A.cur->e[ei].attr & FILE_ATTRIBUTE_DIRECTORY)) b += A.cur->e[ei].size; });
    *bytes = b;
    return n;
}
// Toglie dalla selezione ciò che il filtro nasconde: le operazioni future agiranno solo su ciò che si vede
static void selKeepVisible() { tableSelKeepVisible(A); }

// Filtro o gruppi per una data: alla prossima mezzanotte locale la vista si rifà (timer 19,
// onDayChange), perché colCtxInit calcola "Oggi", "Ieri"… solo quando si filtra. Senza date nella
// vista il timer è spento: a riposo nessun lavoro. Della lista di App, non dell'anteprima di una
// cartella (PaneScope: lo stato scambiato non è quello della lista)
static thread_local uint64_t g_dayEnd = 0; // la mezzanotte (FILETIME UTC) a cui scatta il timer 19; 0: spento
static void dayTimerUpdate() {
    if (g_inPane || !A.hwnd) return;
    if (!viewUsesDates()) {
        if (g_dayEnd) { KillTimer(A.hwnd, 19); g_dayEnd = 0; }
        return;
    }
    if (g_dayEnd) return; // già armato per la stessa mezzanotte
    g_dayEnd = nextLocalMidnight();
    FILETIME f;
    GetSystemTimeAsFileTime(&f);
    uint64_t now = fileTime64(f);
    SetTimer(A.hwnd, 19, g_dayEnd > now ? (UINT)((g_dayEnd - now) / 10000 + 1) : 0, nullptr); // al più 25 ore
}

// Applica i filtri all'ordine corrente (la tabella del motore, sulle voci di A.cur)
static void applyFilter() {
    double t0 = nowMs();
    FileRows rows(A.cur, viewCtxCols()); // una per filtro e gruppi: i totali delle cartelle si leggono una volta sola
    tableFilterInto(rows, A, A.view, -1);
    double t1 = nowMs();
    A.filterMs = t1 - t0;
    tableGroupsBuild(rows, A); // i gruppi dopo i filtri: un gruppo c'è solo se ha voci che passano
    groupsPlace();
    if (!A.groups.empty()) {
        A.groupMs = nowMs() - t1;
        if (A.groupMs > ui::LOG_MSG) hitchLog("gruppi lenti", (unsigned)A.view.size(), A.groupMs);
    }
    A.counts.dirty = true; // un filtro diverso può dare lo stesso numero di voci, ma non le stesse
    dayTimerUpdate();
    dropRetarget(); // la vista è cambiata: un trascinamento fermo sopra non punta più all'indice di prima
    mqFollow(true); // e l'inizio di un rettangolo in corso segue la sua voce, dove è andata
}
static bool filtering() { return !A.filter.empty() || A.colFilter.any(); }

static void rebuildView(bool keepSelection) {
    int before = A.cur ? selCount(nullptr) : 0;
    uint32_t selEntry = (keepSelection && A.sel >= 0 && A.sel < (int)A.view.size()) ? A.view[A.sel] : UINT32_MAX;
    applyFilter();
    A.sel = 0;
    if (selEntry != UINT32_MAX)
        for (int i = 0; i < (int)A.view.size(); i++)
            if (A.view[i] == selEntry) { A.sel = i; break; }
    // Selezione multipla: restano selezionate le voci ancora visibili.
    // Una sola voce selezionata è di fatto il cursore: col filtro digitato passa al primo risultato.
    selKeepVisible();
    if ((!keepSelection && before <= 1) || selCount(nullptr) == 0) selOnly(A.sel);
    clampScroll();
    ensureVisible();
}

// I filtri o i gruppi danno un risultato diverso senza che la lista debba seguire il cursore (un totale
// di cartella arrivato, un gruppo chiuso): come rebuildView, ma la lista non scorre verso il cursore.
// Il cursore uscito dalla vista resta allo stesso indice, o con closed (indice in A.groups, che
// chiudere un gruppo non cambia) va alla prima voce dei gruppi dopo quel gruppo: all'ultima voce
// prima, se dopo non ce ne sono di aperti. Se la selezione esce tutta dalla vista, si seleziona la
// voce al cursore, come rebuildView e listReload: non si resta senza nessuna voce selezionata
static void refilterQuiet(int closed = -1) {
    if (!A.cur) return;
    bool hadSel = selCount(nullptr) > 0;
    uint32_t selEntry = A.sel >= 0 && A.sel < (int)A.view.size() ? A.view[A.sel] : UINT32_MAX;
    applyFilter();
    int sel = -1;
    for (int i = 0; selEntry != UINT32_MAX && i < (int)A.view.size(); i++)
        if (A.view[i] == selEntry) { sel = i; break; }
    if (sel < 0) sel = closed >= 0 && closed < (int)A.groups.size() ? A.groups[closed].first : A.sel;
    A.sel = std::max(0, std::min(sel, (int)A.view.size() - 1));
    selKeepVisible();
    if (hadSel && selCount(nullptr) == 0) selOnly(A.sel);
    clampScroll();
    A.dirty = true;
}

// Timer 19, ora di sistema cambiata (WM_TIMECHANGE: timeChanged) o ritorno dalla sospensione: se è
// passata la mezzanotte, o l'ora è cambiata, la vista si rifà (e applyFilter riarma per la prossima);
// se il timer è scattato prima (o la sospensione l'ha spostato), si riarma per il resto
static void onDayChange(bool timeChanged) {
    if (!g_dayEnd || g_inPane) return; // nessuna data nella vista
    KillTimer(A.hwnd, 19);
    uint64_t end = g_dayEnd;
    g_dayEnd = 0;
    FILETIME f;
    GetSystemTimeAsFileTime(&f);
    if (!timeChanged && fileTime64(f) < end) { dayTimerUpdate(); return; }
    refilterQuiet();
}

// Clic sull'intestazione del gruppo g: lo chiude o lo apre (A.groupClosed, della scheda). La lista
// non scorre verso il cursore: l'intestazione resta sotto il mouse (i gruppi prima non cambiano);
// le voci selezionate di un gruppo chiuso escono dalla selezione, come col filtro
static void groupToggle(int g) {
    if (!A.cur || g < 0 || g >= (int)A.groups.size()) return;
    const TableValue v = A.groups[g].v;
    auto it = std::find_if(A.groupClosed.begin(), A.groupClosed.end(), [&](const TableValue& c) { return tableValueSame(c, v); });
    if (it != A.groupClosed.end()) A.groupClosed.erase(it);
    else A.groupClosed.push_back(v);
    refilterQuiet(g);
}

static void resort() {
    if (!A.cur) return;
    double t0 = nowMs();
    if (A.sortCol == COL_SIZE) dirSizeFill(A.cur); // le cartelle col totale già contato
    sortListing(A.cur, A.order, A.sortCol, A.sortDesc);
    A.sortMs = nowMs() - t0;
    rebuildView(true);
}

static bool parentOf(std::wstring p, std::wstring& parent, std::wstring& child);

static void navigate(const std::wstring& path, int history, const std::wstring& selectName, bool refresh = false) {
    if (g_inPane) {
        // Dall'anteprima di una cartella (PaneScope): la lista principale si muove all'uscita. Aprire
        // una sua voce (cartella, zip) non scende nell'anteprima e non sposta la lista: la apre in una
        // nuova scheda in background, come il clic centrale (scelta con Zyruel: per ora niente
        // navigazione dentro l'anteprima)
        std::wstring here = A.cur ? A.cur->path : L"", p = path, s = selectName, parent, child;
        if (s.empty() && !refresh && parentOf(p, parent, child) && !_wcsicmp(parent.c_str(), here.c_str())) {
            g_paneAfter.push_back([p] { tabNew(p, false); });
            return;
        }
        g_paneAfter.push_back([p, history, s, refresh] { navigate(p, history, s, refresh); });
        return;
    }
    std::unique_ptr<ListRequest> r(new ListRequest{ A.hwnd, A.gen = workGen(), path, A.sortCol, A.sortDesc, refresh });
    if (refresh) {
        A.refreshAgain = false; // la lettura che parte ora vede già tutti i cambiamenti arrivati finora
        A.refreshInFlight = workStart<listRun>(r);
        return;
    }
    // La generazione nuova scarta la ricarica in corso, e durante il caricamento requestRefresh non
    // rilegge: se la cartella nuova non si apre si resta in questa, che va riletta (refreshAgain,
    // onListing ramo d'errore). Prima un cambiamento arrivato intanto si perdeva, e con lui la voce
    // attesa di una Nuova cartella, che restava per una rilettura molto più tardi
    if (A.refreshInFlight) A.refreshAgain = true;
    A.refreshInFlight = false;
    A.loading = true;
    A.loadStart = nowMs();
    A.loadPath = path;
    A.pendingHistory = history;
    A.pendingSelect = selectName;
    if (!workStart<listRun>(r)) A.loading = false;
    SetTimer(A.hwnd, 2, ui::LOADING_AFTER, nullptr); // per mostrare "caricamento…" se è lento
}

// La rete non ha risposto (server spento, condivisione o connessione sparita)
static bool netDown(DWORD e) {
    switch (e) {
    case ERROR_BAD_NETPATH: case ERROR_UNEXP_NET_ERR: case ERROR_NETNAME_DELETED: case ERROR_BAD_NET_NAME:
    case ERROR_SEM_TIMEOUT: case ERROR_CONNECTION_UNAVAIL: case ERROR_NO_NET_OR_BAD_PATH: case ERROR_NO_NETWORK:
    case ERROR_NETWORK_UNREACHABLE: case ERROR_HOST_UNREACHABLE: case ERROR_CONNECTION_ABORTED: case ERROR_NOT_CONNECTED:
        return true;
    default: return false;
    }
}
// La condivisione intera non si apre: la rete non risponde o il server rifiuta le credenziali (1326,
// provato con un server raggiungibile). Non dice niente della cartella, che c'è ancora quando si può
// entrare. "Accesso negato" no: può riguardare una cartella sola.
static bool netBlocked(DWORD e) { return netDown(e) || e == ERROR_LOGON_FAILURE; }

// file: l'errore è di un file (un preferito-file), non di una cartella
static const wchar_t* errText(DWORD e, bool file = false) {
    // 67 è anche una condivisione scritta male su un server acceso: il suo testo, ma resta in netDown
    // (la voce prende il glifo come per una condivisione sparita)
    if (e != ERROR_BAD_NETPATH && e != ERROR_BAD_NET_NAME && netDown(e)) return L"Rete non raggiungibile";
    switch (e) {
    case ERROR_LOGON_FAILURE:    return L"Il server non accetta le credenziali";
    case ERROR_ACCESS_DENIED:    return L"Accesso negato";
    case ERROR_PATH_NOT_FOUND:
    case ERROR_FILE_NOT_FOUND:   return L"Percorso non trovato";
    case ERROR_DIRECTORY:        return L"Non è una cartella";
    case ERROR_NOT_READY:        return L"Dispositivo non pronto";
    case ERROR_BAD_NETPATH:      return L"Percorso di rete non trovato";
    case ERROR_BAD_NET_NAME:     return L"Condivisione non trovata";
    case ERROR_INVALID_NAME:     return L"Nome non valido";
    case ERROR_BAD_FORMAT:       return L"Archivio zip non valido o non supportato";
    default:                     return file ? L"Impossibile aprire il file" : L"Impossibile aprire la cartella";
    }
}

// La cartella p non si legge (err). Un'unità o un percorso di rete scollegato lo dice la sua voce
// nella barra laterale (glifo e tooltip): l'avviso serve solo se nessuna voce visibile lo mostra
// file: p è un file (un preferito-file che non si apre), per il testo
static void listErrNotice(const std::wstring& p, DWORD err, bool file = false) {
    if (sideNetResult(p, err)) return;
    wchar_t buf[512];
    _snwprintf(buf, 511, L"%s: %s (codice %lu)", errText(err, file), p.c_str(), (unsigned long)err);
    buf[511] = 0;
    A.noticeKeep = false; // questo errore sostituisce l'avviso che doveva restare
    notice(buf, false);
}


// Dal Listing vecchio (o) a quello nuovo (l) della stessa cartella riletta, per nome minuscolo
// (buildLower): i flag di selezione, rifatti alla misura di l, e gli indici di voce in idx (ancora,
// voce in rinomina, cursore, partenza del rettangolo), -1 se la voce non c'è più. true se c'era una
// selezione. Un posto solo per listReload e mqReload (il rettangolo in corso).
// Le due letture hanno le voci nello stesso ordine: una voce si riconosce confrontando il suo nome con
// quello che in o viene al suo posto. Le poche fuori posto (aggiunte, o dopo voci tolte) si cercano
// scorrendo o; se sono tante, la tabella dei nomi selezionati, fatta una volta, con viste sui nomi di
// o (vive fino alla fine). Con stringhe copiate e la tabella per ogni voce, WinSxS tutta selezionata
// (30.734 voci) costava 22–28 ms sul thread UI a ogni ricarica (2/12). In una cartella che distingue
// maiuscole e minuscole due nomi minuscoli possono coincidere: il confronto tiene la selezione della
// voce, la tabella (come prima) le seleziona tutte e due
static bool remapByName(const Listing* o, const Listing* l, std::vector<uint8_t>& flags, std::initializer_list<int*> idx) {
    size_t on = std::min(flags.size(), o->e.size());
    bool anySel = false;
    for (size_t i = 0; i < on && !anySel; i++) anySel = flags[i] != 0;
    std::vector<std::wstring_view> want;
    want.reserve(idx.size());
    bool anyIdx = false;
    for (int* p : idx) {
        bool in = *p >= 0 && *p < (int)o->e.size();
        want.push_back(in ? std::wstring_view(o->lowerName(o->e[*p])) : std::wstring_view());
        anyIdx |= in;
        *p = -1;
    }
    std::vector<uint8_t> nf(l->e.size(), 0);
    if (!anySel && !anyIdx) { flags.swap(nf); return false; }
    std::unordered_set<std::wstring_view> names;
    bool namesBuilt = false;
    const size_t osz = o->e.size();
    size_t j = 0;       // la voce di o che dovrebbe venire ora: le due letture hanno lo stesso ordine, salvo voci aggiunte o tolte
    size_t skipped = 0; // voci di o prima di j saltate (tolte, o più avanti in l): solo allora serve cercare indietro
    int scans = 0;      // voci fuori posto cercate scorrendo o: oltre kScans conviene la tabella
    const int kScans = 8;
    for (size_t i = 0; i < l->e.size(); i++) {
        const wchar_t* nl = l->lowerName(l->e[i]);
        std::wstring_view n = nl;
        if (anySel) {
            size_t m = SIZE_MAX;
            bool known = true; // m dice se la voce c'era in o
            if (j < osz && !wcscmp(nl, o->lowerName(o->e[j]))) m = j;
            else if (j >= osz && !skipped) {} // dopo l'ultima di o, senza voci saltate: aggiunta
            else if (scans < kScans) { // tolte (più avanti in o), aggiunte (non c'è) o, di rado, spostate (più indietro)
                scans++;
                for (size_t k = j; k < osz && m == SIZE_MAX; k++) if (!wcscmp(nl, o->lowerName(o->e[k]))) m = k;
                for (size_t k = 0; k < j && skipped && m == SIZE_MAX; k++) if (!wcscmp(nl, o->lowerName(o->e[k]))) m = k;
            } else known = false;
            if (m != SIZE_MAX) { // la stessa voce: un nome c'è una volta sola
                nf[i] = m < on && flags[m];
                if (m >= j) { skipped += m - j; j = m + 1; }
                else skipped--; // una saltata ritrovata più avanti in l: j resta
            } else if (!known) {
                if (!namesBuilt) {
                    namesBuilt = true;
                    for (size_t s = 0; s < on; s++) if (flags[s]) names.insert(o->lowerName(o->e[s]));
                }
                nf[i] = names.count(n) ? 1 : 0;
            }
        }
        size_t k = 0;
        for (int* p : idx) {
            if (*p < 0 && !want[k].empty() && want[k] == n) *p = (int)i;
            k++;
        }
    }
    flags.swap(nf);
    return anySel;
}

// La stessa cartella riletta (l) nella lista di App: la principale (applyRefresh) o, nel suo
// PaneScope, l'anteprima (pvPaneSet). Restano filtro e scorrimento; selezione, cursore, ancora e voce
// in rinomina si ritrovano per nome (minuscolo: buildLower). selectAfter: dopo una rinomina, una
// nuova cartella, Annulla o una copia "nome (2)", la voce su cui mettere il cursore (renameAfter: da
// rinominare; noteIfHidden: l'avviso se c'è ma non si vede; quiet, con la nota: solo l'avviso, il
// cursore resta dov'è); se la lettura non la contiene ancora, resta per la prossima
static void listReload(Listing* l, std::wstring& selectAfter, bool& renameAfter, std::wstring& noteIfHidden, bool quiet) {
    int oldSel = A.sel;
    Listing* old = A.cur; // vive fino a remapByName e mqReload
    // Cursore (una posizione nella vista) e voce in rinomina come voci, da ritrovare per nome. La voce in
    // rinomina è la sua: il cursore può essersi spostato durante la rinomina
    int curEntry = old && A.sel >= 0 && A.sel < (int)A.view.size() ? (int)A.view[A.sel] : -1;
    int renameEntry = old && A.renaming ? A.renameEntry : -1;
    // La destinazione di un collegamento premuta e non ancora rilasciata (Download che riceve file):
    // senza ritrovarla il rilascio vedrebbe un'altra lista e il clic non aprirebbe la cartella
    bool linkHere = old && A.linkPress >= 0 && A.linkPressFor == old->id;
    int linkEntry = linkHere && A.linkPress < (int)A.view.size() ? (int)A.view[A.linkPress] : -1;
    A.cur = l;
    A.order.swap(l->order);
    std::vector<uint32_t>().swap(l->order);
    applyFilter();
    bool hadSel = false;
    if (old) {
        hadSel = remapByName(old, l, A.selFlags, { &A.anchor, &renameEntry, &curEntry, &linkEntry });
        mqReload(old, l); // un rettangolo in corso: la sua selezione di prima del clic e il punto di partenza
    } else {
        selReset();
    }
    delete old;

    if (linkHere) { A.linkPressFor = l->id; A.linkPress = viewIndexOf(linkEntry); }
    selKeepVisible();
    A.sel = viewIndexOf(curEntry);
    if (A.sel < 0) A.sel = std::max(0, std::min(oldSel, (int)A.view.size() - 1)); // eliminata: resta lì
    // Sparita la selezione (eliminata da fuori, Canc): si seleziona la voce che ne prende il posto.
    // Senza selezione prima (Ctrl+clic l'ha tolta) resta senza: la ricarica non sceglie al posto dell'utente
    if (hadSel && !A.view.empty() && selCount(nullptr) == 0) selOnly(A.sel);
    clampScroll();

    // Prima la rinomina già aperta, poi quella della nuova cartella: beginRename imposta già la voce
    // giusta nella lista nuova, e questo controllo la rimetterebbe su un nome della lista vecchia
    if (A.renaming) { // la voce in rinomina esiste ancora? Il nome che si sta scrivendo resta
        A.renameEntry = renameEntry;
        if (A.renameEntry < 0) A.renaming = false;
    }
    selectAfterApply(selectAfter, renameAfter, noteIfHidden, quiet);
}

// La voce attesa (selectAfter, con gli stessi parametri di listReload) nella lettura che la lista di
// App ha ora (A.cur: la principale o, nel suo PaneScope, l'anteprima): cursore, rinomina o avviso.
// true se c'è, e non la si aspetta più; false: resta per la prossima rilettura
static bool selectAfterApply(std::wstring& selectAfter, bool& renameAfter, std::wstring& noteIfHidden, bool quiet) {
    const Listing* l = A.cur;
    if (selectAfter.empty() || !l) return false;
    std::wstring want = selectAfter;
    CharLowerBuffW(&want[0], (DWORD)want.size());
    bool found = false;
    for (int i = 0; i < (int)A.view.size(); i++)
        if (want == l->lowerName(l->e[A.view[i]])) {
            found = true;
            if (quiet && !noteIfHidden.empty()) break; // si vede: niente da dire, e il cursore è dell'utente
            A.sel = i;
            selOnly(i);
            ensureVisible();
            if (renameAfter) { renameAfter = false; beginRename(true); }
            break;
        }
    // C'è ma il filtro (o un gruppo chiuso) la nasconde: non la si aspetta più. Altrimenti, tolto
    // il filtro, una rilettura molto più tardi la selezionerebbe (e aprirebbe la rinomina) senza
    // motivo. Una voce col nome scelto da [z]f ("nome (2)") lo dice, o non si saprebbe dov'è
    if (!found) {
        uint32_t hit = 0;
        for (uint32_t i = 0; i < (uint32_t)l->e.size() && !found; i++)
            if (want == l->lowerName(l->e[i])) { found = true; hit = i; }
        if (found && !noteIfHidden.empty()) {
            // Il motivo vero: la voce non passa i filtri, o li passa ma il suo gruppo è chiuso
            // (la sorgente pronta solo per le colonne filtrate)
            FileRows rows(l, A.colFilter.cols());
            TableTest t;
            bool byFilter = tableTestInit(t, rows, A, -1) && !tableTestPass(t, rows, hit);
            notice(noteIfHidden + (byFilter ? L", nascosta dal filtro" : L", in un gruppo chiuso"), true);
        }
    }
    if (found) { selectAfter.clear(); renameAfter = false; noteIfHidden.clear(); }
    return found;
}

static void applyRefresh(Listing* l) {
    A.sortMs = l->sortMs;
    listReload(l, A.selectAfterRefresh, A.renameAfterRefresh, A.selectAfterNote, A.selectAfterQuiet);
    A.refreshCount++;
    A.refreshLatency = nowMs() - A.refreshStart;
    A.dirty = true;
}

// La voce attesa alla prossima rilettura (selectAfterRefresh: nuova cartella, rinomina, Annulla, copia
// "nome (2)") era della cartella di prima: si dimentica quando ne arriva un'altra o si cambia scheda,
// o una rilettura più tardi metterebbe il cursore (o la rinomina, o un avviso) su una voce con lo
// stesso nome in un'altra cartella
static void selectAfterForget() {
    A.selectAfterRefresh.clear();
    A.renameAfterRefresh = false;
    A.selectAfterNote.clear();
}

static void onListing(Listing* l) {
    // La lettura di un riquadro non attivo (panes.cpp): gli si consegna rendendolo attivo per un
    // momento. Dentro il PaneScope dell'anteprima non si scambia: all'uscita
    int pane = paneOfListGen(l->gen);
    if (pane >= 0) {
        if (g_inPane) { g_paneAfter.push_back([l] { onListing(l); }); return; }
        PaneOn on(pane);
        onListing(l);
        return;
    }
    // Risposta superata: chi ha cambiato la generazione ha già sistemato refreshInFlight (navigazione,
    // cambio di scheda) o ha lanciato una ricarica nuova, che è quella in corso (cartella spostata)
    if (l->gen != A.gen) { delete l; return; }
    if (l->refresh) A.refreshInFlight = false;
    if (l->refresh) {
        if (l->err) {
            std::wstring p = l->path;
            DWORD e = l->err;
            delete l;
            // La condivisione non si apre (rete giù, credenziali): la cartella c'è ancora, la lista resta
            // com'è e F5 riprova. Gli altri errori: la cartella non esiste più
            if (netBlocked(e)) listErrNotice(p, e);
            else folderGone(p);
            return;
        }
        sideNetResult(l->path, 0); // riletta (F5 dopo un errore di rete): la sua voce di rete è tornata
        std::wstring oldPath = A.cur ? A.cur->path : L"";
        applyRefresh(l);
        dirSizeForget(l->path); // è cambiato qualcosa qui dentro: il totale di qui e di sopra non vale più
        dirSizeQueueCurrent();
        linksQueueCurrent(); // collegamenti nuovi o cambiati (gli altri sono già arrivati con la lettura)
        // L'osservatore partito senza una lettura (cambio di scheda, F5 dopo un osservatore perso,
        // cartella seguita dopo uno spostamento: onDirMoved) confronta la data con questa, senza
        // ripartire: riavviarlo scarterebbe le sue notifiche in coda, come un secondo spostamento
        if (watchingPath(l->path)) {
            if (!A.watchChecked) watchCheck(l);
        } else if (_wcsicmp(oldPath.c_str(), l->path.c_str()) != 0) {
            startWatch(l->path, l);
        }
        if (oldPath != l->path) updateTitle(); // cartella seguita dopo uno spostamento, anche di sole maiuscole
        if (A.refreshAgain) { A.refreshAgain = false; requestRefresh(); }
        return;
    }
    A.loading = false;
    if (l->err) {
        listErrNotice(l->path, l->err);
        if (l->err == ERROR_PATH_NOT_FOUND || l->err == ERROR_FILE_NOT_FOUND || l->err == ERROR_DIRECTORY ||
            l->err == ERROR_INVALID_NAME)
            recentForget(l->path); // sparita: "Vai a" non la propone più (un'unità non pronta invece resta)
        bool first = !A.cur;
        // Non apriva proprio questa e la rete non risponde: rileggerla fallirebbe allo stesso modo,
        // con un secondo avviso. Gli altri errori sì: una cartella sparita porta a quella sopra (folderGone)
        bool same = A.cur && netBlocked(l->err) && _wcsicmp(A.cur->path.c_str(), l->path.c_str()) == 0;
        delete l;
        A.dirty = true;
        // Si resta nella cartella di prima, spostata intanto (onDirMoved): la si rilegge dove è
        // andata, come quando non si carica niente. Un avviso già lì (quello dell'errore, o l'esito di
        // un lavoro arrivato intanto) resta; se no (l'errore lo dice la voce di rete, listErrNotice),
        // "Cartella spostata"
        if (A.cur && !A.movedTo.empty()) {
            std::wstring to;
            to.swap(A.movedTo);
            A.refreshAgain = false;
            A.changeAt = 0;
            A.refreshStart = nowMs();
            if (A.note.text.empty() && _wcsicmp(to.c_str(), A.cur->path.c_str()) != 0) notice(L"Cartella spostata in " + to, true); // sole maiuscole: niente avviso (onDirMoved)
            watchTimerStop(); // la rilettura che parte ora copre le notifiche arrivate finora
            navigate(to, 0, L"", true);
        } else if (A.cur && A.refreshAgain) {
            // Si resta nella cartella di prima: i cambiamenti arrivati durante il caricamento
            // (navigate) (F12 misura la rilettura da qui, non dalla notifica di 20–45 s fa)
            A.refreshAgain = false;
            A.changeAt = 0;
            if (!same) { watchTimerStop(); requestRefresh(); }
        }
        if (first && !A.fellBack) { // il percorso iniziale non esiste: ripiego (una volta per riquadro) sulla cartella utente
            A.fellBack = true;
            std::wstring home = userHome();
            navigate(home.empty() ? L"C:\\" : home, 0, L"");
        }
        return;
    }
    // Dopo l'errore: se la cartella nuova non si apre si resta in quella di prima, con la sua voce
    // attesa. Riaperta la stessa cartella (clic sul suo preferito) la voce attesa resta: la
    // rilettura che l'aspettava è stata scartata dalla navigazione, e questa lettura la applica qui
    // sotto (se la contiene: altrimenti ne chiede un'altra).
    // Non se la navigazione chiede una voce sua (pendingSelect: la destinazione di un collegamento).
    // La voce ricordata da Indietro e Avanti invece cede: la Nuova cartella appena fatta, tornando
    // con Alt+← prima della rilettura, ha ancora la sua rinomina da far partire
    bool fromHistory = A.pendingHistory == 2 || A.pendingHistory == 3;
    bool keepAfter = A.cur && !A.selectAfterRefresh.empty() && (A.pendingSelect.empty() || fromHistory) &&
                     _wcsicmp(A.cur->path.c_str(), l->path.c_str()) == 0;
    if (!keepAfter) selectAfterForget();
    // I cambiamenti segnati durante l'apertura (refreshAgain) e il timer dell'osservatore armato da
    // uno di loro (onDirChanged) valgono per la cartella di prima: scattando dopo questa lettura il
    // timer rileggerebbe quella appena arrivata, che è fresca. Non se una notifica è arrivata dopo
    // la partenza della lettura: può dire un cambiamento che la lettura non ha visto, nella stessa
    // cartella riaperta (Nuova cartella e subito il clic sul suo preferito), in quella spostata
    // (A.movedTo), in una sua sottocartella (la data della sottocartella cambia) o nella cartella
    // sopra. Allora nel dubbio si rilegge: il timer resta e, se è già scattato durante la lettura
    // (refreshAgain), dopo startWatch. Una cartella che non c'entra non si rilegge anche se quella
    // lasciata cambia di continuo (un download in corso). Nel ramo d'errore li usa invece la
    // rilettura della cartella in cui si resta
    // Spostata in un'altra cartella (A.movedTo) conta sia dove era sia dove è andata: la cartella
    // sopra di prima ha ancora il suo nome nella lettura
    bool late = false;
    if (A.cur && A.changeLast >= A.loadStart) {
        auto related = [&](const std::wstring& watched) {
            std::wstring up, name;
            return samePath(watched, l->path) || (parentOf(l->path, up, name) && samePath(up, watched)) ||
                   (parentOf(watched, up, name) && samePath(up, l->path));
        };
        late = related(A.cur->path) || (!A.movedTo.empty() && related(A.movedTo));
    }
    bool again = late && A.refreshAgain;
    A.refreshAgain = false;
    if (!late) {
        if (A.changePending) watchTimerStop();
        A.changeAt = 0; // altrimenti la prossima ricarica senza notifica (F12) partirebbe da qui
    }
    // Si apriva la cartella spostata intanto (onDirMoved, A.movedTo) o una cartella dentro di lei: la
    // lettura è riuscita perché è finita prima dello spostamento, ma il percorso non c'è più. Le voci
    // valgono ancora (è la stessa cartella, altrove): cambia solo il percorso, prima che la lettura
    // diventi A.cur, così titolo, "Vai a", F5 e le schede usano quello nuovo. I cambiamenti dopo la
    // lettura li dice l'osservatore col confronto della data (sotto). Se intanto al posto della
    // vecchia ne è nata una nuova con lo stesso nome (uno strumento che rinomina e ricrea) e la
    // lettura ha letto quella, si va comunque dove è andata la cartella seguita: caso raro, lasciato così
    std::wstring rebased;
    if (A.cur && !A.movedTo.empty()) {
        const std::wstring& was = A.cur->path;
        size_t n = was.size();
        while (n > 0 && was[n - 1] == L'\\') n--;
        if (samePath(l->path, was)) rebased = A.movedTo;
        else if (insidePath(l->path, was)) rebased = A.movedTo + l->path.substr(n);
    }
    if (A.cur) {
        // Spostata durante il caricamento (onDirMoved): Indietro porta dove è andata
        HistStep from{ A.movedTo.empty() ? A.cur->path : A.movedTo, L"" };
        if (A.sel >= 0 && A.sel < (int)A.view.size()) from.sel = A.cur->name(A.cur->e[A.view[A.sel]]);
        if (A.pendingHistory == 1) { A.back.push_back(std::move(from)); A.fwd.clear(); }
        else if (A.pendingHistory == 2) { A.fwd.push_back(std::move(from)); }
        else if (A.pendingHistory == 3) { A.back.push_back(std::move(from)); }
        delete A.cur;
    }
    A.movedTo.clear();
    const std::wstring readPath = l->path; // viste.txt ha la cartella col percorso di quando si è letta
    if (!rebased.empty()) {
        if (l->zipLen) l->zipLen = (uint32_t)(l->zipLen + rebased.size() - l->path.size()); // lo zip è dentro: si sposta con lei
        l->path = rebased;
    }
    A.cur = l;
    A.fellBack = false; // una cartella letta: la prossima scheda senza cartella (una in attesa che non si apre) può ripiegare di nuovo
    recentVisit(l->path);
    sideNetResult(l->path, 0); // letta: la sua voce di rete, se era scollegata, è tornata
    A.order.swap(l->order);
    std::vector<uint32_t>().swap(l->order);
    A.sortMs = l->sortMs;
    A.listFade = 0; // la cartella nuova entra in dissolvenza
    A.rowFade = A.linkFade = HoverFade();
    A.linkHover = -1;
    if (A.noticeKeep) A.noticeKeep = false; // l'avviso spiega proprio questo cambio di cartella
    else if (A.noticeGen != l->gen) A.note.text.clear(); // non se è arrivato durante questo caricamento
    A.filter.clear();
    A.colFilter.clear(); // i filtri sono della cartella: cambiandola si tolgono tutti
    A.zoom = viewZoomOf(readPath, &A.groupCol); // vista e gruppi sono della cartella (viste.txt)
    A.groupClosed.clear(); // i gruppi chiusi sono della scheda finché resta nella cartella
    applyFilter();
    A.sel = 0;
    A.scrollY = A.scrollTarget = 0;
    if (!A.pendingSelect.empty()) {
        for (int i = 0; i < (int)A.view.size(); i++)
            if (_wcsicmp(l->name(l->e[A.view[i]]), A.pendingSelect.c_str()) == 0) { A.sel = i; break; }
    }
    selReset();
    selOnly(A.sel);
    A.renaming = false;
    A.menu.open = false;
    layout();
    ensureVisible();
    // Sole maiuscole cambiate (onDirMoved segue anche quelle): niente avviso
    if (!rebased.empty() && A.note.text.empty() && _wcsicmp(rebased.c_str(), readPath.c_str()) != 0)
        notice(L"Cartella spostata in " + rebased, true);
    // Riaperta la cartella che l'osservatore guarda già (il clic sul suo preferito, una scheda
    // tornata attiva a metà apertura, la cartella spostata intanto e seguita da onDirMoved): resta,
    // perché riavviarlo scarterebbe una notifica arrivata dopo la lettura e prima di qui, e
    // riaprirebbe la cartella (in rete anche secondi). Se è partito senza una lettura confronta la
    // data con questa
    if (!watchingPath(l->path)) startWatch(l->path, l);
    else if (!A.watchChecked) watchCheck(l);
    updateTitle();
    dirSizeQueueCurrent();
    linksQueueCurrent();
    // Se manca, questa lettura è partita prima che la voce ci fosse (Nuova cartella e subito il clic sul
    // preferito): l'osservatore appena ripartito non ha visto il cambiamento, si rilegge. Lo stesso
    // con una notifica arrivata durante la lettura (again, sopra). Dopo startWatch: anche un
    // cambiamento di adesso arriva. Una sola rilettura per le due cose
    bool reread = again;
    if (keepAfter && !selectAfterApply(A.selectAfterRefresh, A.renameAfterRefresh, A.selectAfterNote, A.selectAfterQuiet))
        reread = true;
    if (reread) {
        if (A.changePending) watchTimerStop(); // questa rilettura parte dopo la notifica: la copre
        requestRefresh();
    }
    A.dirty = true;
}

static std::wstring joinPath(const std::wstring& dir, const wchar_t* name) {
    if (dir.empty()) return name; // unità
    if (dir.back() == L'\\') return dir + name;
    return dir + L'\\' + name;
}

// Tipo dell'unità che contiene p secondo l'elenco drives (A.drives sul thread UI, o quello appena
// letto dal thread della barra laterale): \\server\… conta come rete, una lettera che non c'è come
// DRIVE_UNKNOWN. Solo testo, niente disco.
static UINT pathDriveType(const std::wstring& p, const std::vector<SideItem>& drives) {
    if (p.size() >= 2 && p[0] == L'\\' && p[1] == L'\\') return DRIVE_REMOTE;
    if (p.size() < 2 || p[1] != L':') return DRIVE_UNKNOWN;
    for (const SideItem& d : drives)
        if (d.drive && towupper(d.path[0]) == towupper(p[0])) return d.driveType;
    return DRIVE_UNKNOWN;
}
static bool slowDriveType(UINT t) { return t == DRIVE_REMOTE || t == DRIVE_CDROM; }

// Percorso su un'unità lenta: di rete (anche \\server\…) o ottica. Lì non si legge niente in
// background senza che l'utente lo chieda (dimensione delle cartelle), e le letture vanno dopo
// quelle locali ("Vai a", miniature, barra laterale). Decide dal tipo delle unità già noto
// (A.drives, riempito dal caricamento veloce della barra laterale): niente disco, ma solo sul thread UI.
static bool slowPath(const std::wstring& p) { return slowDriveType(pathDriveType(p, A.drives)); }
static bool appSlowPath(const std::wstring& p) { return slowPath(p); } // per l'aggiornamento (core/update.cpp)

// File solo online (OneDrive e simili): leggerne il contenuto lo scaricherebbe. Tooltip, anteprima e
// miniature devono dare la stessa risposta. 0x00400000 = RECALL_ON_DATA_ACCESS, 0x00040000 =
// RECALL_ON_OPEN (mancano negli SDK vecchi).
static bool onlineOnly(DWORD attr) { return (attr & (FILE_ATTRIBUTE_OFFLINE | 0x00400000 | 0x00040000)) != 0; }

// \\server\condivisione: sopra c'è solo \\server, che non si può elencare (niente ↑)
static bool uncShareRoot(std::wstring p) {
    while (p.size() > 2 && p.back() == L'\\') p.pop_back();
    if (p.size() < 3 || p[0] != L'\\' || p[1] != L'\\') return false;
    size_t a = p.find(L'\\', 2);
    return a != std::wstring::npos && p.find(L'\\', a + 1) == std::wstring::npos;
}

// Cartella che contiene p e nome di p lì dentro: per salire di livello e per "Apri percorso file"
// (links.cpp). La radice di un'unità sta in Questo PC (parent ""). Solo testo, niente disco.
static bool parentOf(std::wstring p, std::wstring& parent, std::wstring& child) {
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    if (p.size() <= 3 && p.size() >= 2 && p[1] == L':') { // radice di un'unità → Questo PC
        parent.clear();
        child = p.substr(0, 2) + L"\\";
        return true;
    }
    size_t k = p.find_last_of(L'\\');
    if (k == std::wstring::npos) return false;
    child = p.substr(k + 1);
    parent = p.substr(0, k);
    if (parent.size() == 2 && parent[1] == L':') parent += L'\\';
    return true;
}

static void goUp() {
    if (!A.cur || A.cur->path.empty() || uncShareRoot(A.cur->path)) return;
    std::wstring parent, child;
    if (parentOf(A.cur->path, parent, child)) navigate(parent, 1, child);
}

static void goBack() {
    if (A.back.empty()) return;
    HistStep s = std::move(A.back.back()); A.back.pop_back();
    navigate(s.path, 2, s.sel);
}

static void goForward() {
    if (A.fwd.empty()) return;
    HistStep s = std::move(A.fwd.back()); A.fwd.pop_back();
    navigate(s.path, 3, s.sel);
}

static void openSelected() {
    if (!A.cur || A.sel < 0 || A.sel >= (int)A.view.size()) return;
    const Entry& e = A.cur->e[A.view[A.sel]];
    std::wstring full = joinPath(A.cur->path, A.cur->name(e));
    if (e.attr & FILE_ATTRIBUTE_DIRECTORY) {
        navigate(full, 1, L"");
    } else if (g_inPane && !A.cur->zipLen && zipNameEnd(full, full.size())) { // uno zip nell'anteprima: in una nuova scheda, come una cartella
        navigate(full, 1, L""); // (dentro uno zip, uno zip è un file: si estrae, qui sotto)
    } else if (A.cur->zipLen) { // un file dentro uno zip: si estrae su un thread, poi si apre (zipout.cpp)
        zipJobStart(ZJ_OPEN, { A.view[A.sel] });
    } else if (zipNameEnd(full, full.size())) { // uno zip si apre come una cartella
        navigate(full, 1, L"");
    } else {
        shellOpenStart(full);
    }
}

// Dentro uno zip niente si modifica: le operazioni che scriverebbero lo dicono e non fanno niente
static bool zipReadOnly() {
    if (!A.cur || !A.cur->zipLen) return false;
    notice(L"L'archivio zip è in sola lettura", false);
    return true;
}
// Comandi della shell (Proprietà, Apri con, menu di Windows, terminale): dentro uno zip non ci sono
static bool zipNoShell() {
    if (!A.cur || !A.cur->zipLen) return false;
    notice(L"Non disponibile dentro un archivio zip", false);
    return true;
}

// Il punto sulla riga del percorso del riquadro attivo (segmenti, "›", spazio vuoto): il clic e il doppio clic la riconoscono allo stesso modo
static bool onPathBar(int x, int y) { return y >= A.pathY && y < A.pathY + A.topH && x >= A.rowX0 && x < A.rowX1; }

// Percorso dentro lo zip aperto (o un altro, a vista: un componente che finisce in ".zip"). Per le
// destinazioni di un trascinamento: in uno zip non si rilascia.
static bool pathInZip(const std::wstring& p) {
    if (A.cur && A.cur->zipLen && p.size() >= A.cur->zipLen && !_wcsnicmp(p.c_str(), A.cur->path.c_str(), A.cur->zipLen) &&
        (p.size() == A.cur->zipLen || p[A.cur->zipLen] == L'\\'))
        return true;
    return zipPathLike(p);
}

// %USERPROFILE%, ecc.; il testo com'è se non c'è niente da espandere. Anche dai thread
static std::wstring expandEnvVars(const std::wstring& p) {
    if (p.find(L'%') == std::wstring::npos) return p;
    wchar_t buf[2048];
    DWORD n = ExpandEnvironmentStringsW(p.c_str(), buf, 2048);
    return n && n <= 2048 ? std::wstring(buf) : p;
}

static std::wstring normalizePath(std::wstring p) {
    // spazi e virgolette (tipico di "Copia come percorso")
    while (!p.empty() && (p.back() == L' ' || p.back() == L'"')) p.pop_back();
    size_t a = p.find_first_not_of(L" \"");
    p = (a == std::wstring::npos) ? L"" : p.substr(a);
    p = expandEnvVars(p);
    for (auto& c : p) if (c == L'/') c = L'\\';
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    if (p.size() == 2 && p[1] == L':') p += L'\\';
    return p;
}

// Shift: estende dall'ancora · Ctrl: sposta solo il cursore · nessuno: seleziona solo la nuova voce
static void moveCursorTo(int vi, bool shift, bool ctrl) {
    if (A.view.empty()) return;
    vi = std::max(0, std::min((int)A.view.size() - 1, vi));
    if (shift) {
        int av = viewIndexOf(A.anchor);
        if (av < 0) { av = A.sel; A.anchor = (int)A.view[A.sel]; }
        if (!ctrl) selClear();
        selRange(av, vi);
    } else if (!ctrl) {
        selOnly(vi);
    }
    A.sel = vi;
    ensureVisible();
    A.dirty = true;
}

static void moveSel(int delta) {
    moveCursorTo(A.sel + delta, GetKeyState(VK_SHIFT) < 0, GetKeyState(VK_CONTROL) < 0);
}

// Frecce e pagine per linee, attraverso i gruppi (DESIGN, "La tabella"): del motore (core/table-rows.cpp)
static int lineStep(int vi, int dir) { return tableLineStep(A, lines(), vi, dir); }
static int pageStep(int vi, int dir, float dist) { return tablePageStep(A, lines(), vi, dir, dist); }

// ---------------------------------------------------------------------------
// Formattazione
// ---------------------------------------------------------------------------

static int fmtDate(uint64_t ft64, wchar_t* buf) {
    FILETIME ft = { (DWORD)ft64, (DWORD)(ft64 >> 32) }, lt;
    SYSTEMTIME st;
    FileTimeToLocalFileTime(&ft, &lt);
    FileTimeToSystemTime(&lt, &st);
    return _snwprintf(buf, 31, L"%02u/%02u/%04u %02u:%02u", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
}

static int fmtSize(uint64_t b, wchar_t* buf) {
    if (b < 1024) return _snwprintf(buf, 31, L"%llu B", (unsigned long long)b);
    const wchar_t* u[] = { L"KB", L"MB", L"GB", L"TB" };
    double v = (double)b / 1024.0;
    int i = 0;
    while (v >= 1024.0 && i < 3) { v /= 1024.0; i++; }
    int n = _snwprintf(buf, 31, v < 10 ? L"%.1f %s" : L"%.0f %s", v, u[i]);
    decimalComma(buf, n);
    return n;
}

// Tipo di unità (GetDriveTypeW) con le parole di Windows: lista di Questo PC, barra laterale e
// tooltip dicono la stessa cosa
static const wchar_t* driveKind(UINT t) {
    switch (t) {
    case DRIVE_FIXED:     return L"Disco locale";
    case DRIVE_REMOVABLE: return L"Unità rimovibile";
    case DRIVE_REMOTE:    return L"Unità di rete";
    case DRIVE_CDROM:     return L"Unità ottica";
    case DRIVE_RAMDISK:   return L"Disco RAM";
    case DRIVE_NETPLACE:  return L"Percorso di rete";
    default:              return L"Unità";
    }
}
