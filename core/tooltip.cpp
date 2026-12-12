// Il tooltip della suite: un titolo e righe etichetta / valore vicino al mouse (docs/core/DESIGN.md,
// "Tooltip"). Il motore lo tiene, lo chiude e lo disegna; che cosa c'è sotto il mouse, quando
// mostrarlo e il suo contenuto li decide l'app (appTipBuild, con tipRow). Prima di questo file l'app
// definisce TooltipExtra: i campi suoi (vuota se non ne ha).

// Coppie etichetta / valore (etichetta vuota: nota). In [z]f le stesse righe nel tooltip e nell'anteprima.
typedef std::vector<std::pair<std::wstring, std::wstring>> InfoRows;
static void infoRow(InfoRows& rows, const wchar_t* label, const std::wstring& value) {
    if (!value.empty()) rows.push_back({ label, value });
}

struct Tooltip : TooltipExtra {
    int kind = 0, index = -1;    // che cosa mostra, dell'app (0: niente) e quale
    const void* owner = nullptr; // a che cosa si riferisce index (in [z]f la cartella di una voce): un altro è un altro elemento
    bool visible = false, waiting = false; // waiting: aspetta le informazioni lette su un thread (TIMER_TIP_INFO)
    double shownAt = 0, hiddenAt = -1e9;
    int mx = 0, my = 0;          // il mouse, nella finestra
    std::wstring title;
    InfoRows rows;
};
static thread_local Tooltip* t_tip = nullptr; // della finestra (base.h, ZF_WIN; coreStateNew)
#define T ZF_WIN(t_tip, "T")

static void tipRow(const wchar_t* label, const std::wstring& value) { infoRow(T.rows, label, value); }

static void tipHide() {
    appTipHide();
    KillTimer(UI.hwnd, TIMER_TIP);
    KillTimer(UI.hwnd, TIMER_TIP_INFO);
    if (T.visible) { T.hiddenAt = nowMs(); UI.dirty = true; }
    T.visible = T.waiting = false;
    T.kind = 0;
    T.index = -1;
    T.owner = nullptr;
}

// Il tooltip si mostra, con il contenuto che l'app gli dà; mai sopra un menu aperto
static void tipShow() {
    KillTimer(UI.hwnd, TIMER_TIP_INFO);
    T.waiting = false;
    if (UI.menu.open || !appTipBuild()) { tipHide(); return; }
    if (!T.visible) T.shownAt = nowMs();
    T.visible = true;
    UI.dirty = true;
}

// --- il tooltip segue il mouse ---------------------------------------------------------------------
// A ogni movimento del mouse l'app chiama tipAllowed, poi trova l'elemento sotto il mouse e lo dà a
// tipTrack (DESIGN, "Tooltip").
//
// Niente tooltip col menu aperto né a finestra non attiva, come quelli di Windows senza
// TTS_ALWAYSTIP: dopo Alt+Tab verso un'app che non copre il mouse (un altro monitor) il movimento che
// Windows manda al cambio di finestra attiva lo riaccenderebbe subito dopo il tipHide che l'app fa
// quando perde il primo piano. Si chiama prima di cercare l'elemento sotto il mouse, che costa: false, non si cerca
static bool tipAllowed() {
    if (!UI.menu.open && GetForegroundWindow() == UI.hwnd) return true;
    if (T.kind) tipHide();
    return false;
}
// Sotto il mouse (x, y) c'è l'elemento (kind, index, owner) dell'app (kind 0: niente). Lo stesso di
// prima: niente cambia. Un altro: il tooltip di prima si chiude e il nuovo compare dopo TIP_DELAY,
// o dopo TIP_DELAY_NEAR se uno si vedeva o si è chiuso da poco (scorrendo tra elementi vicini). true
// se ne è partito uno nuovo: l'app ci mette i suoi campi (TooltipExtra)
static bool tipTrack(int x, int y, int kind, int index, const void* owner) {
    if (kind == T.kind && index == T.index && owner == T.owner) return false;
    bool wasVisible = T.visible;
    tipHide();
    if (!kind) return false;
    T.kind = kind;
    T.index = index;
    T.owner = owner;
    T.mx = x;
    T.my = y;
    bool quick = wasVisible || nowMs() - T.hiddenAt < ui::TIP_NEAR_WINDOW;
    SetTimer(UI.hwnd, TIMER_TIP, quick ? ui::TIP_DELAY_NEAR : ui::TIP_DELAY, nullptr);
    return true;
}

// TIMER_TIP (uiWndProc): il mouse è fermo da abbastanza. L'app può prima chiedere informazioni su un
// thread (appTipWait): se tardano, dopo TIP_INFO_WAIT si mostra quello che c'è (TIMER_TIP_INFO)
static void tipOnTimer() {
    KillTimer(UI.hwnd, TIMER_TIP);
    if (!T.kind) return;
    if (appTipWait()) {
        T.waiting = true;
        SetTimer(UI.hwnd, TIMER_TIP_INFO, ui::TIP_INFO_WAIT, nullptr);
        return;
    }
    tipShow();
}

// TIMER_TIP_INFO (uiWndProc): le informazioni tardano
static void tipOnInfoTimer() {
    if (T.waiting) tipShow();
    KillTimer(UI.hwnd, TIMER_TIP_INFO);
}

static void drawTooltip() {
    if (!T.visible) return;
    float pad = px(ui::TIP_PAD), lh = (float)F.lineH + px(ui::LINE_GAP), gap = px(ui::TIP_COL_GAP);
    float maxW = px(ui::TIP_MAX_W);
    PanelEnter e = panelEnter(T.shownAt, ui::DUR_TIP);
    float k = e.k;
    // Titolo su più righe se lungo (nomi di file lunghi: il punto del tooltip è leggerli interi), a
    // capo dopo l'ultimo spazio che ci sta, come le spiegazioni delle opzioni (DESIGN §4)
    std::vector<std::pair<int, int>> tl;
    {
        const wchar_t* s = T.title.c_str();
        int n = (int)T.title.size();
        for (int start = 0; start < n;) {
            int end = textLineEnd(s, n, start, maxW - pad * 2), e = end;
            while (e > start && s[e - 1] == L' ') e--; // lo spazio a fine riga non conta nella larghezza
            tl.push_back({ start, e - start });
            for (start = end; start < n && s[start] == L' '; start++) {}
        }
    }
    float labW = 0, valW = 0, titleW = 0;
    for (auto& l : tl) titleW = std::max(titleW, (float)textWidth(T.title.c_str() + l.first, l.second));
    for (auto& r : T.rows) {
        labW = std::max(labW, (float)textWidth(r.first.c_str(), (int)r.first.size()));
        valW = std::max(valW, (float)textWidth(r.second.c_str(), (int)r.second.size()));
    }
    float rowsW = labW > 0 ? labW + gap + valW : valW;
    float w = std::min(maxW, std::max(titleW, rowsW) + pad * 2);
    float h = pad * 2 + tl.size() * lh + (T.rows.empty() ? 0 : px(ui::TIP_ROWS_GAP) + T.rows.size() * lh) - px(ui::LINE_GAP);
    float x = T.mx + px(ui::TIP_OFFSET_X), y = T.my + px(ui::TIP_OFFSET_Y);
    float edge = px(ui::GAP_S); // mai a filo del bordo della finestra
    if (x + w > G.w - edge) x = std::max(edge, G.w - edge - w);
    if (y + h > G.h - edge) y = std::max(edge, T.my - h - px(ui::TIP_OFFSET_ABOVE));
    x = floorf(x); y = floorf(y) - e.dy;
    drawPanel(x, y, w, h, px(ui::R_S), k); // tooltip: 4 px, come in Windows 11 (sono piccoli)
    float ty = y + pad;
    for (auto& l : tl) { drawText(x + pad, ty, T.title.c_str() + l.first, l.second, fadeA(C_TEXT, k), x + w - pad); ty += lh; }
    if (!T.rows.empty()) ty += px(ui::TIP_ROWS_GAP);
    for (auto& r : T.rows) {
        float vx = x + pad + (labW > 0 && !r.first.empty() ? labW + gap : 0);
        if (!r.first.empty()) drawText(x + pad, ty, r.first, fadeA(C_DIM, k));
        drawText(r.first.empty() ? x + pad : vx, ty, r.second, fadeA(r.first.empty() ? C_DIM : C_TEXT, k), x + w - pad);
        ty += lh;
    }
}

// --- il tooltip di un grafico -------------------------------------------------------------------
// Il campione sotto il mouse (graphAgeAt, core/graph.cpp) lo dà l'app a tipTrack come index, con un
// kind suo per grafico; in appTipBuild lo scrive graphTip. A ogni campione nuovo il tooltip che si
// vede mostra un altro valore (il grafico si è spostato sotto il mouse fermo): l'app lo rifà con
// tipShow

// Il campione di age passi fa: title (il nome del grafico), una riga per serie con il suo nome
// (names[s]) e il valore come lo scrive l'app (fmt, da float a std::wstring: percentuale, byte al
// secondo), poi quanto tempo fa ("12 s fa"), con periodMs tra due campioni. Template anche sulla
// storia (GraphHist): così un'app senza grafici non deve includere core/graph.cpp prima di questo file
template <class Hist, class Fmt>
static bool graphTip(const wchar_t* title, const Hist& g, int age, const wchar_t* const* names, double periodMs, Fmt fmt) {
    if (age < 0 || age >= g.count) return false;
    T.rows.clear();
    T.title = title;
    for (int s = 0; s < g.series; s++) tipRow(names[s], fmt(graphAt(g, s, age)));
    long long sec = llround(age * periodMs / 1000.0);
    wchar_t when[32];
    if (sec <= 0) wcscpy(when, L"adesso");
    else if (sec < 60) _snwprintf(when, 31, L"%lld s fa", sec);
    else _snwprintf(when, 31, L"%lld min %lld s fa", sec / 60, sec % 60);
    tipRow(L"", when);
    return true;
}

// --- i tooltip della tabella ----------------------------------------------------------------------
// Uguali in ogni app: il titolo di una colonna (ordina), il suo imbuto (filtra), il campo del filtro
// per testo con la sua ×. I tipi sono del motore, da TIP_TABLE in su: quelli dell'app stanno sotto.
// L'app li trova con tableTipHeadAt e tableFilterFieldAt e, in appTipBuild, li costruisce con
// tableTipSort, tableTipColFilter e tableTipFilter, poi aggiunge le sue righe se ne ha
enum TipTableKind { TIP_TABLE = 0x1000, TIP_TABLE_SORT = TIP_TABLE, TIP_TABLE_COLFILTER, TIP_TABLE_FILTER };

// Il tooltip dell'intestazione sotto (x, y): l'imbuto di una colonna (TIP_TABLE_COLFILTER) o il suo
// titolo (TIP_TABLE_SORT), con la colonna in index. Sul bordo tra due colonne, o trascinandolo,
// niente (kind 0): lì il clic non ordina. false fuori dall'intestazione. menuCol come in tableGlyphShown
static bool tableTipHeadAt(const TableCols& cols, const TableLayout& lay, const TableWin& win, const TableState& st, const TableHead& hd,
                           int x, int y, float pad, int menuCol, int& kind, int& index) {
    kind = 0;
    index = -1;
    if (y < hd.y || y >= hd.y + hd.h || x < hd.left || x >= hd.right) return false;
    if (win.colDrag >= 0 || tableColBorderAt(cols, lay, x, pad) >= 0) return true;
    int g = tableGlyphAt(cols, lay, win, st, hd, x, y, pad, menuCol);
    kind = g >= 0 ? TIP_TABLE_COLFILTER : TIP_TABLE_SORT;
    index = g >= 0 ? g : tableColAt(cols, lay, x, pad);
    return true;
}

// Il menu delle colonne che l'app apre col tasto destro sull'intestazione (tableMenuCols): nessuno,
// solo le colonne, le colonne e i gruppi (idGroups non 0)
enum TipHeadMenu { TIP_MENU_NONE, TIP_MENU_COLS, TIP_MENU_GROUPS };

// Il titolo della colonna c: "Ordina per…", se è quella dell'ordine il verso di adesso e quello del
// clic, e che cosa fa il tasto destro (menu, TipHeadMenu)
static bool tableTipSort(const TableCols& cols, const TableState& st, int c, int menu) {
    if (c < 0 || c >= cols.n || !cols[c].sortBy) return false;
    T.rows.clear();
    T.title = cols[c].sortBy;
    if (st.sortCol == c) tipRow(L"", st.sortDesc ? L"Ora: decrescente. Clic: crescente" : L"Ora: crescente. Clic: decrescente");
    if (menu == TIP_MENU_COLS) tipRow(L"", L"Tasto destro: colonne da mostrare");
    else if (menu == TIP_MENU_GROUPS) tipRow(L"", L"Tasto destro: colonne da mostrare e raggruppamento");
    return true;
}

// L'imbuto della colonna c: che cosa filtra e, se filtra, che cosa mostra e come si toglie. clearAll:
// i tasti che tolgono i filtri di tutte le colonne (shortcutsOf; vuoto se l'app non ne ha)
template <class R>
static bool tableTipColFilter(const TableCols& cols, const TableState& st, const R& rows, int c, const std::wstring& clearAll) {
    if (c <= 0 || c >= cols.n || !cols[c].filterBy) return false;
    T.rows.clear();
    T.title = cols[c].filterBy;
    if (st.colFilter.on(c)) {
        tipRow(L"Mostra", tableFilterText(rows, st.colFilter, c));
        std::wstring off = L"\x201CTutti\x201D nel menu";
        if (!clearAll.empty()) off += L" \x00B7 " + clearAll + L" (tutte le colonne)";
        tipRow(L"Togli il filtro", off);
    }
    return true;
}

// Il campo del filtro per testo, × compresa: il filtro scritto, come si filtra (hint: in [z]f "Scrivi
// in qualsiasi punto della lista per filtrare i nomi"), le righe dell'app (extra, facoltative: in
// [z]f i tasti dell'anteprima) e come si toglie (clearKeys, poi la ×)
static void tableTipFilter(const TableState& st, const wchar_t* hint, const std::wstring& clearKeys, const InfoRows* extra = nullptr) {
    T.rows.clear();
    T.title = st.filter.empty() ? L"Filtro" : L"Filtro: " + st.filter;
    tipRow(L"", hint);
    if (extra) T.rows.insert(T.rows.end(), extra->begin(), extra->end());
    tipRow(L"Togli il filtro", clearKeys.empty() ? std::wstring(L"\x00D7") : clearKeys + L" \x00B7 \x00D7");
}
