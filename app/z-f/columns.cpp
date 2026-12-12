// [z]f — colonne della lista in Dettagli: quali ci sono, in che ordine, come si chiamano, cosa
// mostrano e quali si vedono. Layout (layoutItems, app.cpp), disegno (render.cpp), bordi
// (listmouse.cpp), impostazioni (settings.cpp) e menu delle colonne (menu.cpp) passano da qui.

// Per COL_*: titolo, tooltip dell'intestazione e dell'imbuto (nullptr: niente filtro), chiave in
// impostazioni.txt ("colonne" e "colonna_<key>"), allineata a destra (Dimensione), primo clic dal più
// recente o dal più grande, larghezza predefinita, mostrata la prima volta (TableColDef)
static const TableColDef kColDefs[COL_COUNT] = {
    { L"Nome",           L"Ordina per nome",              nullptr,                         nullptr,        false, false, 0,          false },
    { L"Data modifica",  L"Ordina per data di modifica",  L"Filtra per data di modifica",  "data",         false, true,  ui::DATE_W, true },
    { L"Dimensione",     L"Ordina per dimensione",        L"Filtra per dimensione",        "dimensione",   true,  true,  ui::SIZE_W, true },
    { L"Destinazione",   L"Ordina per destinazione",      nullptr,                         "destinazione", false, false, ui::LINK_W, true },
    { L"Tipo",           L"Ordina per tipo",              L"Filtra per tipo",              "tipo",         false, false, ui::TYPE_W, true },
    { L"Data creazione", L"Ordina per data di creazione", L"Filtra per data di creazione", "creazione",    false, true,  ui::DATE_W, false },
    { L"Attributi",      L"Ordina per attributi",         L"Filtra per attributi",         "attributi",    false, false, ui::ATTR_W, false },
};
// Da sinistra, dopo Nome (che c'è sempre)
static const int kColOrder[COL_COUNT - 1] = { COL_LINK, COL_TYPE, COL_DATE, COL_CTIME, COL_SIZE, COL_ATTR };
// Con la finestra stretta cedono in quest'ordine, ognuna fino al minimo, prima che Nome scenda
// sotto COL_NAME_MIN: prima le meno usate, per ultime data e dimensione
static const int kColYield[COL_COUNT - 1] = { COL_LINK, COL_ATTR, COL_CTIME, COL_TYPE, COL_DATE, COL_SIZE };
// Le colonne dei file per le funzioni del motore (core/table-cols.cpp); kCols[c] è la definizione
static const TableCols kCols = { kColDefs, COL_COUNT, kColOrder, kColYield };

// La colonna c ha senso nella lista di App ed è tra quelle scelte (menu delle colonne). Questo PC
// ha il tipo di unità e, con un'unità o un percorso di rete, Destinazione (\\server\condivisione,
// listing.cpp); altrove Destinazione c'è solo con almeno un collegamento (links.cpp);
// l'anteprima a destra (noDate) ha solo Dimensione
static bool colWanted(int c, bool noDate) {
    if (c == COL_NAME) return true;
    if (A.cur && A.cur->isDrives) return c == COL_TYPE || (c == COL_LINK && (A.colOn >> c & 1) && !A.cur->lnk.empty());
    if (!(A.colOn >> c & 1)) return false;
    if (noDate) return c == COL_SIZE;
    if (c == COL_LINK) return A.cur && !A.cur->lnk.empty();
    return true;
}
// In Elenco e Icone la colonna c ha la sua etichetta per ordinare nell'intestazione (render.cpp):
// le colonne di Dettagli, tranne Destinazione
static bool colSortLabel(int c) { return c != COL_LINK && colWanted(c, false); }

// La geometria delle colonne della lista di App (anche l'anteprima, nel suo PaneScope), con le
// funzioni del motore (core/table-cols.cpp): inizio e fine del testo
static float colStart(int c) { return tableColStart(kCols, A, c, A.padX); }
static float colEnd(int c) { return tableColEnd(kCols, A, c, A.padX); }

// La colonna che ha la freccia dell'ordinamento: in Dettagli quella dell'ordinamento se si vede; in
// Elenco e Icone se ha la sua etichetta (sortC); altrimenti Nome
static int colArrow() {
    int c = A.sortCol;
    if (A.zoom == ZOOM_DETAILS || c <= COL_NAME || c >= COL_COUNT) return tableColArrow(kCols, A, c);
    for (int i = 0; i < A.sortN; i++) if (A.sortC[i] == c) return c;
    return COL_NAME;
}

// Titolo di una colonna nell'intestazione; arrow: con la freccia dell'ordinamento
static std::wstring colTitle(int col, bool arrow) { return tableColTitle(kCols, col, arrow, A.sortDesc); }

// Colonna con questa chiave di impostazioni.txt, -1 se nessuna
static int colByKey(const std::wstring& k) { return tableColByKey(kCols, k); }

// Testo della cella di Tipo, delle date o di Attributi per una voce (buf: almeno 64 caratteri);
// 0 se la cella è vuota. Destinazione e Dimensione hanno il loro disegno (render.cpp)
static int colText(const Listing* l, int c, const Entry& e, wchar_t* buf) {
    switch (c) {
    case COL_TYPE: {
        const wchar_t* t = l->isDrives ? driveKind((UINT)e.size) : (e.attr & FILE_ATTRIBUTE_DIRECTORY) ? L"Cartella" : nullptr;
        if (t) { int n = (int)std::min<size_t>(wcslen(t), 63); wmemcpy(buf, t, n); buf[n] = 0; return n; }
        if (!e.extOff) return 0;
        int n = (int)std::min<uint32_t>(e.nameLen - e.extOff, 63);
        wmemcpy(buf, l->name(e) + e.extOff, n);
        buf[n] = 0;
        CharUpperBuffW(buf, (DWORD)n);
        return n;
    }
    case COL_DATE:  return fmtDate(e.mtime, buf);
    case COL_CTIME: return e.ctime ? fmtDate(e.ctime, buf) : 0;
    case COL_ATTR:  return attrText(e.attr, buf);
    }
    return 0;
}

// Lunghezza del nome come si mostra nella lista: senza ".estensione" se l'opzione la nasconde (le
// cartelle non ne hanno). Tooltip, anteprima, rinomina e percorsi usano sempre il nome intero
static inline int shownLen(const Entry& e) { return !A.showExt && e.extOff ? (int)e.extOff - 1 : (int)e.nameLen; }

// Il nome di una voce come si mostra nella lista (n: quanti caratteri). In Questo PC quello della
// barra laterale, come in Windows: "Windows (C:)", "Disco locale (C:)" senza etichetta, il nome di
// un percorso di rete; finché la barra non l'ha letto, la lettera. Il filtro per nome usa la voce
// vera ("C:\"). keep: i caratteri finali che restano se il nome non ci sta, " (C:)" di un'unità
// come nella barra laterale (DESIGN §4, drawTextKeepTail); 0 per il resto
static const wchar_t* shownName(const Listing* l, const Entry& e, int& n, int* keep = nullptr) {
    if (keep) *keep = 0;
    if (l->isDrives)
        if (const SideItem* d = driveInfo(std::wstring(l->name(e), e.nameLen))) {
            const std::wstring& lb = d->label;
            n = (int)lb.size();
            if (keep && d->drive && lb.size() > 5 && lb.compare(lb.size() - 2, 2, L":)") == 0) *keep = 5;
            return lb.c_str();
        }
    n = shownLen(e);
    return l->name(e);
}

// --- valori di una colonna: filtro per colonna (e i gruppi, che li riusano) -------------------------
// colBucket dice in quale valore della colonna sta una voce. Le chiavi non dipendono dalla lettura
// (un'estensione è il suo testo), così il filtro resta uguale quando la cartella si rilegge.

static bool colFilterable(int c) { return c >= 0 && c < COL_COUNT && kCols[c].filterBy; }

// Tipo: cartelle, senza estensione, un'estensione (con il suo testo); in Questo PC TK_DRIVE + il tipo
// di unità (Entry::size)
enum : uint32_t { TK_DIR = 0, TK_NOEXT = 1, TK_EXT = 2, TK_DRIVE = 16 };
// Date: i periodi dal più vicino, nell'ordine in cui si provano; prima di quest'anno la chiave è
// l'anno stesso (>= 1601, oltre DK_NONE)
enum : uint32_t { DK_FUTURE = 0, DK_TODAY, DK_YESTERDAY, DK_WEEK, DK_LASTWEEK, DK_MONTH, DK_LASTMONTH, DK_YEAR, DK_NONE };
// Dimensione: le cartelle senza un totale, poi le fasce (kSizeTop: il massimo di ognuna)
enum : uint32_t { SK_DIR = 0, SK_EMPTY, SK_16K, SK_1M, SK_128M, SK_1G, SK_4G, SK_MORE };
static const uint64_t kSizeTop[] = { 0, 16ull << 10, 1ull << 20, 128ull << 20, 1ull << 30, 4ull << 30 }; // da SK_EMPTY
// Attributi: un bit per lettera (kAttrBits, nel loro ordine), anche più d'uno; AK_NONE senza nessuno
static constexpr int kAttrN = (int)(sizeof(kAttrBits) / sizeof(kAttrBits[0]));
static constexpr uint32_t AK_NONE = 1u << kAttrN;

static const wchar_t* const kDateLabels[] = { L"Data futura", L"Oggi", L"Ieri", L"Questa settimana", L"Settimana scorsa",
                                              L"Questo mese", L"Mese scorso", L"Quest'anno", L"Senza data" };
static const wchar_t* const kSizeLabels[] = { L"Cartelle", L"Vuoti", L"Fino a 16 KB", L"Fino a 1 MB", L"Fino a 128 MB",
                                              L"Fino a 1 GB", L"Fino a 4 GB", L"Oltre 4 GB" };
static const wchar_t* const kAttrLabels[] = { L"Sola lettura (R)", L"Nascosto (H)", L"Sistema (S)", L"Archivio (A)",
                                              L"Compresso (C)", L"Crittografato (E)", L"Nessun attributo" };
static constexpr int kAttrKeys = (int)(sizeof(kAttrLabels) / sizeof(kAttrLabels[0])); // le lettere e AK_NONE
static_assert(kAttrKeys == kAttrN + 1, "un'etichetta per lettera, più Nessun attributo");
static constexpr int kYearTable = 1980; // gli inizi d'anno precalcolati arrivano fin qui; prima si calcolano voce per voce

// Ciò che colBucket deve sapere oltre alla voce, calcolato una volta per applicazione (colCtxInit):
// gli inizi dei periodi in ora locale, come FILETIME UTC, e i totali delle cartelle già contati
struct ColCtx {
    const Listing* l = nullptr;
    uint64_t from[DK_NONE] = {};    // inizio di ogni periodo; from[DK_FUTURE] è domani
    int year = 0;                   // l'anno in corso: yearFrom[i] è l'inizio di year - 1 - i
    std::vector<uint64_t> yearFrom;
    std::vector<uint64_t> dirTotal; // Dimensione: per indice di voce, UINT64_MAX se non noto (o non cartella)
};

static constexpr uint64_t kDay100ns = 864000000000ull;
// Mezzanotte locale del giorno di st (data locale) come FILETIME UTC: l'ora legale la decide Windows
static uint64_t localMidnight(SYSTEMTIME st) {
    st.wHour = st.wMinute = st.wSecond = st.wMilliseconds = 0;
    SYSTEMTIME u;
    FILETIME f;
    if (!TzSpecificLocalTimeToSystemTime(nullptr, &st, &u)) u = st;
    return SystemTimeToFileTime(&u, &f) ? fileTime64(f) : 0;
}
// La data locale di st spostata di days giorni (solo calendario, senza fusi)
static SYSTEMTIME dayAdd(SYSTEMTIME st, int days) {
    st.wHour = st.wMinute = st.wSecond = st.wMilliseconds = 0;
    FILETIME f;
    if (!SystemTimeToFileTime(&st, &f)) return st;
    uint64_t v = fileTime64(f) + (uint64_t)((int64_t)days * (int64_t)kDay100ns);
    f.dwLowDateTime = (DWORD)v;
    f.dwHighDateTime = (DWORD)(v >> 32);
    FileTimeToSystemTime(&f, &st);
    return st;
}

// La prossima mezzanotte locale come FILETIME UTC: fin lì valgono "Oggi", "Ieri"… di colCtxInit
static uint64_t nextLocalMidnight() {
    SYSTEMTIME now;
    GetLocalTime(&now);
    return localMidnight(dayAdd(now, 1));
}

static bool colNeedsTotals(const Listing* l) { return A.dirSizes && !l->isDrives && !l->zipLen; }

// cols: un bit per COL_* che si chiederà a colBucket (date e Dimensione hanno qualcosa da preparare)
static void colCtxInit(ColCtx& c, const Listing* l, uint32_t cols) {
    c.l = l;
    if (cols & (1u << COL_DATE | 1u << COL_CTIME)) {
        SYSTEMTIME now;
        GetLocalTime(&now);
        c.from[DK_FUTURE] = localMidnight(dayAdd(now, 1)); // lo stesso now di tutti i periodi
        c.from[DK_TODAY] = localMidnight(now);
        c.from[DK_YESTERDAY] = localMidnight(dayAdd(now, -1));
        SYSTEMTIME mon = dayAdd(now, -((now.wDayOfWeek + 6) % 7)); // la settimana comincia di lunedì
        c.from[DK_WEEK] = localMidnight(mon);
        c.from[DK_LASTWEEK] = localMidnight(dayAdd(mon, -7));
        SYSTEMTIME m = now;
        m.wDay = 1;
        c.from[DK_MONTH] = localMidnight(m);
        if (m.wMonth == 1) { m.wMonth = 12; m.wYear--; } else m.wMonth--;
        c.from[DK_LASTMONTH] = localMidnight(m);
        SYSTEMTIME y = now;
        y.wMonth = y.wDay = 1;
        c.from[DK_YEAR] = localMidnight(y);
        c.year = now.wYear;
        c.yearFrom.clear();
        for (int yy = now.wYear - 1; yy >= kYearTable; yy--) { y.wYear = (WORD)yy; c.yearFrom.push_back(localMidnight(y)); }
    }
    if ((cols & 1u << COL_SIZE) && colNeedsTotals(l)) dirSizeTotals(l, c.dirTotal);
    else c.dirTotal.clear();
}

static uint32_t colDateKey(uint64_t t, const ColCtx& c) {
    if (!t) return DK_NONE;
    if (t >= c.from[DK_FUTURE]) return DK_FUTURE;
    // Il primo periodo che comincia prima: gli inizi non sono in ordine (la settimana può cominciare
    // nel mese scorso), ma ogni periodo è provato dopo quelli più vicini
    for (uint32_t k = DK_TODAY; k <= DK_YEAR; k++) if (t >= c.from[k]) return k;
    for (size_t i = 0; i < c.yearFrom.size(); i++) if (t >= c.yearFrom[i]) return (uint32_t)(c.year - 1 - (int)i);
    FILETIME f = { (DWORD)t, (DWORD)(t >> 32) };
    SYSTEMTIME u, loc;
    if (!FileTimeToSystemTime(&f, &u)) return DK_NONE;
    if (!SystemTimeToTzSpecificLocalTime(nullptr, &u, &loc)) loc = u;
    return std::max<uint32_t>(loc.wYear, DK_NONE + 1);
}

// Valore della voce i di c.l nella colonna col (FileRows::bucket). Il testo, per un'estensione di
// Tipo, è l'estensione in minuscolo (dentro Listing::lower, finisce col nome)
static TableBucket colBucket(int col, uint32_t i, const ColCtx& c) {
    const Listing* l = c.l;
    const Entry& e = l->e[i];
    bool dir = (e.attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    switch (col) {
    case COL_TYPE:
        if (l->isDrives) return { TK_DRIVE + (uint32_t)e.size, nullptr };
        if (dir) return { TK_DIR, nullptr };
        if (!e.extOff) return { TK_NOEXT, nullptr };
        return { TK_EXT, l->lowerName(e) + e.extOff };
    case COL_DATE:  return { colDateKey(e.mtime, c), nullptr };
    case COL_CTIME: return { colDateKey(e.ctime, c), nullptr };
    case COL_SIZE: {
        uint64_t s = e.size;
        if (dir && !l->zipLen) { // il totale contato (dirsize.cpp), se c'è: come nella colonna
            if (i >= c.dirTotal.size() || c.dirTotal[i] == UINT64_MAX) return { SK_DIR, nullptr };
            s = c.dirTotal[i];
        } else if (dir && !A.dirSizes) { // zip: le cartelle hanno il totale, che si mostra con l'opzione
            return { SK_DIR, nullptr };
        }
        uint32_t k = SK_EMPTY;
        while (k < SK_MORE && s > kSizeTop[k - SK_EMPTY]) k++;
        return { k, nullptr };
    }
    case COL_ATTR: {
        uint32_t m = 0;
        for (int i = 0; i < kAttrN; i++) if (e.attr & kAttrBits[i]) m |= 1u << i;
        return { m ? m : AK_NONE, nullptr };
    }
    }
    return { 0, nullptr };
}

// Testo di un valore (menu del filtro, tooltip). Attributi: v.key è un bit solo
static std::wstring colValueLabel(int col, const TableValue& v) {
    switch (col) {
    case COL_TYPE: {
        if (v.key >= TK_DRIVE) return driveKind(v.key - TK_DRIVE);
        if (v.key == TK_DIR) return L"Cartelle";
        if (v.key == TK_NOEXT) return L"Senza estensione";
        std::wstring s = v.text; // come nella colonna: in maiuscolo
        if (!s.empty()) CharUpperBuffW(&s[0], (DWORD)s.size());
        return s;
    }
    case COL_DATE: case COL_CTIME:
        return v.key <= DK_NONE ? std::wstring(kDateLabels[v.key]) : std::to_wstring(v.key);
    case COL_SIZE:
        return v.key <= SK_MORE ? kSizeLabels[v.key] : L"";
    case COL_ATTR:
        for (int i = 0; i < kAttrKeys; i++) if (v.key == 1u << i) return kAttrLabels[i];
        return L"";
    }
    return L"";
}

// Ordine dei valori di una colonna, nel menu del filtro e nei gruppi. Tipo: i tipi di unità (Questo
// PC), "Cartelle", "Senza estensione", poi le estensioni dalla A; date: i periodi dal più vicino, gli
// anni dal più recente, "Senza data"; Dimensione e Attributi: per chiave (le fasce crescono, gli
// attributi nell'ordine delle lettere)
static int colValueClass(int c, const TableValue& v) {
    if (c == COL_TYPE) return v.key >= TK_DRIVE ? 0 : v.key == TK_DIR ? 1 : v.key == TK_NOEXT ? 2 : 3;
    if (c == COL_DATE || c == COL_CTIME) return v.key < DK_NONE ? 0 : v.key > DK_NONE ? 1 : 2;
    return 0;
}
static bool colValueBefore(int c, const TableValue& a, const TableValue& b) {
    int ka = colValueClass(c, a), kb = colValueClass(c, b);
    if (ka != kb) return ka < kb;
    if (c == COL_TYPE && a.key == TK_EXT) return a.text < b.text;
    if ((c == COL_DATE || c == COL_CTIME) && ka == 1) return a.key > b.key; // gli anni, dal più recente
    return a.key < b.key;
}

// --- gruppi: le voci della vista divise per il valore di una colonna ----------------------------
// Tipo, date e Dimensione; Attributi no: una voce ha più attributi, e in un gruppo sta una volta
// sola (scelta di Zyruel). In Questo PC solo Tipo, i tipi di unità
static bool colGroupable(int c, const Listing* l) {
    if (!l) return false;
    if (l->isDrives) return c == COL_TYPE;
    return c == COL_TYPE || c == COL_DATE || c == COL_CTIME || c == COL_SIZE;
}
// La lista di App è raggruppata (anche con la vista vuota: la geometria di Elenco cambia lo stesso)
static bool grouped() { return colGroupable(A.groupCol, A.cur); }
// La vista dipende dai totali delle cartelle (filtro o gruppi per Dimensione): un totale appena contato
// può far entrare o uscire una cartella, o spostarla da "Cartelle" alla sua fascia (onDirSize)
static bool viewUsesDirTotals() { return A.colFilter.on(COL_SIZE) || (grouped() && A.groupCol == COL_SIZE); }
// La vista dipende dal giorno (filtro o gruppi per una data): "Oggi" e "Ieri" cambiano a mezzanotte
// (dayTimerUpdate)
static bool viewUsesDates() {
    return A.colFilter.on(COL_DATE) || A.colFilter.on(COL_CTIME) ||
           (grouped() && (A.groupCol == COL_DATE || A.groupCol == COL_CTIME));
}
// Le colonne per cui applyFilter prepara il ColCtx: quelle filtrate e quella dei gruppi. Uno solo per
// filtro e gruppi: per Dimensione dirSizeTotals prende DS.lock e su WinSxS costa circa 6,6 ms
static uint32_t viewCtxCols() {
    uint32_t cols = A.colFilter.cols();
    if (grouped()) cols |= 1u << A.groupCol;
    return cols;
}

// --- le voci di una cartella come righe della tabella (core/table.h) -------------------------------
static_assert(COL_COUNT <= TABLE_COLS, "le colonne dei file stanno negli array della tabella");

// La sorgente delle righe per la tabella del motore: le voci di un Listing, con il ColCtx preparato
// per le colonne cols (quelle filtrate, quella dei gruppi o quella contata nel menu del filtro).
// Senza cols (l'ordinamento) non legge niente di App: sortListing la usa anche sul thread di lettura
struct FileRows {
    const Listing* l;
    // Le voci, lette una volta: il confronto le legge 1,7 milioni di volte ordinando 100.000 voci, e
    // passando ogni volta da l l'ordinamento costava 2 ms in più (prove\tabella-misura.cpp)
    const Entry* E;
    ColCtx ctx;
    std::vector<const std::wstring*> tg; // Destinazione: la stringa di ogni voce (sortReady), nullptr senza
    explicit FileRows(const Listing* list, uint32_t cols = 0) : l(list), E(list ? list->e.data() : nullptr) {
        if (l && cols) colCtxInit(ctx, l, cols);
    }
    // Prima di ordinare per col: per Destinazione le stringhe delle destinazioni, una volta sola
    void sortReady(int col) {
        if (col != COL_LINK) return;
        tg.assign(l->e.size(), nullptr);
        for (size_t k = 0; k < l->lnk.size(); k++)
            if (!l->lnkTo[k].path.empty()) tg[l->lnk[k]] = &l->lnkTo[k].path;
    }
    uint32_t count() const { return l ? (uint32_t)l->e.size() : 0; }
    // I testi da misurare per adattare la colonna c al contenuto (tableColFit; listmouse.cpp, dopo
    // le destinazioni dei collegamenti e le dimensioni delle cartelle)
    template <class Fn> void fitTexts(int c, const std::vector<uint32_t>& view, Fn&& fn) const;
    // Le cartelle sempre prima; a pari valore la chiave naturale del nome, poi l'indice
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        const Entry& x = E[a];
        const Entry& y = E[b];
        bool dx = (x.attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
        bool dy = (y.attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (dx != dy) return dx;
        int c = 0;
        if (col == COL_DATE) c = x.mtime < y.mtime ? -1 : (x.mtime > y.mtime ? 1 : 0);
        else if (col == COL_CTIME) c = x.ctime < y.ctime ? -1 : (x.ctime > y.ctime ? 1 : 0);
        else if (col == COL_SIZE) { if (!l->isDrives) c = x.size < y.size ? -1 : (x.size > y.size ? 1 : 0); } // cartelle: totale noto o 0
        else if (col == COL_TYPE) {
            if (l->isDrives) c = x.size < y.size ? -1 : (x.size > y.size ? 1 : 0); // il tipo di unità
            else if (!dx) c = extCmp(l, x, y);
        } else if (col == COL_ATTR) {
            wchar_t p[8], q[8]; // come si leggono le lettere: "A" prima di "HA", e senza attributi prima
            attrText(x.attr, p);
            attrText(y.attr, q);
            c = wcscmp(p, q);
        } else if (col == COL_LINK) {
            const std::wstring *p = tg[a], *q = tg[b];
            if (!p != !q) return p != nullptr; // senza destinazione in fondo, in tutti e due i versi
            if (p) c = _wcsicmp(p->c_str(), q->c_str());
        }
        if (c == 0) c = keyCmp(l, x, y);
        if (c == 0) c = a < b ? -1 : (a > b ? 1 : 0);
        return desc ? c > 0 : c < 0;
    }
    bool textHas(uint32_t row, const wchar_t* lower) const { return wcsstr(l->lowerName(l->e[row]), lower) != nullptr; }
    TableBucket bucket(int col, uint32_t row) const { return colBucket(col, row, ctx); }
    std::wstring label(int col, const TableValue& v) const { return colValueLabel(col, v); }
    bool valueBefore(int col, const TableValue& a, const TableValue& b) const { return colValueBefore(col, a, b); }
    bool valueDesc(int col) const { return col == COL_DATE || col == COL_CTIME; } // il menu delle date va dal più recente
    bool flags(int col) const { return col == COL_ATTR; }                        // una voce in ogni suo attributo
    bool groupable(int col) const { return colGroupable(col, l); }
};

// L'ordine delle voci di l per la colonna col (dichiarata in listing.cpp: la usa il thread di lettura)
static void sortListing(const Listing* l, std::vector<uint32_t>& o, int col, bool desc) {
    FileRows rows(l);
    rows.sortReady(col);
    tableSort(rows, o, col, desc);
}

// --- intestazione di Dettagli: il titolo e l'imbuto del filtro ------------------------------------
// Dove sta l'intestazione delle colonne, per il motore: solo quella della lista principale (bodyY è
// del riquadro, non della lista: l'anteprima di una cartella non ha intestazione). Sopra le voci, il
// titolo di Nome dopo lo spazio dell'icona (nameX) fino al primo bordo
static TableHead colHead() {
    return { A.listX, A.listR - A.sbW, A.bodyY, A.headH, A.bodyY + floorf((A.rowH - F.lineH) * 0.5f), A.nameX, A.nameEnd };
}
// La colonna del menu del filtro aperto, -1 se il menu aperto non è quello: il suo imbuto si vede
// (tableGlyphShown)
static int colFltMenu() { return A.menu.open && A.menu.kind == MENU_FILTER ? A.menu.target : -1; }
