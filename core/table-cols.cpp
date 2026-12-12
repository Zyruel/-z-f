// [z] — la tabella, le colonne: definizioni, disposizione, larghezze, intestazione. I dati e le
// righe sono in core/table.h; qui le colonne che si vedono, da dove a dove, con quale titolo, e come
// cambiano larghezza (trascinando un bordo, adattandole al contenuto).
//
// Una tabella ha la colonna 0, che prende lo spazio che avanza (in [z]f Nome), e le altre a destra,
// nell'ordine di TableCols::order, ognuna larga quanto scelto (TableWin::colW). Con la finestra
// stretta cedono nell'ordine di TableCols::yield, ognuna fino a COL_MIN. Lo spazio PAD_X tra due
// testi sta nella colonna di sinistra; dopo una colonna allineata a destra in quella di destra.
// Quali colonne si vedono lo decide l'app (in [z]f colWanted: Questo PC, l'anteprima…), che mette
// le larghezze volute in TableLayout::colWd prima di tableColsPlace.

// Una colonna: titolo nell'intestazione, tooltip dell'ordinamento e dell'imbuto del filtro (nullptr:
// la colonna non ha filtro), chiave in impostazioni.txt (nella riga delle colonne e nella larghezza),
// testo allineato a destra, primo clic dal più grande o recente, larghezza predefinita (px a scala
// 100%; la colonna 0 non ne ha) e se si vede la prima volta
struct TableColDef {
    const wchar_t* title;
    const wchar_t* sortBy;
    const wchar_t* filterBy;
    const char* key;
    bool right;
    bool desc;
    float w;
    bool on;
};
// Le colonne di una tabella: le definizioni, l'ordine da sinistra dopo la colonna 0 e quello in cui
// cedono lo spazio (n - 1 voci ciascuno)
struct TableCols {
    const TableColDef* defs;
    int n;
    const int* order;
    const int* yield;
    const TableColDef& operator[](int c) const { return defs[c]; }
};

// La disposizione di una lista (in [z]f anche quella dell'anteprima di una cartella, che ha la sua):
// inizio e larghezza mostrata di ogni colonna dopo la 0; colWd 0: non si vede
struct TableLayout {
    float colX[TABLE_COLS] = {}, colWd[TABLE_COLS] = {};
};

// Le colonne di una finestra: larghezze scelte (px a scala 100%, in impostazioni.txt), quelle da
// mostrare (un bit per colonna), il bordo sotto il mouse e quello trascinato (la colonna alla sua
// destra; l'app può usare i numeri da n in su per altri bordi con lo stesso gesto, in [z]f i
// pannelli), il trascinamento (x di partenza, larghezza mostrata allora, valore scelto prima, per
// Esc); l'imbuto del filtro (la colonna sotto il mouse che lo mostra, l'imbuto stesso sotto il mouse,
// in dissolvenza); le misure di F12
struct TableWin {
    float colW[TABLE_COLS] = {};
    uint32_t colOn = 0;
    int colHover = -1, colDrag = -1;
    int colDragX0 = 0;
    float colDragW0 = 0, colDragSaved = 0;
    double colFitMs = 0;              // doppio clic sul bordo: adattamento al contenuto
    int colFltHead = -1, colFltGlyph = -1;
    HoverFade colFltFade;
    double colFltMenuMs = 0;          // apertura del menu del filtro, con i conteggi
};

// Le larghezze e le colonne mostrate della prima volta, dalle definizioni
static void tableWinInit(const TableCols& cols, TableWin& w) {
    w.colOn = 0;
    for (int c = 0; c < cols.n; c++) {
        w.colW[c] = cols[c].w;
        if (c > 0 && cols[c].on) w.colOn |= 1u << c;
    }
}

// Colonna con questa chiave di impostazioni.txt, -1 se nessuna (la colonna 0 non ne ha)
static int tableColByKey(const TableCols& cols, const std::wstring& k) {
    for (int c = 1; c < cols.n; c++) {
        const char* s = cols[c].key;
        size_t n = strlen(s);
        if (k.size() != n) continue;
        size_t i = 0;
        while (i < n && k[i] == (wchar_t)s[i]) i++;
        if (i == n) return c;
    }
    return -1;
}

// Le larghezze scelte in impostazioni.txt, una chiave per colonna dopo la 0:
//   colonna_<chiave>=150   px a scala 100% (trascinando il bordo, o col doppio clic che adatta)
// Arrivano anche alle altre finestre dell'app (shared, settingsShare)
static void settingsPut(std::string& d, std::string* shared, const std::string& k, const std::string& v); // core/settings.cpp, dopo
static void tableColsSettingsText(const TableCols& cols, const TableWin& win, std::string& d, std::string* shared) {
    for (int c = 1; c < cols.n; c++) settingsPut(d, shared, std::string("colonna_") + cols[c].key, std::to_string(lroundf(win.colW[c])));
}
// Una chiave letta da impostazioni.txt: true se è la larghezza di una colonna (anche se il numero non
// vale e resta la larghezza di prima: tra COL_MIN e COL_MAX)
static bool tableColsSettingsApply(const TableCols& cols, TableWin& win, const std::wstring& k, const std::wstring& v) {
    if (k.compare(0, 8, L"colonna_") != 0) return false;
    int c = tableColByKey(cols, k.substr(8)), w = _wtoi(v.c_str());
    if (c > 0 && w >= ui::COL_MIN && w <= ui::COL_MAX) win.colW[c] = (float)w;
    return c > 0;
}

// Le colonne dopo la 0 al loro posto. In lay.colWd l'app ha messo le larghezze volute (0: non si
// vede); se non stanno in room cedono nell'ordine di yield, ognuna fino a COL_MIN. Poi da right
// verso sinistra: ogni colonna comincia dove finisce quella prima (una nascosta, larga 0, comincia
// dove comincia la successiva)
static void tableColsPlace(const TableCols& cols, TableLayout& lay, float right, float room) {
    float mn = px(ui::COL_MIN), total = 0;
    for (int c = 1; c < cols.n; c++) total += lay.colWd[c];
    for (int i = 0; i < cols.n - 1; i++) {
        int c = cols.yield[i];
        if (lay.colWd[c] > 0 && total > room) {
            float w = std::max(mn, lay.colWd[c] - (total - room));
            total -= lay.colWd[c] - w;
            lay.colWd[c] = w;
        }
    }
    float x = right;
    for (int i = cols.n - 2; i >= 0; i--) {
        x -= lay.colWd[cols.order[i]];
        lay.colX[cols.order[i]] = x;
    }
}

// Colonna più a destra tra quelle mostrate, -1 se c'è solo la 0
static int tableColLast(const TableCols& cols, const TableLayout& lay) {
    for (int i = cols.n - 2; i >= 0; i--)
        if (lay.colWd[cols.order[i]] > 0) return cols.order[i];
    return -1;
}
// La colonna mostrata prima di c è allineata a destra: la 0 e le altre no
static bool tableColAfterRight(const TableCols& cols, const TableLayout& lay, int c) {
    int prev = -1;
    for (int i = 0; i < cols.n - 1 && cols.order[i] != c; i++)
        if (lay.colWd[cols.order[i]] > 0) prev = cols.order[i];
    return prev >= 0 && cols[prev].right;
}
// Testo della colonna c, da start a end. Lo spazio pad tra due testi sta nella colonna di sinistra
// (alla sua fine); dopo una allineata a destra sta in quella di destra (al suo inizio), così il
// testo allineato a destra arriva al bordo della sua colonna come quando è l'ultima, che finisce al
// margine della lista (lì il margine c'è già)
static float tableColStart(const TableCols& cols, const TableLayout& lay, int c, float pad) {
    return lay.colX[c] + (tableColAfterRight(cols, lay, c) ? pad : 0);
}
static float tableColEnd(const TableCols& cols, const TableLayout& lay, int c, float pad) {
    return lay.colX[c] + lay.colWd[c] - (c == tableColLast(cols, lay) || cols[c].right ? 0 : pad);
}
// Il bordo a sinistra della colonna b, a metà dello spazio tra il testo della colonna prima e il suo.
// Ogni bordo comanda la colonna alla sua destra
static float tableColBorderX(const TableCols& cols, const TableLayout& lay, int b, float pad) {
    return lay.colX[b] + (tableColAfterRight(cols, lay, b) ? 1 : -1) * floorf(pad * 0.5f);
}
// Il bordo sotto x (COL_GRIP per lato), -1 se nessuno: l'app ha già visto che il punto è
// nell'intestazione
static int tableColBorderAt(const TableCols& cols, const TableLayout& lay, int x, float pad) {
    for (int i = cols.n - 2; i >= 0; i--) {
        int c = cols.order[i];
        if (lay.colWd[c] > 0 && fabsf(x - tableColBorderX(cols, lay, c, pad)) <= px(ui::COL_GRIP)) return c;
    }
    return -1;
}
// La colonna dell'intestazione sotto x: la 0 fino al primo bordo
static int tableColAt(const TableCols& cols, const TableLayout& lay, int x, float pad) {
    for (int i = cols.n - 2; i >= 0; i--) {
        int c = cols.order[i];
        if (lay.colWd[c] > 0 && x >= tableColBorderX(cols, lay, c, pad)) return c;
    }
    return 0;
}
// La colonna con la freccia dell'ordinamento: quella dell'ordinamento se si vede, altrimenti la 0
static int tableColArrow(const TableCols& cols, const TableLayout& lay, int sortCol) {
    if (sortCol <= 0 || sortCol >= cols.n) return 0;
    return lay.colWd[sortCol] > 0 ? sortCol : 0;
}

// Titolo di una colonna nell'intestazione; arrow: con la freccia dell'ordinamento, nel verso desc
static std::wstring tableColTitle(const TableCols& cols, int c, bool arrow, bool desc) {
    std::wstring t = cols[c].title;
    if (arrow) t += desc ? L" \x2193" : L" \x2191";
    return t;
}

// Il titolo t della colonna c e l'imbuto del filtro nell'intestazione. L'imbuto sta a GAP_XS dal
// titolo, dalla parte dell'interno della colonna: a destra, a sinistra in una colonna allineata a
// destra. Così il titolo non si sposta quando compare; se non c'è posto il titolo finisce in "…".
// glyph: l'imbuto si vede
struct TableHeadParts { float textX, textEnd, glyphX; };
static TableHeadParts tableHeadParts(const TableCols& cols, const TableLayout& lay, int c, const std::wstring& t, bool glyph, float pad) {
    float x0 = tableColStart(cols, lay, c, pad), x1 = tableColEnd(cols, lay, c, pad), tw = (float)textWidth(t.c_str(), (int)t.size());
    float gw = glyph ? (float)F.lineH + px(ui::GAP_XS) : 0;
    TableHeadParts h;
    if (cols[c].right) {
        h.textEnd = x1;
        h.textX = std::max(x0 + gw, x1 - tw);
        h.glyphX = h.textX - gw;
    } else {
        h.textX = x0;
        h.textEnd = std::min(x0 + tw, x1 - gw);
        h.glyphX = h.textEnd + px(ui::GAP_XS);
    }
    return h;
}

// --- larghezze -----------------------------------------------------------------------------------
static void settingsSave(); // core/settings.cpp, dopo
static void tipHide();      // core/tooltip.cpp, dopo

// La misura w (px) di un bordo qualsiasi, tra mn e mx (mx sotto mn: vale mn), in chosen a scala 100%
// (px() la riporta esattamente a w). Restituisce la misura mostrata
static float tableEdgeSet(float& chosen, float w, float mn, float mx) {
    w = std::max(mn, std::min(floorf(w), std::max(mn, mx)));
    chosen = (w + 0.5f) / UI.scale;
    UI.dirty = true;
    return w;
}
// Lo spazio per la colonna c: room meno le altre colonne mostrate dopo la 0, tranne skip (in [z]f
// Destinazione, che cede lo spazio alle altre)
static float tableColMax(const TableCols& cols, const TableLayout& lay, int c, float room, int skip = -1) {
    float others = 0;
    for (int i = 0; i < cols.n - 1; i++) {
        int o = cols.order[i];
        if (o != c && o != skip) others += lay.colWd[o];
    }
    return room - others;
}
// La larghezza w per la colonna c, tra COL_MIN e mx (lo spazio che l'app le lascia: tableColMax, in
// [z]f anche Destinazione non più larga di Nome); restituisce la larghezza mostrata
static float tableColSetWidth(TableWin& win, int c, float w, float mx) {
    return tableEdgeSet(win.colW[c], w, px(ui::COL_MIN), mx);
}

// Il trascinamento di un bordo, lo stesso gesto per tutti i bordi: cursore ↔ (↕ se verticale), il
// bordo segue il mouse, tornato al punto di partenza vale la scelta di prima (non quella ristretta),
// Esc rimette la scelta di prima, si salva una volta sola al rilascio. La struttura E dell'app dice,
// per il bordo b (le colonne e, da n in su, altri bordi suoi: in [z]f FileEdges, con i pannelli):
//   float& chosen(b)  il valore scelto (impostazioni.txt);   float shown(b)  la misura mostrata;
//   bool vertical(b)  si trascina in verticale (conta y);     bool before(b)  il bordo sta dopo ciò
//                     che comanda (a destra: cresce verso destra; gli altri crescono verso sinistra);
//   void set(b, w)    imposta la misura w (con tableColSetWidth o tableEdgeSet, e ciò che l'app ci
//                     lega: in [z]f Destinazione che cede lo spazio);
//   void aside(b), void back(b), bool moved(b)  alla pressione mette da parte ciò che set cambia oltre
//                     a chosen, lo rimette, dice se è cambiato
template <class E> static void tableDragStart(TableWin& win, E& e, int b, int x, int y) {
    tipHide();
    win.colDrag = b;
    win.colDragX0 = e.vertical(b) ? y : x;
    win.colDragW0 = e.shown(b);
    win.colDragSaved = e.chosen(b);
    e.aside(b);
    SetCapture(UI.hwnd);
    SetCursor(LoadCursorW(nullptr, e.vertical(b) ? IDC_SIZENS : IDC_SIZEWE)); // con il mouse catturato WM_SETCURSOR non arriva
    UI.dirty = true;
}
template <class E> static void tableDragMove(TableWin& win, E& e, int x, int y) {
    int b = win.colDrag;
    int at = e.vertical(b) ? y : x;
    if (at == win.colDragX0) {
        e.chosen(b) = win.colDragSaved;
        e.back(b);
        UI.dirty = true;
        return;
    }
    float d = (float)(win.colDragX0 - at);
    e.set(b, win.colDragW0 + (e.before(b) ? -d : d));
}
// keep false (Esc): la scelta di prima. false se non si trascinava niente
template <class E> static bool tableDragEnd(TableWin& win, E& e, bool keep) {
    if (win.colDrag < 0) return false;
    int b = win.colDrag;
    float& v = e.chosen(b);
    win.colDrag = -1;
    if (!keep) { v = win.colDragSaved; e.back(b); }
    else if (v != win.colDragSaved || e.moved(b)) settingsSave();
    if (GetCapture() == UI.hwnd) ReleaseCapture();
    UI.dirty = true;
    return true;
}

// Doppio clic sul bordo della colonna c: si adatta al testo più largo tra il titolo (con la freccia
// dell'ordinamento) e quelli che la sorgente R dà per le righe della vista:
//   rows.fitTexts(c, view, fn)  chiama fn(s, n, digits) per ogni testo da misurare. Non per forza uno
//                               per riga: [z]f ne dà uno per le date, uno per estensione, uno per
//                               unità nelle dimensioni (pochi ms anche con 30k voci); digits: si misura
//                               con le cifre più larghe (digitsWidth), quindi basta un numero per forma.
// Più lo spazio tra due testi (tableColStart, tableColEnd); poi e.set (le stesse regole del
// trascinamento) e il salvataggio. Il tempo in colFitMs (F12)
template <class R, class E>
static void tableColFit(const TableCols& cols, const TableLayout& lay, TableWin& win, const TableState& st, const R& rows, E& e, int c, float pad) {
    double t0 = nowMs();
    std::wstring head = tableColTitle(cols, c, true, st.sortDesc);
    float w = (float)textWidth(head.c_str(), (int)head.size());
    rows.fitTexts(c, st.view, [&w](const wchar_t* s, int n, bool digits) {
        w = std::max(w, digits ? digitsWidth(s, n) : (float)textWidth(s, n));
    });
    if (c != tableColLast(cols, lay) && !cols[c].right) w += pad;
    if (tableColAfterRight(cols, lay, c)) w += pad;
    e.set(c, ceilf(w));
    settingsSave();
    win.colFitMs = nowMs() - t0;
}

// --- intestazione ---------------------------------------------------------------------------------
// Dove sta l'intestazione: da left a right (fino alla barra di scorrimento), dall'alto y, alta h con
// la linea in fondo; textY la riga dei titoli; il titolo della colonna 0 da nameX a nameEnd (in [z]f
// dopo lo spazio dell'icona, fino al primo bordo). Il fondo e la linea li disegna l'app (in [z]f
// anche in Elenco e Icone, dove le colonne non ci sono)
struct TableHead { float left, right, y, h, textY, nameX, nameEnd; };

// L'imbuto del filtro della colonna c si vede: per la colonna sotto il mouse (colFltHead), per quella
// del menu del filtro aperto (menuCol, -1 nessuno) e per quelle che filtrano. Solo con il filtro
// (filterBy) e se la colonna si vede
static bool tableGlyphShown(const TableCols& cols, const TableLayout& lay, const TableWin& win, const TableState& st, int c, int menuCol) {
    if (c < 0 || c >= cols.n || !cols[c].filterBy || lay.colWd[c] <= 0) return false;
    return c == win.colFltHead || st.colFilter.on(c) || c == menuCol;
}
// Il rettangolo cliccabile dell'imbuto della colonna c: GAP_XS intorno, alto l'intestazione meno
// GAP_XS sopra e sotto (tableHeadParts, con il titolo come si disegna)
static Box tableGlyphBox(const TableCols& cols, const TableLayout& lay, const TableState& st, const TableHead& hd, int c, float pad) {
    std::wstring t = tableColTitle(cols, c, tableColArrow(cols, lay, st.sortCol) == c, st.sortDesc);
    TableHeadParts h = tableHeadParts(cols, lay, c, t, true, pad);
    float m = px(ui::GAP_XS);
    return { h.glyphX - m, hd.y + m, (float)F.lineH + m * 2, hd.h - 1 - m * 2 };
}
// La colonna dell'imbuto sotto il punto, -1 se nessuna (solo dove si vede)
static int tableGlyphAt(const TableCols& cols, const TableLayout& lay, const TableWin& win, const TableState& st, const TableHead& hd,
                        int x, int y, float pad, int menuCol) {
    if (y < hd.y || y >= hd.y + hd.h) return -1;
    for (int i = 0; i < cols.n - 1; i++) {
        int c = cols.order[i];
        if (!tableGlyphShown(cols, lay, win, st, c, menuCol)) continue;
        Box b = tableGlyphBox(cols, lay, st, hd, c, pad);
        if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return c;
    }
    return -1;
}
// La colonna con filtro la cui intestazione è sotto il punto (l'imbuto compare lì), -1 se nessuna o
// se si trascina un bordo
static int tableFilterHeadAt(const TableCols& cols, const TableLayout& lay, const TableWin& win, const TableHead& hd, int x, int y, float pad) {
    if (win.colDrag >= 0 || y < hd.y || y >= hd.y + hd.h || x < hd.left || x >= hd.right) return -1;
    int c = tableColAt(cols, lay, x, pad);
    return cols[c].filterBy && lay.colWd[c] > 0 ? c : -1;
}

// I titoli delle colonne, con la freccia dell'ordinamento; accanto al titolo l'imbuto del filtro
// (tableGlyphShown; sopra di lui il fondo dei pulsanti, in dissolvenza sotto il mouse e pieno col suo
// menu aperto); una colonna filtrata ha titolo e imbuto in C_ACCENT. Il bordo tra due colonne si vede
// solo sotto il mouse (C_LINE) o mentre lo si trascina (C_SEL_EDGE). act: la lista è quella attiva
// (le altre mostrano solo l'imbuto delle colonne filtrate); menuCol come in tableGlyphShown
static void tableHeadDraw(const TableCols& cols, const TableLayout& lay, TableWin& win, const TableState& st, const TableHead& hd,
                          float pad, bool act, int menuCol, double dt) {
    int arrow = tableColArrow(cols, lay, st.sortCol);
    drawText(hd.nameX, hd.textY, tableColTitle(cols, 0, arrow == 0, st.sortDesc), C_DIM, hd.nameEnd);
    if (act) hoverFadeUpdate(win.colFltFade, win.colFltGlyph, dt);
    for (int i = 0; i < cols.n - 1; i++) {
        int c = cols.order[i];
        if (lay.colWd[c] <= 0) continue;
        std::wstring t = tableColTitle(cols, c, arrow == c, st.sortDesc);
        bool f = st.colFilter.on(c), glyph = act ? tableGlyphShown(cols, lay, win, st, c, menuCol) : f;
        TableHeadParts h = tableHeadParts(cols, lay, c, t, glyph, pad);
        uint32_t tc = f ? C_ACCENT : C_DIM;
        if (cols[c].right) drawTextRight(h.textX, h.textEnd, hd.textY, t.c_str(), (int)t.size(), tc);
        else drawText(h.textX, hd.textY, t, tc, h.textEnd);
        if (!glyph) continue;
        Box gb = tableGlyphBox(cols, lay, st, hd, c, pad);
        float ha = act && menuCol == c ? 1.0f : act ? hoverAlpha(win.colFltFade, c) : 0;
        if (ha > 0) rrect(gb.x, gb.y, gb.w, gb.h, px(ui::R_S), fadeA(C_HOVER, ha));
        uint32_t gc = f ? C_ACCENT : ha > 0 ? C_TEXT : C_DIM;
        drawUiIcon(h.glyphX, hd.y, (float)F.lineH, hd.h - 1, IC_FILTER, gc);
    }
    int b = !act ? -1 : win.colDrag >= 0 ? win.colDrag : win.colHover;
    if (b > 0 && b < cols.n) rect(tableColBorderX(cols, lay, b, pad), hd.y + px(ui::GAP_S), 1, hd.h - 1 - px(ui::GAP_S) * 2,
                                  win.colDrag >= 0 ? C_SEL_EDGE : C_LINE);
}

// --- menu -----------------------------------------------------------------------------------------
// I tre menu delle colonne. kind è il tipo di menu dell'app (PopupMenu::kind), gli id delle voci sono
// i suoi; t0: quando è cominciata l'apertura (F12, menuPlace).

// Tasto destro sull'intestazione: le colonne dopo la 0 (che si vede sempre) nell'ordine dello
// schermo, voce idCol + c, con la spunta su quelle scelte (colOn). fixed: le colonne che ci sono
// sempre lì (in [z]f Tipo in Questo PC), spuntate e spente, perché toglierle non cambierebbe niente.
// idGroups: la voce "Raggruppa per…" dopo un separatore (0: niente, in [z]f l'anteprima di una cartella)
static void tableMenuCols(const TableCols& cols, const TableWin& win, int kind, int idCol, uint32_t fixed, int idGroups,
                          float x, float y, double t0) {
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.kind = kind;
    m.target = -1;
    for (int i = 0; i < cols.n - 1; i++) {
        int c = cols.order[i];
        bool fx = (fixed >> c & 1) != 0;
        menuAdd(cols[c].title, idCol + c, !fx);
        if (fx || (win.colOn >> c & 1)) m.items.back().icon = 3;
    }
    if (idGroups) {
        menuSep();
        menuAdd(L"Raggruppa per…", idGroups);
    }
    menuPlace(x, y, false, t0);
}

// "Raggruppa per…": "Nessun gruppo" (voce idGroup + 0) e le colonne per cui la sorgente raggruppa
// (rows.groupable, voce idGroup + c), con la spunta sulla scelta attuale; una scelta sola, quindi il
// clic chiude il menu. Si apre al posto del menu delle colonne (x, y: il suo angolo in alto a
// sinistra); fromKeyboard: scelto da tastiera, con la prima voce attiva
template <class R>
static void tableMenuGroups(const TableCols& cols, const TableState& st, const R& rows, int kind, int idGroup,
                            float x, float y, bool fromKeyboard, double t0) {
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.kind = kind;
    m.target = -1;
    m.hot = -1; // quella del menu delle colonne non vale qui
    bool grouped = st.groupCol >= 0 && rows.groupable(st.groupCol);
    menuAdd(L"Nessun gruppo", idGroup);
    if (!grouped) m.items.back().icon = 3;
    for (int i = 0; i < cols.n - 1; i++) {
        int c = cols.order[i];
        if (!rows.groupable(c)) continue;
        menuAdd(cols[c].title, idGroup + c);
        if (grouped && st.groupCol == c) m.items.back().icon = 3;
    }
    menuPlace(x, y, fromKeyboard, t0);
}

// Menu del filtro della colonna del menu (UI.menu.target): le spunte vengono dal filtro, "Tutti"
// quando la colonna non filtra. Si rifanno dopo ogni clic: il menu resta aperto (voci keep)
static void tableMenuFilterChecks(const TableState& st) {
    PopupMenu& m = UI.menu;
    int c = m.target;
    for (size_t i = 0; i < m.items.size(); i++)
        m.items[i].icon = (i == 0 ? !st.colFilter.on(c) : tableFilterHas(st.colFilter, c, m.vals[i])) ? 3 : 0;
}

// L'imbuto accanto al titolo della colonna c: "Tutti", poi i valori presenti col numero di righe (al
// posto della scorciatoia), contate con gli altri filtri ma non con quello della colonna, così non
// cambiano mentre si spunta; voci id, il valore di ognuna in PopupMenu::vals. In (x, y): in [z]f
// sotto l'intestazione, allineato all'imbuto. La sorgente prepara la colonna c e quelle degli altri
// filtri (TableFilter::cols). Il tempo in colFltMenuMs (F12), oltre LOG_MSG nel registro
template <class R>
static void tableMenuFilter(const TableCols& cols, const TableState& st, TableWin& win, const R& rows, int kind, int id, int c,
                            float x, float y, double t0) {
    if (c < 0 || c >= cols.n || !cols[c].filterBy) return;
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    m.vals.clear();
    m.kind = kind;
    m.target = c;
    std::vector<uint32_t> vis;
    tableFilterInto(rows, st, vis, c);
    std::vector<TableCount> vals;
    tableValues(rows, c, vis, st.colFilter, vals);
    auto add = [&](std::wstring label, int n, TableValue v) {
        m.labels.push_back(std::move(label));
        const wchar_t* l = m.labels.back().c_str();
        m.labels.push_back(withThousands((uint64_t)n));
        menuAdd(l, id, true, m.labels.back().c_str());
        m.items.back().keep = true;
        m.vals.push_back(std::move(v));
    };
    add(L"Tutti", (int)vis.size(), TableValue{});
    for (TableCount& v : vals) {
        std::wstring label = rows.label(c, v.v); // prima: l'ordine degli argomenti non è garantito, e v.v si sposta
        add(std::move(label), v.n, std::move(v.v));
    }
    tableMenuFilterChecks(st);
    menuPlace(x, y, false, t0);
    win.colFltMenuMs = nowMs() - t0;
    if (win.colFltMenuMs > ui::LOG_MSG) hitchLog("menu del filtro lento", (unsigned)rows.count(), win.colFltMenuMs);
}

// Clic (o Invio) sulla voce i del menu del filtro: "Tutti" toglie il filtro della colonna, un valore
// si aggiunge o si toglie; il menu resta, con le spunte nuove. La vista la rifà l'app
static void tableMenuFilterToggle(TableState& st, int i) {
    PopupMenu& m = UI.menu;
    int c = m.target;
    if (i == 0) st.colFilter.clear(c);
    else tableFilterFlip(st.colFilter, c, m.vals[i]);
    tableMenuFilterChecks(st);
}
