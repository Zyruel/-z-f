// [z] — la tabella, le righe: selezione, cursore e scorrimento, gruppi nella geometria, passi da
// tastiera, fondo delle righe, cursore che scivola, intestazioni dei gruppi, barra del filtro. I dati
// (ordine, vista, filtri, gruppi) sono in core/table.h, le colonne in core/table-cols.cpp.
//
// Le righe della vista stanno su linee che scorrono lungo un asse (TableLines): una linea è una riga
// di perLine voci (in [z]t, e in Dettagli di [z]f, una voce sola) o, con across, una colonna di
// perLine voci, e la lista scorre in orizzontale (in [z]f Elenco). Una sola geometria per tutte le
// viste di [z]f, così l'app non ne ha due versioni.
//
// Con i gruppi (TableState::groups) ogni gruppo è un'intestazione e le sue linee: l'intestazione è
// una riga sopra le voci o, con across, la prima riga in alto (perLine ne tiene conto: lungo l'asse
// non prende spazio). Tra un gruppo e l'altro GROUP_GAP. Le coordinate "del contenuto" partono
// dall'inizio della lista, senza scorrimento.

// La geometria di una lista a linee e quello che ci si disegna sopra. L'app la mette nella struttura
// della sua lista (in [z]f ListPane, che la eredita) e la rifà quando cambiano misure o vista (in [z]f
// layoutItems); across lo tiene giusto l'app a ogni chiamata, se la vista cambia prima delle misure
// (in [z]f lines())
struct TableLines {
    float listX = 0, listR = 0, listTop = 0, listH = 0; // la lista; listR con la barra di scorrimento
    int perLine = 1;                   // voci per linea
    float cellX = 0, cellW = 0, cellH = 0; // inizio delle voci in x, misura di una voce
    bool across = false;               // le linee sono colonne: la lista scorre in orizzontale
    float iconX = 0, nameX = 0;        // icona e nome nelle righe, dal disegno dell'app
    int hover = -1;                    // voce sotto il mouse (indice nella vista)
    HoverFade rowFade;
    float cursorX = 0, cursorY = 0;    // cursore che scivola tra le voci (coordinate del contenuto)
    const void* cursorFor = nullptr;   // la lista del cursore: con una lista nuova salta, non scivola
    // Il cursore della barra di scorrimento preso col mouse: dove lo si è preso (dal suo inizio, lungo
    // l'asse) e lo scorrimento di prima, per Esc (tableScrollBarDown)
    bool thumbDrag = false;
    float thumbGrab = 0, thumbFrom = 0;
};

// Il campo del filtro per testo nella barra in fondo alla lista: posizione, larghezza che ci sta,
// larghezza voluta (dal layout), × per vuotarlo con il suo hover; fltY e fltH, la barra all'ultimo
// disegno, per sapere cosa c'è sotto il mouse (un'app che smette di disegnarla mette fltW a 0)
struct TableFilterBar {
    float fltX = 0, fltY = 0, fltH = 0, fltW = 0, fltWant = 0, fltClearW = 0;
    bool fltClearHover = false;
    HoverFade fltFade;
};

// --- selezione ------------------------------------------------------------------------------------
// selFlags è per indice di riga: resiste a ordinamento, filtro e ricariche; sel e gli intervalli sono
// indici nella vista, anchor è una riga
static inline bool tableIsSel(const TableState& st, uint32_t row) { return row < st.selFlags.size() && st.selFlags[row]; }
static void tableSelReset(TableState& st, size_t rows) { st.selFlags.assign(rows, 0); st.anchor = -1; }
static void tableSelClear(TableState& st) { std::fill(st.selFlags.begin(), st.selFlags.end(), (uint8_t)0); }
// L'indice nella vista della riga row, -1 se non c'è
static int tableViewIndexOf(const TableState& st, int row) {
    if (row < 0) return -1;
    for (int i = 0; i < (int)st.view.size(); i++) if ((int)st.view[i] == row) return i;
    return -1;
}
static void tableSelOnly(TableState& st, int vi) {
    tableSelClear(st);
    if (vi >= 0 && vi < (int)st.view.size()) { st.selFlags[st.view[vi]] = 1; st.anchor = (int)st.view[vi]; }
}
// Seleziona le voci da a a b, indici nella vista, inclusi, in un verso o nell'altro
static void tableSelRange(TableState& st, int a, int b) {
    if (a > b) std::swap(a, b);
    a = std::max(a, 0);
    b = std::min(b, (int)st.view.size() - 1);
    for (int i = a; i <= b; i++) st.selFlags[st.view[i]] = 1;
}
// Le righe selezionate che si vedono, nell'ordine della vista: fn(riga) per ognuna, e quante sono
template <class Fn> static int tableSelEach(const TableState& st, Fn fn) {
    int n = 0;
    for (uint32_t row : st.view)
        if (st.selFlags[row]) { n++; fn(row); }
    return n;
}
static int tableSelCount(const TableState& st) { return tableSelEach(st, [](uint32_t) {}); }
// Toglie dalla selezione ciò che il filtro nasconde: le operazioni future agiscono solo su ciò che si vede
static void tableSelKeepVisible(TableState& st) {
    std::vector<uint8_t> vis(st.selFlags.size(), 0);
    for (uint32_t row : st.view) vis[row] = st.selFlags[row];
    st.selFlags.swap(vis);
}

// --- geometria a linee e gruppi -------------------------------------------------------------------
// Dove finiscono le voci: senza across a sinistra della barra di scorrimento verticale; con across la
// barra è in fondo, orizzontale
static float tableItemsRight(const TableLines& ln) { return ln.across ? ln.listR : ln.listR - UI.sbW; }
// Lunghezza di una linea e spazio visibile lungo l'asse
static float tableLineLen(const TableLines& ln) { return ln.across ? ln.cellW : ln.cellH; }
static float tableViewLen(const TableLines& ln) {
    return ln.across ? tableItemsRight(ln) - ln.listX - (ln.cellX - ln.listX) * 2 : ln.listH;
}
// L'intestazione di un gruppo lungo l'asse: una riga, o niente con across (sta in alto)
static float tableGroupHeadLen(const TableLines& ln) { return ln.across ? 0 : UI.rowH; }
static int tableGroupLines(const TableLines& ln, const Group& g) { return (g.n + ln.perLine - 1) / ln.perLine; }
// Lunghezza di un gruppo lungo l'asse: con across almeno una colonna, che porta l'intestazione
static float tableGroupLen(const TableLines& ln, const Group& g) {
    int lines = tableGroupLines(ln, g);
    if (ln.across) lines = std::max(lines, 1);
    return tableGroupHeadLen(ln) + (float)lines * tableLineLen(ln);
}
// Dove comincia ogni gruppo (Group::at): dopo ogni cambio di geometria o di gruppi
static void tableGroupsPlace(TableState& st, const TableLines& ln) {
    float at = 0;
    for (size_t i = 0; i < st.groups.size(); i++) {
        if (i) at += px(ui::GROUP_GAP);
        st.groups[i].at = at;
        at += tableGroupLen(ln, st.groups[i]);
    }
}
// Il gruppo della voce vi (che è nella vista, quindi in un gruppo aperto): l'ultimo che comincia
// prima; i gruppi chiusi hanno lo stesso first del gruppo dopo e stanno prima di lui
static int tableGroupOf(const TableState& st, int vi) {
    auto it = std::upper_bound(st.groups.begin(), st.groups.end(), vi, [](int v, const Group& g) { return v < g.first; });
    return std::max(0, (int)(it - st.groups.begin()) - 1);
}
// L'ultimo gruppo che comincia prima della posizione a lungo l'asse (contenuto), o a a: nello spazio
// tra due gruppi quello prima; 0 se a è prima del primo. Solo con i gruppi
static int tableGroupAtLen(const TableState& st, float a) {
    auto it = std::upper_bound(st.groups.begin(), st.groups.end(), a, [](float v, const Group& g) { return v < g.at; });
    return std::max(0, (int)(it - st.groups.begin()) - 1);
}
static float tableContentLen(const TableState& st, const TableLines& ln) {
    if (!st.groups.empty()) return st.groups.back().at + tableGroupLen(ln, st.groups.back());
    return (float)((st.view.size() + ln.perLine - 1) / ln.perLine) * tableLineLen(ln);
}
// Inizio lungo l'asse della linea della voce vi (contenuto)
static float tableItemAlong(const TableState& st, const TableLines& ln, int vi) {
    if (st.groups.empty()) return (float)(vi / ln.perLine) * tableLineLen(ln);
    const Group& g = st.groups[tableGroupOf(st, vi)];
    return g.at + tableGroupHeadLen(ln) + (float)((vi - g.first) / ln.perLine) * tableLineLen(ln);
}
// La voce vi è nella prima linea del suo gruppo: scorrendo fin lì si mostra anche l'intestazione
static float tableItemAlongWithHead(const TableState& st, const TableLines& ln, int vi) {
    if (st.groups.empty()) return tableItemAlong(st, ln, vi);
    const Group& g = st.groups[tableGroupOf(st, vi)];
    return vi - g.first < ln.perLine ? g.at : tableItemAlong(st, ln, vi);
}

// --- scorrimento e cursore ------------------------------------------------------------------------
static float tableMaxScroll(const TableState& st, const TableLines& ln) {
    return std::max(0.0f, tableContentLen(st, ln) - tableViewLen(ln));
}
static void tableClampScroll(TableState& st, const TableLines& ln) {
    float m = tableMaxScroll(st, ln);
    st.scrollTarget = std::min(std::max(st.scrollTarget, 0.0f), m);
    st.scrollY = std::min(std::max(st.scrollY, 0.0f), m);
}
// Di quanto lo scorrimento sposta le voci (pixel interi): in y, con across in x
static void tableScrollOffset(const TableState& st, const TableLines& ln, float& ox, float& oy) {
    float s = floorf(st.scrollY);
    ox = ln.across ? s : 0;
    oy = ln.across ? 0 : s;
}

// --- barra di scorrimento -------------------------------------------------------------------------
// Verticale a destra della lista, larga UI.sbW; con across orizzontale in fondo alla lista, sotto le
// voci (lì la barra a destra non c'è). La traccia va da tableTrackStart per tableTrackLen lungo l'asse
static float tableTrackStart(const TableLines& ln) { return ln.across ? ln.listX : ln.listTop; }
static float tableTrackLen(const TableLines& ln) { return ln.across ? tableItemsRight(ln) - ln.listX : ln.listH; }
// Il punto (x, y) è sulla barra, con o senza cursore
static bool tableScrollBarAt(const TableLines& ln, int x, int y) {
    if (ln.across) return y >= ln.listTop + ln.listH - UI.sbW && y < ln.listTop + ln.listH && x >= ln.listX && x < tableItemsRight(ln);
    return x >= ln.listR - UI.sbW && x < ln.listR && y >= ln.listTop && y < ln.listTop + ln.listH;
}
// Il cursore (panelThumb): inizio (nella finestra) e lunghezza lungo l'asse, almeno THUMB_MIN; false
// se non c'è niente da scorrere, o se la traccia non è più lunga del cursore (lista bassissima: il
// cursore non avrebbe dove muoversi)
static bool tableThumb(const TableState& st, const TableLines& ln, float& t0, float& tl) {
    float vl = tableViewLen(ln), track = tableTrackLen(ln);
    if (vl <= 0 || !panelThumb(track, st.scrollY, vl, tableContentLen(st, ln), t0, tl) || tl >= track) return false;
    t0 += tableTrackStart(ln);
    return true;
}
// Solo il cursore, a pillola, con GAP_XS di margine nella barra (DESIGN, "Barra di scorrimento")
static void tableScrollBarDraw(const TableState& st, const TableLines& ln) {
    float t0, tl;
    if (!tableThumb(st, ln, t0, tl)) return;
    float pad = px(ui::GAP_XS), th = UI.sbW - pad * 2;
    if (ln.across) rrect(t0, ln.listTop + ln.listH - UI.sbW + pad, tl, th, th * 0.5f, C_SCROLL);
    else rrect(tableItemsRight(ln) + pad, t0, th, tl, th * 0.5f, C_SCROLL);
}
// Il cursore segue il mouse da dove lo si è preso
static void tableScrollBarMove(TableState& st, TableLines& ln, int x, int y) {
    float t0, tl;
    if (!ln.thumbDrag || !tableThumb(st, ln, t0, tl)) return;
    float t = ((ln.across ? x : y) - tableTrackStart(ln) - ln.thumbGrab) / (tableTrackLen(ln) - tl);
    st.scrollY = st.scrollTarget = t * tableMaxScroll(st, ln);
    tableClampScroll(st, ln);
    UI.dirty = true;
}
// Pressione del tasto sinistro: true se è sulla barra (il clic è suo, anche senza niente da
// scorrere). Sul cursore lo prende; sulla traccia lo porta sotto il mouse, centrato, e lo prende:
// con un clic si arriva in un punto qualsiasi e si continua a trascinare. Il mouse resta della
// finestra (SetCapture) fino a tableScrollBarEnd
static bool tableScrollBarDown(TableState& st, TableLines& ln, int x, int y) {
    if (!tableScrollBarAt(ln, x, y)) return false;
    float t0, tl;
    if (!tableThumb(st, ln, t0, tl)) return true;
    float m = (float)(ln.across ? x : y);
    ln.thumbFrom = st.scrollY;
    if (m < t0 || m >= t0 + tl) { // sulla traccia: il cursore salta lì
        float t = (m - tableTrackStart(ln) - tl * 0.5f) / (tableTrackLen(ln) - tl);
        st.scrollY = st.scrollTarget = t * tableMaxScroll(st, ln);
        tableClampScroll(st, ln);
        tableThumb(st, ln, t0, tl);
    }
    ln.thumbDrag = true;
    ln.thumbGrab = m - t0;
    SetCapture(UI.hwnd);
    UI.dirty = true;
    return true;
}
// Fine del trascinamento: keep tiene lo scorrimento, altrimenti (Esc) torna a quello di prima della
// pressione. Anche quando un'altra finestra prende il mouse (WM_CAPTURECHANGED, Alt+Tab): senza, lo
// scorrimento seguirebbe il mouse col tasto già lasciato. true se c'era un trascinamento
static bool tableScrollBarEnd(TableState& st, TableLines& ln, bool keep) {
    if (!ln.thumbDrag) return false;
    ln.thumbDrag = false; // prima di ReleaseCapture, che manda WM_CAPTURECHANGED: l'app torna qui e non trova niente
    if (!keep) {
        st.scrollY = st.scrollTarget = ln.thumbFrom;
        tableClampScroll(st, ln);
    }
    if (GetCapture() == UI.hwnd) ReleaseCapture();
    UI.dirty = true;
    return true;
}
// Intestazione di gruppo sotto il punto (coordinate della finestra): l'indice in groups, -1 se nessuna
static int tableGroupHeadAt(const TableState& st, const TableLines& ln, int x, int y) {
    if (st.groups.empty() || y < ln.listTop || y >= ln.listTop + ln.listH || x < ln.listX || x >= tableItemsRight(ln)) return -1;
    float ox, oy;
    tableScrollOffset(st, ln, ox, oy);
    float cx = x + ox - ln.cellX, cy = y - ln.listTop + oy;
    if (ln.across) { // la riga in alto, larga quanto le colonne del gruppo
        // cy, come per le voci sotto: intestazioni e voci si prendono con le stesse coordinate (lo
        // spostamento dell'entrata di una lista nuova, per un istante, non lo conta nessuna delle due)
        if (cy < 0 || cy >= UI.rowH) return -1;
        int g = tableGroupAtLen(st, cx);
        return cx >= st.groups[g].at && cx < st.groups[g].at + tableGroupLen(ln, st.groups[g]) ? g : -1;
    }
    int g = tableGroupAtLen(st, cy);
    return cy >= st.groups[g].at && cy < st.groups[g].at + tableGroupHeadLen(ln) ? g : -1;
}
// Le voci che stanno, anche in parte, tra a0 e a1 lungo l'asse (contenuto): da first a last escluso
static void tableItemsInSpan(const TableState& st, const TableLines& ln, float a0, float a1, int& first, int& last) {
    float len = tableLineLen(ln);
    int n = (int)st.view.size(), pl = ln.perLine;
    if (st.groups.empty() || len <= 0) {
        first = len > 0 ? std::min(n, std::max(0, (int)(a0 / len)) * pl) : 0;
        last = len > 0 ? std::min(n, ((int)(a1 / len) + 1) * pl) : 0;
        return;
    }
    // Le linee del gruppo g tra a0 e a1, contate dall'inizio delle sue voci
    float head = tableGroupHeadLen(ln);
    auto line = [&](const Group& g, float a) { return (int)floorf((a - g.at - head) / len); };
    const Group& g0 = st.groups[tableGroupAtLen(st, a0)];
    const Group& g1 = st.groups[tableGroupAtLen(st, a1)];
    first = g0.first + std::min(g0.n, std::max(0, line(g0, a0)) * pl);
    last = g1.first + std::min(g1.n, std::max(0, line(g1, a1) + 1) * pl);
    last = std::max(first, last);
}
// Prima voce visibile (per tenerla in vista quando cambia la geometria)
static int tableFirstVisible(const TableState& st, const TableLines& ln) {
    int first, last;
    tableItemsInSpan(st, ln, st.scrollY, st.scrollY, first, last);
    return std::min(first, std::max(0, (int)st.view.size() - 1));
}
static void tableScrollToItem(TableState& st, const TableLines& ln, int vi) {
    st.scrollY = st.scrollTarget = vi >= 0 && vi < (int)st.view.size() ? tableItemAlongWithHead(st, ln, vi) : 0;
}
// Il cursore, con lo scorrimento s, si vede tutto (whole) o almeno in parte
static bool tableCursorInView(const TableState& st, const TableLines& ln, float s, bool whole) {
    if (st.sel < 0 || st.sel >= (int)st.view.size() || ln.perLine < 1) return false;
    float len = tableLineLen(ln), view = tableViewLen(ln), top = tableItemAlong(st, ln, st.sel);
    if (len <= 0 || view <= 0) return false;
    return whole ? top >= s && top + len <= s + view : top < s + view && top + len > s;
}
// Scorre quanto basta perché il cursore si veda: da tastiera, senza animazione (deve sembrare immediato)
static void tableEnsureVisible(TableState& st, const TableLines& ln) {
    if (st.view.empty()) return;
    float top = tableItemAlong(st, ln, st.sel), len = tableLineLen(ln), view = tableViewLen(ln);
    float s = st.scrollTarget;
    // Una voce più alta della lista che l'app vuole vedere dal fondo (in [z]f la rinomina in Icone
    // grandi in una lista bassa: la casella è sotto la miniatura) non si vede mai tutta: si mostra il
    // fondo, non la cima. Anche a ogni cambio di geometria, non solo quando comincia
    if (len > view && st.sel >= 0 && st.sel < (int)st.view.size() && appRowShowEnd(st.view[st.sel])) {
        st.scrollTarget = st.scrollY = top + len - view;
        tableClampScroll(st, ln);
        return;
    }
    // La prima voce della vista porta fino all'inizio e l'ultima fino alla fine del contenuto: con
    // Home e Fine si vedono anche le intestazioni dei gruppi chiusi in cima e in fondo, che nessuna
    // voce porterebbe in vista. Senza gruppi sono le stesse posizioni della voce
    bool first = st.sel == 0, last = st.sel == (int)st.view.size() - 1;
    float head = first ? 0 : tableItemAlongWithHead(st, ln, st.sel), end = last ? tableContentLen(st, ln) : top + len;
    if (top < s || (first && s > 0)) s = std::min(top, std::max(head, top + len - view)); // salendo, anche l'intestazione del gruppo se ci sta
    else if (end > s + view) s = std::max(top + len - view, std::min(top, end - view)); // la voce resta in vista
    st.scrollTarget = st.scrollY = s;
    tableClampScroll(st, ln);
}

// --- tastiera -------------------------------------------------------------------------------------
// La voce nella linea accanto a quella di vi (dir -1 prima, 1 dopo), nella stessa posizione o
// nell'ultima della linea se è più corta. Con i gruppi si passa al gruppo aperto accanto, saltando le
// intestazioni (DESIGN, "La tabella"). -1 se vi è nella prima o nell'ultima linea
static int tableLineStep(const TableState& st, const TableLines& ln, int vi, int dir) {
    int n = (int)st.view.size(), pl = ln.perLine;
    if (vi < 0 || vi >= n) return -1;
    int gi = -1, first = 0, cnt = n;
    if (!st.groups.empty()) {
        gi = tableGroupOf(st, vi);
        first = st.groups[gi].first;
        cnt = st.groups[gi].n;
    }
    int k = (vi - first) % pl, line = (vi - first) / pl + dir;
    if (line < 0 || line > (cnt - 1) / pl) { // fuori dal gruppo: il primo aperto in quella direzione
        if (gi < 0) return -1;
        do gi += dir; while (gi >= 0 && gi < (int)st.groups.size() && st.groups[gi].n == 0);
        if (gi < 0 || gi >= (int)st.groups.size()) return -1;
        first = st.groups[gi].first;
        cnt = st.groups[gi].n;
        line = dir > 0 ? 0 : (cnt - 1) / pl;
    }
    return first + std::min(line * pl + k, cnt - 1);
}
// PagSu, PagGiù (dir -1, 1): le linee che stanno in dist lungo l'asse, contando intestazioni e spazi
// tra i gruppi (almeno una); dalla prima o dall'ultima linea, la prima o l'ultima voce
static int tablePageStep(const TableState& st, const TableLines& ln, int vi, int dir, float dist) {
    if (st.view.empty()) return 0;
    float a0 = tableItemAlong(st, ln, vi);
    int t = vi;
    for (;;) {
        int u = tableLineStep(st, ln, t, dir);
        if (u < 0) return dir > 0 ? (int)st.view.size() - 1 : 0;
        if (t != vi && fabsf(tableItemAlong(st, ln, u) - a0) > dist + 0.5f) return t; // mezzo pixel: gli arrotondamenti dei prodotti
        t = u;
    }
}

// --- disegno --------------------------------------------------------------------------------------
// Fondo di una voce (finestra): selezione e hover arrotondati R_S, come le liste di Windows 11
static void tableItemBgDraw(const TableState& st, const TableLines& ln, int vi, float x, float y, float w, float h) {
    float ha = hoverAlpha(ln.rowFade, vi), r = px(ui::R_S);
    if (tableIsSel(st, st.view[vi])) {
        rrect(x, y, w, h, r, C_SEL);
        if (ha > 0) rrect(x, y, w, h, r, fadeA(C_SEL_HOVER, ha));
    } else if (ha > 0) {
        rrect(x, y, w, h, r, fadeA(C_HOVER, ha));
    }
}

// Il cursore da tastiera: una pillola a sinistra della voce, e il contorno se la voce non è
// selezionata (come l'indicatore di Windows 11). keys: la lista ha la tastiera (senza, il cursore non
// si vede, e quando torna compare dov'è senza scivolare). c: il fondo della voce del cursore (contenuto),
// list: la lista che si mostra. Scivola tra le voci; con una lista nuova o un salto lungo si sposta e basta
static void tableCursorDraw(const TableState& st, TableLines& ln, bool keys, Box c, const void* list, float ox, float oy, double dt) {
    if (!keys) { ln.cursorFor = nullptr; return; }
    if (st.sel < 0 || st.sel >= (int)st.view.size()) return;
    if (ln.cursorFor != list || fabsf(c.y - ln.cursorY) > ln.listH * 1.5f || fabsf(c.x - ln.cursorX) > (ln.listR - ln.listX) * 1.5f) {
        ln.cursorX = c.x;
        ln.cursorY = c.y;
        ln.cursorFor = list;
    } else {
        ln.cursorX = approach(ln.cursorX, c.x, dt, ui::TAU_CURSOR, 0.5f);
        ln.cursorY = approach(ln.cursorY, c.y, dt, ui::TAU_CURSOR, 0.5f);
    }
    float x = floorf(ln.cursorX - ox), y = floorf(ln.listTop + ln.cursorY - oy);
    float t = std::max(1.0f, floorf(UI.scale));
    float pw = px(ui::PILL_W), ph = floorf(c.h * 0.5f);
    rrect(x, y + floorf((c.h - ph) * 0.5f), pw, ph, pw * 0.5f, C_SEL_EDGE);
    if (!tableIsSel(st, st.view[st.sel])) rrect(x, y, c.w, c.h, px(ui::R_S), C_SEL_EDGE, t);
}

// Intestazioni dei gruppi visibili (s0: inizio dello scorrimento lungo l'asse; ox, oy: di quanto si
// spostano le voci). Come il titolo di una sezione di un pannello: freccia ˅ o › nella colonna delle
// icone, il valore nella colonna dei nomi (label(gruppo), dall'app), poi " · " e le voci del gruppo;
// quella sotto il mouse (hot, -1 nessuna) con nome in C_TEXT e freccia in C_DIM, senza fondo. Una
// riga sopra le voci; con across la prima riga in alto, larga quanto le colonne del gruppo
template <class L>
static void tableGroupHeadsDraw(const TableState& st, const TableLines& ln, float s0, float ox, float oy, int hot, L label) {
    if (st.groups.empty()) return;
    float rh = UI.rowH, textOff = floorf((rh - F.lineH) * 0.5f), iconS = (float)I.size, s1 = s0 + tableViewLen(ln);
    for (int i = tableGroupAtLen(st, s0); i < (int)st.groups.size() && st.groups[i].at < s1; i++) {
        const Group& g = st.groups[i];
        float dx = 0, y = ln.listTop + g.at - oy, end = tableItemsRight(ln) - UI.padX;
        if (ln.across) {
            dx = g.at - ox;
            y = ln.listTop - oy; // lungo y con across oy è solo l'entrata della lista: scende con le voci
            end = ln.cellX + g.at + tableGroupLen(ln, g) - ox - px(ui::GAP_XS) - px(ui::GAP_S); // come il nome in una colonna
        }
        if (y + rh <= ln.listTop || y >= ln.listTop + ln.listH) continue;
        bool on = i == hot;
        drawFoldArrow(ln.iconX + dx, y, iconS, rh, !g.closed, on);
        std::wstring name = label(g), count = L" \x00B7 " + withThousands((uint64_t)g.total);
        float x = drawFoldName(ln.nameX + dx, y + textOff, name.c_str(), (int)name.size(), on, end);
        drawText(x, y + textOff, count.c_str(), (int)count.size(), C_DIM, end);
    }
}

// --- barra del filtro -----------------------------------------------------------------------------
// Il campo del filtro all'inizio della barra in fondo, allineato alla lista. Questa è la larghezza
// voluta: quella mostrata (fltW) la decide il disegno, che con la lista stretta la cede a contatori e vista
static void tableFilterBarPlace(TableFilterBar& b, const TableLines& ln) {
    b.fltX = ln.listX + px(ui::GAP_S);
    b.fltWant = floorf(std::min(px(ui::FILTER_W), (ln.listR - ln.listX) * ui::FILTER_MAX));
}
// Il campo del filtro nella barra in fondo, alta la barra in y0: sempre visibile (si scrive ovunque
// nella lista, qui si vede), largo quanto vuole il layout ma mai oltre right (i contatori, a GAP_L);
// troppo stretto per servire, non si disegna. Imbuto nella colonna delle icone della lista e testo in
// quella dei nomi: il campo, che comincia come lo sfondo delle righe, si legge allineato alla lista.
// Senza filtro dice quante voci si filtrano. loaded: la lista ha delle righe da mostrare (in [z]f una
// cartella aperta); more: righe lette in parte, il numero è un minimo
static void tableFilterBarDraw(TableFilterBar& b, const TableState& st, const TableLines& ln, float right, float y0,
                               double dt, bool loaded, bool more) {
    wchar_t buf[64];
    float y = y0 + floorf((UI.rowH - F.lineH) * 0.5f);
    float fy = y0 + px(ui::GAP_XS), fh = UI.statusH - px(ui::GAP_XS) * 2, fx = b.fltX;
    b.fltY = y0;
    b.fltH = UI.statusH;
    b.fltW = std::min(b.fltWant, floorf(right - px(ui::GAP_L) - fx));
    if (b.fltW < fh * ui::FILTER_MIN) b.fltW = 0;
    bool filtering = !st.filter.empty();
    b.fltClearW = filtering && b.fltW > 0 ? fh : 0;
    hoverFadeUpdate(b.fltFade, b.fltClearW > 0 && b.fltClearHover ? 0 : -1, dt); // × in dissolvenza come ogni hover
    if (b.fltW <= 0) return;
    rrect(fx, fy, b.fltW, fh, px(ui::R_S), C_INPUT);
    if (filtering) rect(fx + px(ui::R_S) * 0.5f, fy + fh - px(ui::EDGE), b.fltW - px(ui::R_S), px(ui::EDGE), C_ACCENT);
    drawUiIcon(ln.iconX, fy, (float)I.size, fh, IC_FILTER, filtering ? C_ACCENT : C_FAINT);
    float tx = ln.nameX;
    if (filtering) {
        float ex = drawText(tx, y, st.filter, C_TEXT, fx + b.fltW - fh);
        rect(ex + 1, y, std::max(1.0f, floorf(UI.scale)), (float)F.lineH, C_ACCENT);
        float ha = hoverAlpha(b.fltFade, 0);
        if (ha > 0) rrect(fx + b.fltW - fh, fy, fh, fh, px(ui::R_S), fadeA(C_HOVER_STRONG, ha));
        drawUiIcon(fx + b.fltW - fh, fy, fh, fh, IC_CLOSE, b.fltClearHover ? C_TEXT : C_DIM);
    } else if (loaded && !st.view.empty()) { // senza filtro la vista è ciò che si vede; vuota, niente da filtrare
        size_t v = st.view.size();
        int n = _snwprintf(buf, 63, L"Filtra %s%s %s\x2026", withThousands(v).c_str(), more ? L"+" : L"",
                           v == 1 && !more ? L"elemento" : L"elementi");
        drawText(tx, y, buf, n, C_FAINT, fx + b.fltW - px(ui::GAP_S));
    }
}
// Il punto (x, y) è sul campo del filtro, come si è disegnato l'ultima volta (non disegnato: no)
static bool tableFilterFieldAt(const TableFilterBar& b, int x, int y) {
    return b.fltW > 0 && y >= b.fltY && y < b.fltY + b.fltH && x >= b.fltX && x < b.fltX + b.fltW;
}
// …sulla × che lo vuota (c'è solo con un filtro scritto)
static bool tableFilterClearAt(const TableFilterBar& b, int x, int y) {
    return b.fltClearW > 0 && tableFilterFieldAt(b, x, y) && x >= b.fltX + b.fltW - b.fltClearW;
}
