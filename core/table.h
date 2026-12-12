// [z] — la tabella, i dati: ordine, filtro per testo e per colonna, valori di una colonna con i
// conteggi, gruppi. Le righe sono quelle dell'app, la tabella ne conosce solo l'indice (uint32_t).
//
// Le funzioni sono template sulla sorgente delle righe, una struttura dell'app che dice per ogni
// colonna il confronto, il valore (la "fascia") e il suo testo. In [z]f è FileRows (columns.cpp), con
// le voci di una cartella. Template e non una funzione per colonna dietro un puntatore: ordinare
// 100.000 righe chiama il confronto circa 1,7 milioni di volte, e così il compilatore lo espande dentro
// l'ordinamento (prove\tabella-misura.cpp). La sorgente R ha:
//
//   uint32_t count() const;                                  // le righe, da 0
//   bool less(int col, uint32_t a, uint32_t b, bool desc) const; // a prima di b, nel verso desc
//   bool textHas(uint32_t row, const wchar_t* lower) const;  // filtro per testo (needle minuscolo)
//   TableBucket bucket(int col, uint32_t row) const;         // il valore della riga nella colonna
//   std::wstring label(int col, const TableValue& v) const;  // il testo di un valore (menu, gruppi)
//   bool valueBefore(int col, const TableValue&, const TableValue&) const; // l'ordine dei valori
//   bool valueDesc(int col) const;   // i valori vanno dal più grande o recente (le date)
//   bool flags(int col) const;       // la chiave è un insieme di bit, e la riga sta in ognuno
//   bool groupable(int col) const;
//
// Quello che il valore di una riga richiede di preparare (in [z]f date locali e totali delle
// cartelle) lo prepara la sorgente quando nasce, per le colonne che le si chiedono (quelle che
// filtrano, TableFilter::cols, e quelle che si contano o raggruppano); prima di tableSort, quello che serve al confronto della colonna
// dell'ordinamento (in [z]f le destinazioni dei collegamenti, FileRows::sortReady).

constexpr int TABLE_COLS = 24; // le colonne di una tabella: array fissi, niente allocazioni. Il tetto vero è 32: le maschere di colonna (colOn, TableFilter::cols) sono uint32_t con 1u << c
static_assert(TABLE_COLS <= 32, "le maschere di colonna sono uint32_t: oltre 32 colonne vanno allargate (colOn, TableFilter::cols, i menu)");

// Il valore di una riga in una colonna: una chiave, e per i valori che sono un testo (in [z]f le
// estensioni di Tipo) il testo. text non vuoto: si confronta il testo, non la chiave
struct TableValue { uint32_t key = 0; std::wstring text; };
// Lo stesso, come lo dà la sorgente per una riga: il testo resta dov'è (nei dati dell'app) finché
// lo si usa
struct TableBucket { uint32_t key; const wchar_t* text; };
static bool tableValueSame(const TableValue& a, const TableValue& b) { return a.key == b.key && a.text == b.text; }

// Filtro per colonna: per ogni colonna le chiavi dei valori scelti e i testi scelti (in ordine, per
// la ricerca binaria), con la chiave che quei testi hanno (textKey). Vuoto: la colonna non filtra
struct TableFilter {
    std::vector<uint32_t> keys[TABLE_COLS];
    std::vector<std::wstring> texts[TABLE_COLS];
    uint32_t textKey[TABLE_COLS] = {};
    bool on(int c) const { return !keys[c].empty() || !texts[c].empty(); }
    bool any() const { for (int c = 0; c < TABLE_COLS; c++) if (on(c)) return true; return false; }
    void clear(int c) { keys[c].clear(); texts[c].clear(); }
    void clear() { for (int c = 0; c < TABLE_COLS; c++) clear(c); }
    // Le colonne che filtrano, un bit per colonna, tranne skip: quelle che la sorgente deve preparare
    uint32_t cols(int skip = -1) const {
        uint32_t m = 0;
        for (int c = 0; c < TABLE_COLS; c++) if (c != skip && on(c)) m |= 1u << c;
        return m;
    }
};

static std::vector<std::wstring>::const_iterator tableTextFind(const std::vector<std::wstring>& v, const wchar_t* x) {
    return std::lower_bound(v.begin(), v.end(), x, [](const std::wstring& a, const wchar_t* b) { return wcscmp(a.c_str(), b) < 0; });
}
static bool tableFilterHas(const TableFilter& f, int c, const TableValue& v) {
    if (!v.text.empty()) {
        auto it = tableTextFind(f.texts[c], v.text.c_str());
        return it != f.texts[c].end() && *it == v.text;
    }
    return std::find(f.keys[c].begin(), f.keys[c].end(), v.key) != f.keys[c].end();
}
// Aggiunge il valore al filtro della colonna, o lo toglie se c'era
static void tableFilterFlip(TableFilter& f, int c, const TableValue& v) {
    if (!v.text.empty()) {
        auto& t = f.texts[c];
        auto it = tableTextFind(t, v.text.c_str());
        if (it != t.end() && *it == v.text) t.erase(it);
        else { t.insert(it, v.text); f.textKey[c] = v.key; }
        return;
    }
    auto& k = f.keys[c];
    auto it = std::find(k.begin(), k.end(), v.key);
    if (it != k.end()) k.erase(it); else k.push_back(v.key);
}

// Un gruppo: il valore della colonna di raggruppamento, le sue righe nella vista (da first, n: 0 se
// è chiuso), quelle che passano i filtri (total), e dove comincia lungo l'asse dello scorrimento, in
// coordinate del contenuto (at: lo mette la geometria dell'app)
struct Group { TableValue v; int first = 0, n = 0, total = 0; bool closed = false; float at = 0; };

// Lo stato di una tabella: ordine, vista dopo i filtri, selezione, scorrimento, filtri, gruppi,
// ordinamento. L'app la eredita nella sua lista (in [z]f TabList), così le sue funzioni la leggono
// con i nomi di sempre e una scheda la scambia intera
struct TableState {
    std::vector<uint32_t> order;      // ordinamento corrente
    std::vector<uint32_t> view;       // dopo il filtro
    std::vector<uint8_t> selFlags;    // selezione, per indice di riga: resiste a ordinamento, filtro e ricariche
    int sel = 0;                      // cursore (indice nella vista)
    int anchor = -1;                  // riga da cui partono gli intervalli con Shift (indice di riga)
    float scrollY = 0, scrollTarget = 0; // scorrimento lungo l'asse della vista
    std::wstring filter;              // filtro per testo
    TableFilter colFilter;            // filtri delle colonne, dopo quello per testo
    // Gruppi: la colonna per cui si raggruppa (-1 nessuna), la tabella dei gruppi della vista e i
    // valori dei gruppi chiusi
    int groupCol = -1;
    std::vector<Group> groups;
    std::vector<TableValue> groupClosed;
    int sortCol = 0;
    bool sortDesc = false;
};

// --- ordine ---------------------------------------------------------------------------------------
// Tutte le righe della sorgente in order, nell'ordine della colonna col
template <class R> static void tableSort(const R& rows, std::vector<uint32_t>& order, int col, bool desc) {
    order.resize(rows.count());
    for (uint32_t i = 0; i < (uint32_t)order.size(); i++) order[i] = i;
    std::sort(order.begin(), order.end(), [&rows, col, desc](uint32_t a, uint32_t b) { return rows.less(col, a, b, desc); });
}

// --- filtro ---------------------------------------------------------------------------------------
// Il filtro delle colonne pronto per le righe (una volta per applicazione): le chiavi sotto 64 come
// bit (una colonna di bit, flags, come la sua maschera), le altre cercate nell'elenco, i testi con la
// ricerca binaria
struct TableMatch {
    const TableFilter* f = nullptr;
    int cols[TABLE_COLS] = {}, n = 0;
    uint64_t bits[TABLE_COLS] = {};
    bool flags[TABLE_COLS] = {};
};
// skip: la colonna da non applicare (i conteggi del suo menu), -1 nessuna. false: nessun filtro
template <class R> static bool tableMatchInit(TableMatch& m, const R& rows, const TableFilter& f, int skip) {
    for (int c = 0; c < TABLE_COLS; c++) {
        if (c == skip || !f.on(c)) continue;
        m.cols[m.n++] = c;
        m.flags[c] = rows.flags(c);
        for (uint32_t k : f.keys[c])
            if (m.flags[c]) m.bits[c] |= k;
            else if (k < 64) m.bits[c] |= 1ull << k;
    }
    m.f = &f;
    return m.n > 0;
}
template <class R> static bool tableMatches(const TableMatch& m, const R& rows, uint32_t row) {
    for (int i = 0; i < m.n; i++) {
        int c = m.cols[i];
        TableBucket b = rows.bucket(c, row);
        bool ok;
        if (m.flags[c]) ok = (b.key & m.bits[c]) != 0;
        else if (b.text) { const auto& t = m.f->texts[c]; auto it = tableTextFind(t, b.text); ok = it != t.end() && *it == b.text; }
        else if (b.key < 64) ok = (m.bits[c] >> b.key) & 1;
        else ok = std::find(m.f->keys[c].begin(), m.f->keys[c].end(), b.key) != m.f->keys[c].end();
        if (!ok) return false;
    }
    return true;
}

// Il filtro per testo e quelli delle colonne, preparati una volta: per tutta la vista
// (tableFilterInto) o per una riga sola. Falso se non c'è niente da filtrare
struct TableTest { std::wstring needle; TableMatch m; bool cols = false; };
template <class R> static bool tableTestInit(TableTest& t, const R& rows, const TableState& st, int skip) {
    t.cols = rows.count() && tableMatchInit(t.m, rows, st.colFilter, skip);
    t.needle = st.filter;
    if (!t.needle.empty()) CharLowerBuffW(&t.needle[0], (DWORD)t.needle.size());
    return !t.needle.empty() || t.cols;
}
template <class R> static bool tableTestPass(const TableTest& t, const R& rows, uint32_t row) {
    if (!t.needle.empty() && !rows.textHas(row, t.needle.c_str())) return false;
    return !t.cols || tableMatches(t.m, rows, row);
}

// Le righe dell'ordine corrente che passano il filtro per testo (sottostringa, maiuscole e minuscole
// indifferenti) e quelli delle colonne, tranne quello della colonna skip (-1: tutti): la vista, e le
// righe da contare nel menu del filtro di una colonna. La sorgente è pronta per le colonne filtrate
template <class R> static void tableFilterInto(const R& rows, const TableState& st, std::vector<uint32_t>& out, int skip) {
    out.clear();
    TableTest t;
    if (!tableTestInit(t, rows, st, skip)) { out = st.order; return; }
    out.reserve(st.order.size());
    for (uint32_t i : st.order)
        if (tableTestPass(t, rows, i)) out.push_back(i);
}

// --- valori di una colonna ------------------------------------------------------------------------
// I valori distinti di una colonna, ognuno col suo numero di righe (menu del filtro, gruppi): at dà
// l'indice del valore in vals, aggiungendolo la prima volta. Le chiavi sotto 64 da una tabella, le
// altre (poche; in [z]f anni, percorsi di rete e "Nessun attributo") da un elenco, i testi da una
// mappa, che deve restare dov'è finché si conta (nei dati dell'app, o in TableFilter::texts)
struct TableCount { TableValue v; int n = 0; };
struct TableTally {
    std::vector<TableCount> vals;
    int slot[64];                                       // "small" è una macro degli header RPC
    std::vector<std::pair<uint32_t, int>> big;
    std::unordered_map<std::wstring_view, int> texts;
    TableTally() { std::fill(slot, slot + 64, -1); }
    int at(uint32_t key, const wchar_t* text) {
        int i = (int)vals.size();
        if (text) {
            auto it = texts.find(std::wstring_view(text));
            if (it != texts.end()) return it->second;
            texts.emplace(std::wstring_view(text), i);
        } else if (key < 64) {
            if (slot[key] >= 0) return slot[key];
            slot[key] = i;
        } else {
            for (auto& b : big) if (b.first == key) return b.second;
            big.emplace_back(key, i);
        }
        vals.push_back(TableCount{ TableValue{ key, text ? text : L"" }, 0 });
        return i;
    }
};

// I valori della colonna c tra le righe vis (quelle che passano gli altri filtri), ognuno col numero
// di righe, nell'ordine di valueBefore; con i valori scelti in f che non ci sono più (0), per poterli
// togliere. Una colonna di bit conta una riga in ogni suo bit. La sorgente è pronta per la colonna c
template <class R>
static void tableValues(const R& rows, int c, const std::vector<uint32_t>& vis, const TableFilter& f, std::vector<TableCount>& out) {
    TableTally t;
    bool flags = rows.flags(c);
    for (uint32_t k : f.keys[c]) {                      // i valori scelti ci sono anche senza righe
        if (flags) { for (uint32_t m = k; m; m &= m - 1) t.at(m & (0u - m), nullptr); }
        else t.at(k, nullptr);
    }
    for (const std::wstring& x : f.texts[c]) t.at(f.textKey[c], x.c_str());
    for (uint32_t row : vis) {
        TableBucket b = rows.bucket(c, row);
        if (flags) { for (uint32_t m = b.key; m; m &= m - 1) t.vals[t.at(m & (0u - m), nullptr)].n++; }
        else t.vals[t.at(b.key, b.text)].n++;
    }
    out.swap(t.vals);
    std::sort(out.begin(), out.end(), [&](const TableCount& a, const TableCount& b) { return rows.valueBefore(c, a.v, b.v); });
}

// I valori scelti nel filtro della colonna c, " · " tra l'uno e l'altro (tooltip dell'imbuto),
// nell'ordine dei valori: il filtro li tiene nell'ordine dei clic, e i testi a parte
template <class R> static std::wstring tableFilterText(const R& rows, const TableFilter& f, int c) {
    std::vector<TableValue> vs;
    for (uint32_t k : f.keys[c]) vs.push_back(TableValue{ k, L"" });
    for (const std::wstring& x : f.texts[c]) vs.push_back(TableValue{ f.textKey[c], x });
    std::sort(vs.begin(), vs.end(), [&](const TableValue& a, const TableValue& b) { return rows.valueBefore(c, a, b); });
    std::wstring s;
    for (const TableValue& v : vs) { if (!s.empty()) s += L" \x00B7 "; s += rows.label(c, v); }
    return s;
}

// --- gruppi ---------------------------------------------------------------------------------------
// La vista divisa in gruppi (st.groups) per il valore della colonna st.groupCol, nell'ordine di
// valueBefore, rovesciato se la tabella è ordinata per la stessa colonna nel verso opposto a quello
// dei valori (valueDesc): in [z]f, ordinando per Dimensione dal più grande il primo gruppo è il più
// grande. Dentro un gruppo resta l'ordine della vista (ordinamento stabile per rango, in O(n)). Le
// righe dei gruppi chiusi escono dalla vista, come col filtro; il gruppo resta, col suo numero. La
// sorgente è pronta per la colonna dei gruppi
template <class R> static void tableGroupsBuild(const R& rows, TableState& st) {
    st.groups.clear();
    int c = st.groupCol;
    if (!rows.groupable(c) || st.view.empty()) return;
    TableTally t;
    std::vector<int> gid(st.view.size());
    for (size_t i = 0; i < st.view.size(); i++) {
        TableBucket b = rows.bucket(c, st.view[i]);
        gid[i] = t.at(b.key, b.text);
        t.vals[gid[i]].n++;
    }
    std::vector<int> rank(t.vals.size());
    for (size_t i = 0; i < rank.size(); i++) rank[i] = (int)i;
    bool rev = st.sortCol == c && st.sortDesc != rows.valueDesc(c);
    std::sort(rank.begin(), rank.end(), [&](int a, int b) {
        return rev ? rows.valueBefore(c, t.vals[b].v, t.vals[a].v) : rows.valueBefore(c, t.vals[a].v, t.vals[b].v);
    });
    std::vector<int> start(t.vals.size(), -1); // dove va la prossima riga di ogni valore; -1: gruppo chiuso
    int pos = 0;
    for (int g : rank) {
        Group gr;
        gr.v = std::move(t.vals[g].v);
        gr.total = t.vals[g].n;
        for (const TableValue& v : st.groupClosed) if (tableValueSame(v, gr.v)) { gr.closed = true; break; }
        gr.first = pos;
        gr.n = gr.closed ? 0 : gr.total;
        if (!gr.closed) start[g] = pos;
        pos += gr.n;
        st.groups.push_back(std::move(gr));
    }
    std::vector<uint32_t> out((size_t)pos);
    for (size_t i = 0; i < st.view.size(); i++)
        if (start[gid[i]] >= 0) out[(size_t)start[gid[i]]++] = st.view[i];
    st.view.swap(out);
}
