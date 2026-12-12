// Misura e verifica di ordine, filtri, valori e gruppi della lista di [z]f su 100.000 voci, con il
// codice vero (prompt 069: la tabella in core/), e delle colonne di Dettagli: geometria, bordi,
// intestazione e imbuto, larghezze impostate, trascinate e adattate, i tre menu (prompt 079), e delle
// righe nelle tre viste, con e senza gruppi: geometria a linee, scorrimento, tastiera, selezione
// (prompt 080). Il testo si misura senza GPU (textReady); APPDATA punta a una cartella che non c'è, perché
// l'adattamento salva le impostazioni. Compila la unity build intera di [z]f, senza
// wWinMain (ZF_NO_MAIN), crea lo stato di una finestra senza la finestra e un Listing finto con le
// funzioni di lettura (addEntry, buildKeys, buildLower): nomi con numeri ed estensioni, date e
// dimensioni a caso, seme fisso. Le date stanno tra l'una e le 23 di un giorno, contando i giorni
// dalla mezzanotte di oggi: i valori del filtro ("Oggi", "Questa settimana"…) non cambiano con l'ora
// a cui si esegue, se non a cavallo della mezzanotte.
//
// Senza argomenti misura: ogni riga è la mediana di 20 giri (ms); due esecuzioni dello stesso exe
// danno il rumore. Le misure in Dettagli con una cartella vera restano a /prova (F12).
// Con "verifica" scrive un'impronta di ogni risultato (ordine, vista, valori con i conteggi, gruppi,
// testo del filtro): l'exe di prima e quello di dopo un cambio devono scrivere le stesse righe.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\tabella-misura.cpp /Ibuild'
// Eseguire da una cartella sua, perché il registro dei rallentamenti va accanto all'exe e non deve
// finire in build\z-f-log.txt:
//   mkdir -p build/misura && cp build/tabella-misura.exe build/misura/ && build/misura/tabella-misura.exe [verifica]
// Prima e dopo un cambio, misure e verifica insieme: bash prove/confronto.sh prove/tabella-misura.cpp [ref]
//
// Le misure sono in docs/z-f/ARCHITETTURA.md, "La tabella".

#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>

static const int kN = 100000, kRuns = 20;
static Listing g_l, g_drives;

static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
static uint64_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return g_rng; }

// Nomi come in una cartella vera e grande: parole, numeri (l'ordine naturale lavora), estensioni
// ripetute e qualcuna rara; una voce su venti è una cartella, qualcuna un collegamento
static void fakeListing() {
    static const wchar_t* const words[] = { L"Documento", L"IMG_", L"report-v", L"Fattura ", L"backup_", L"note",
                                            L"progetto ", L"Foto ", L"scan", L"lettera ", L"dati_", L"video " };
    static const wchar_t* const exts[] = { L"txt", L"jpg", L"pdf", L"png", L"docx", L"xlsx", L"mp4", L"zip",
                                           L"cpp", L"h", L"json", L"log", L"dll", L"exe", L"md", L"lnk" };
    SYSTEMTIME now;
    GetLocalTime(&now);
    const uint64_t mid = localMidnight(now), day = 864000000000ull, hour = day / 24;
    auto when = [&](uint64_t days) { return mid - days * day + hour + rnd() % (22 * hour); };
    g_l.path = L"C:\\finta";
    for (int i = 0; i < kN; i++) {
        bool dir = rnd() % 20 == 0;
        wchar_t name[64];
        int len;
        const wchar_t* w = words[rnd() % 12];
        unsigned num = (unsigned)(rnd() % 50000);
        if (dir) len = swprintf(name, 64, L"%ls%u", w, num);
        else if (rnd() % 50 == 0) len = swprintf(name, 64, L"%ls%u.x%u", w, num, (unsigned)(rnd() % 200)); // estensioni rare
        else len = swprintf(name, 64, L"%ls%u.%ls", w, num, exts[rnd() % 16]);
        // Date: metà negli ultimi 60 giorni (Oggi, Ieri, questa settimana…), qualcuna domani, il
        // resto in 15 anni; senza data di creazione una su cento
        uint64_t r = rnd() % 100;
        uint64_t mtime = r < 2 ? mid + day + hour : when(r < 50 ? rnd() % 60 : rnd() % (15 * 365));
        uint64_t ctime = rnd() % 100 == 0 ? 0 : mtime - (rnd() % 30) * day;
        uint64_t size = dir ? 0 : rnd() % (1ull << (rnd() % 34)); // da pochi byte a 16 GB, fasce tutte piene
        uint32_t attr = dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
        if (rnd() % 10 == 0) attr |= FILE_ATTRIBUTE_READONLY;
        if (rnd() % 30 == 0) attr |= FILE_ATTRIBUTE_HIDDEN;
        if (rnd() % 40 == 0) attr &= ~(uint32_t)FILE_ATTRIBUTE_ARCHIVE; // qualcuna senza attributi
        addEntry(&g_l, name, (uint32_t)len, attr, size, mtime, ctime);
    }
    buildKeys(&g_l);
    buildLower(&g_l);
    // Collegamenti: le voci .lnk, metà con una destinazione (la colonna Destinazione)
    for (uint32_t i = 0; i < (uint32_t)g_l.e.size(); i++) {
        const Entry& e = g_l.e[i];
        if (!e.extOff || wcscmp(g_l.lowerName(e) + e.extOff, L"lnk")) continue;
        g_l.lnk.push_back(i);
        LinkTarget t;
        t.known = true;
        if (rnd() % 2) t.path = L"C:\\dest\\" + std::to_wstring(rnd() % 5000);
        g_l.lnkTo.push_back(t);
    }
    // Questo PC: unità e percorsi di rete (tipo di unità in size; DRIVE_NETPLACE oltre 64)
    g_drives.isDrives = true;
    static const UINT kinds[] = { DRIVE_FIXED, DRIVE_REMOVABLE, DRIVE_REMOTE, DRIVE_CDROM, DRIVE_NETPLACE, DRIVE_FIXED };
    for (int i = 0; i < 12; i++) {
        wchar_t name[16];
        int len = swprintf(name, 16, L"%c:\\", L'C' + i);
        addEntry(&g_drives, name, (uint32_t)len, FILE_ATTRIBUTE_DIRECTORY, kinds[i % 6], 0);
    }
    buildKeys(&g_drives);
    buildLower(&g_drives);
}

static volatile float g_sink; // il risultato dei giri che non scrivono niente: il compilatore non li toglie
template <class Fn> static double median(Fn fn) {
    double t[kRuns];
    for (int i = 0; i < kRuns; i++) { double t0 = nowMs(); fn(); t[i] = nowMs() - t0; }
    std::sort(t, t + kRuns);
    return (t[kRuns / 2 - 1] + t[kRuns / 2]) / 2;
}
static void line(const char* what, double ms) { printf("%-32s %8.3f ms   (vista %zu, gruppi %zu)\n", what, ms, A.view.size(), A.groups.size()); }

// Le chiamate che cambiano con la tabella del motore. Il ramo #else è il codice di prima (ColFilter,
// colValues): serve a compilare questo file in un checkout precedente a core/table.h, per avere
// l'exe "di prima" da confrontare (misure e verifica) con lo stesso programma
#if __has_include("../core/table.h")
static void filterSet(int c, uint32_t key, const wchar_t* text) { tableFilterFlip(A.colFilter, c, TableValue{ key, text ? text : L"" }); }
static std::wstring valuesOf(int c, size_t* n = nullptr) {
    std::vector<uint32_t> vis;
    std::vector<TableCount> vals;
    FileRows rows(A.cur, A.colFilter.cols(c) | 1u << c);
    tableFilterInto(rows, A, vis, c);
    tableValues(rows, c, vis, A.colFilter, vals);
    if (n) *n = vals.size();
    std::wstring s = std::to_wstring(vis.size()) + L":";
    for (auto& v : vals) s += colValueLabel(c, v.v) + L"=" + std::to_wstring(v.n) + L";";
    return s;
}
static std::wstring filterText(int c) { return tableFilterText(FileRows(A.cur), A.colFilter, c); }
#else
static void filterSet(int c, uint32_t key, const wchar_t* text) { colFilterFlip(A.colFilter, c, ColValue{ key, text ? text : L"" }); }
static std::wstring valuesOf(int c, size_t* n = nullptr) {
    std::vector<uint32_t> vis;
    std::vector<ColCount> vals;
    filterInto(vis, c);
    colValues(c, A.cur, vis, A.colFilter, vals);
    if (n) *n = vals.size();
    std::wstring s = std::to_wstring(vis.size()) + L":";
    for (auto& v : vals) s += colValueLabel(c, v.v) + L"=" + std::to_wstring(v.n) + L";";
    return s;
}
static std::wstring filterText(int c) { return colFilterText(A.colFilter, c); }
#endif

// Le parti dell'intestazione che [z]f non chiama più da quando le disegna il motore (prompt 079): qui
// sulle funzioni del motore, nel checkout di prima (senza core/table-cols.cpp) quelle di [z]f
#if __has_include("../core/table-cols.cpp")
static float colBorderX(int b) { return tableColBorderX(kCols, A, b, A.padX); }
static TableHeadParts colHeadParts(int c, const std::wstring& t, bool glyph) { return tableHeadParts(kCols, A, c, t, glyph, A.padX); }
static bool colGlyphShown(int c) { return A.zoom == ZOOM_DETAILS && tableGlyphShown(kCols, A, A, A, c, colFltMenu()); }
#endif

// --- verifica: un'impronta per ogni risultato -----------------------------------------------------
static uint64_t fnv(const void* p, size_t n, uint64_t h = 1469598103934665603ull) {
    const unsigned char* b = (const unsigned char*)p;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ull; }
    return h;
}
static uint64_t fnvV(const std::vector<uint32_t>& v) { return fnv(v.data(), v.size() * sizeof(uint32_t)); }
static uint64_t fnvS(const std::wstring& s) { return fnv(s.data(), s.size() * sizeof(wchar_t)); }
static void out(const char* what, size_t n, uint64_t h) { printf("%-44s %7zu  %016llx\n", what, n, (unsigned long long)h); }
static std::wstring groupsText() {
    std::wstring s;
    for (const Group& g : A.groups)
        s += colValueLabel(A.groupCol, g.v) + L"/" + std::to_wstring(g.first) + L"/" + std::to_wstring(g.n) + L"/" +
             std::to_wstring(g.total) + (g.closed ? L"x;" : L";");
    return s;
}
static void viewOut(const char* what) { out(what, A.view.size(), fnvV(A.view)); }

// --- colonne (prompt 079): geometria, bordi, titoli, larghezze, adattamento, menu ----------------
// Il testo si misura senza GPU: le larghezze dei caratteri (Glyph::adv) si mettono nella cache dei
// glifi una volta, da GDI, così textWidth non rasterizza (glyphRaster carica l'atlante sulla GPU)
static void textReady() {
    F.dc = CreateCompatibleDC(nullptr);
    F.font = CreateFontW(-(int)lroundf(F.px * UI.scale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    SelectObject(F.dc, F.font);
    fontMetrics(F.lineH, F.ascent, F.xh);
    for (uint32_t cp = 0x20; cp < 0x3000; cp++) {
        if (cp >= 0xD800 && cp < 0xE000) continue;
        wchar_t s = (wchar_t)cp;
        SIZE sz = {};
        GetTextExtentPoint32W(F.dc, &s, 1, &sz);
        Glyph g = {};
        g.adv = (int16_t)sz.cx;
        if (cp < 128) { F.ascii[cp] = g; F.has[cp] = true; }
        else F.map[cp] = g;
    }
}

// La geometria di una lista larga w (dalla x 200), come la fa paneLayout
static void colsLayout(float w, bool noDate) {
    A.rowH = rowHeightNow();
    A.headH = A.rowH;
    A.sbW = px(ui::SCROLL_W);
    A.padX = px(ui::PAD_X);
    A.bodyY = 100;
    A.listX = A.paneX = 200;
    A.listR = 200 + w;
    A.paneW = w;
    A.listTop = A.bodyY + A.headH;
    A.listH = 800;
    layoutItems(noDate, LayoutKeep{ false, A.perLine, 0, 0 });
}
static uint64_t fnvF(const float* v, size_t n, uint64_t h) { return fnv(v, n * sizeof(float), h); }
static uint64_t fnvI(int v, uint64_t h) { return fnv(&v, sizeof v, h); }
static uint64_t fnvW(const std::wstring& s, uint64_t h) { return fnv(s.data(), s.size() * sizeof(wchar_t), h); }
// Tutto quello che la geometria di adesso dice: x e larghezze, fine del nome, inizio e fine del testo
// e bordo di ogni colonna (dicono anche l'ultima colonna e quella dopo una allineata a destra), la
// freccia, bordo e colonna sotto ogni x dell'intestazione
static uint64_t colsGeomHash() {
    uint64_t h = fnvF(A.colX, COL_COUNT, 1469598103934665603ull);
    h = fnvF(A.colWd, COL_COUNT, h);
    h = fnvF(&A.nameEnd, 1, h);
    for (int c = 0; c < COL_COUNT; c++) {
        if (A.colWd[c] <= 0) continue;
        float v[3] = { colStart(c), colEnd(c), colBorderX(c) };
        h = fnvF(v, 3, h);
    }
    for (int s = 0; s < COL_COUNT; s++) { A.sortCol = s; h = fnvI(colArrow(), h); }
    A.sortCol = COL_NAME;
    int y = (int)A.bodyY + 2;
    for (int x = (int)A.listX - 4; x < (int)A.listR + 4; x += 3) {
        h = fnvI(colBorderAt(x, y), h);
        h = fnvI(colAt(x), h);
    }
    return h;
}
static uint64_t menuHash() {
    const PopupMenu& m = A.menu;
    uint64_t h = fnvI(m.kind, 1469598103934665603ull);
    h = fnvI(m.target, h);
    for (const MenuItem& it : m.items) {
        if (it.label) h = fnvW(it.label, h);
        if (it.keys) h = fnvW(it.keys, h);
        h = fnvI(it.id, h);
        h = fnvI((int)it.enabled | it.icon << 1 | (int)it.dim << 8 | (int)it.keep << 9, h);
    }
    for (const TableValue& v : m.vals) { h = fnvI((int)v.key, h); h = fnvW(v.text, h); }
    float g[4] = { m.x, m.y, m.w, m.h };
    return fnvF(g, 4, h);
}

static void colsVerify() {
    char buf[96];
    const float widths[] = { 260, 420, 640, 900, 1300, 1900, 2600 };
    const uint32_t ons[] = { A.colOn, (1u << COL_COUNT) - 2, 0, 1u << COL_DATE, 1u << COL_LINK | 1u << COL_ATTR,
                             1u << COL_SIZE | 1u << COL_TYPE | 1u << COL_CTIME };
    const float scales[] = { 1.0f, 1.75f };
    uint32_t on0 = A.colOn;
    float w0[COL_COUNT];
    memcpy(w0, A.colW, sizeof w0);
    for (float sc : scales)
        for (int li = 0; li < 2; li++)
            for (int nd = 0; nd < 2; nd++) {
                A.scale = sc;
                A.cur = li ? &g_drives : &g_l;
                uint64_t h = 1469598103934665603ull;
                int n = 0;
                for (uint32_t on : ons)
                    for (float w : widths)
                        for (int lw = 0; lw < 2; lw++) { // le larghezze di sempre, poi larghe (cedono)
                            A.colOn = on;
                            for (int c = 1; c < COL_COUNT; c++) A.colW[c] = lw ? w0[c] * 3 : w0[c];
                            colsLayout(w, nd != 0);
                            h ^= colsGeomHash() + (uint64_t)n++ * 0x9E3779B97F4A7C15ull;
                        }
                snprintf(buf, sizeof buf, "colonne: geometria %s%s, scala %.2f", li ? "Questo PC" : "cartella", nd ? ", anteprima" : "", sc);
                out(buf, (size_t)n, h);
            }
    A.scale = 1;
    A.cur = &g_l;
    A.colOn = (1u << COL_COUNT) - 2;
    memcpy(A.colW, w0, sizeof w0);
    colsLayout(1900, false);

    // Titoli con la freccia, parti dell'intestazione con e senza imbuto, imbuto sotto ogni x
    uint64_t h = 1469598103934665603ull;
    for (int d = 0; d < 2; d++) {
        A.sortDesc = d != 0;
        for (int c = 0; c < COL_COUNT; c++)
            for (int a = 0; a < 2; a++) {
                std::wstring t = colTitle(c, a != 0);
                h = fnvW(t, h);
                if (c == COL_NAME) continue;
                for (int g = 0; g < 2; g++) { auto p = colHeadParts(c, t, g != 0); h = fnvF(&p.textX, 3, h); }
            }
    }
    A.sortDesc = false;
    out("colonne: titoli e parti dell'intestazione", COL_COUNT, h);
    h = 1469598103934665603ull;
    for (int fh = -1; fh < COL_COUNT; fh++) {
        A.colFltHead = fh;
        for (int c = 0; c < COL_COUNT; c++) {
            h = fnvI(colGlyphShown(c), h);
            if (colGlyphShown(c)) { Box b = colGlyphBox(c); h = fnvF(&b.x, 4, h); }
        }
        for (int x = (int)A.listX - 4; x < (int)A.listR + 4; x += 2) {
            h = fnvI(colGlyphAt(x, (int)A.bodyY + (int)(A.headH / 2)), h);
            h = fnvI(colFilterHeadAt(x, (int)A.bodyY + 2), h);
        }
    }
    A.colFltHead = -1;
    out("colonne: imbuto e colonna con filtro sotto x", COL_COUNT + 1, h);

    // Larghezze impostate (colSetWidth) e trascinate (colDragStart/Move, Esc), a scala 1 e 1,75
    for (float sc : scales) {
        A.scale = sc;
        colsLayout(1300, false);
        h = 1469598103934665603ull;
        const float ws[] = { 0, 10, 50, 90, 120, 200, 300, 500, 800, 3000 };
        for (int b = 1; b < COL_COUNT; b++)
            for (float w : ws) {
                memcpy(A.colW, w0, sizeof w0);
                colsLayout(1300, false);
                colSetWidth(b, w * sc);
                h = fnvF(A.colW, COL_COUNT, h);
                colsLayout(1300, false);
                h = fnvF(A.colWd, COL_COUNT, h);
            }
        for (int b = 1; b < COL_COUNT; b++) {
            memcpy(A.colW, w0, sizeof w0);
            colsLayout(1300, false);
            if (A.colWd[b] <= 0) continue;
            int x0 = (int)colBorderX(b);
            colDragStart(b, x0, 110);
            for (int d = -400; d <= 400; d += 40) {
                colDragMove(x0 + d, 110);
                h = fnvF(A.colW, COL_COUNT, h);
                colsLayout(1300, false);
                h = fnvF(A.colWd, COL_COUNT, h);
            }
            colDragEnd(false);
            h = fnvF(A.colW, COL_COUNT, h);
        }
        snprintf(buf, sizeof buf, "colonne: larghezze e trascinamento, scala %.2f", sc);
        out(buf, COL_COUNT, h);
    }
    A.scale = 1;
    memcpy(A.colW, w0, sizeof w0);
    colsLayout(1900, false);

    // Adattamento al contenuto (doppio clic sul bordo), per ogni colonna, nei due versi
    h = 1469598103934665603ull;
    for (int d = 0; d < 2; d++)
        for (int b = 1; b < COL_COUNT; b++) {
            A.sortCol = b;
            A.sortDesc = d != 0;
            memcpy(A.colW, w0, sizeof w0);
            colsLayout(1900, false);
            colFit(b);
            h = fnvF(A.colW, COL_COUNT, h);
        }
    A.sortCol = COL_NAME;
    A.sortDesc = false;
    out("colonne: adattamento al contenuto", COL_COUNT, h);
    memcpy(A.colW, w0, sizeof w0);
    colsLayout(1900, false);

    // I menu: delle colonne, dei gruppi, del filtro (con un clic su una voce e su "Tutti")
    menuOpenHeader(400, 120);
    out("menu delle colonne", A.menu.items.size(), menuHash());
    A.groupCol = COL_DATE;
    menuOpenGroup(400, 120);
    out("menu dei gruppi", A.menu.items.size(), menuHash());
    A.groupCol = -1;
    A.colOn = on0;
    menuOpenHeader(400, 120);
    out("menu delle colonne, quelle di sempre", A.menu.items.size(), menuHash());
    A.cur = &g_drives;
    menuOpenHeader(400, 120);
    out("menu delle colonne, Questo PC", A.menu.items.size(), menuHash());
    menuOpenGroup(400, 120);
    out("menu dei gruppi, Questo PC", A.menu.items.size(), menuHash());
    A.cur = &g_l;
    A.colOn = (1u << COL_COUNT) - 2;
    rebuildView(true);
    for (int c = 0; c < COL_COUNT; c++) {
        if (!colFilterable(c)) continue;
        menuOpenFilter(c, 500);
        snprintf(buf, sizeof buf, "menu del filtro %d", c);
        out(buf, A.menu.items.size(), menuHash());
        if (A.menu.items.size() > 2) {
            menuFilterToggle(2);
            out("  clic sulla seconda voce", A.view.size(), menuHash() ^ fnvV(A.view));
            menuFilterToggle(1);
            out("  clic sulla prima", A.view.size(), menuHash() ^ fnvV(A.view));
            menuFilterToggle(0);
            out("  clic su Tutti", A.view.size(), menuHash() ^ fnvV(A.view));
        }
    }
    A.menu.open = false;
    A.colOn = on0;
    A.colFilter.clear();
    rebuildView(true);
}

// --- righe (prompt 080): geometria a linee, gruppi, scorrimento, tastiera, selezione ---------------
// Tutto quello che la geometria di adesso dice: celle, dove comincia ogni gruppo, la linea di ogni
// voce campionata con il suo gruppo e i passi da tastiera (frecce e pagine) da lì, le voci tra due
// posizioni lungo l'asse, voce e intestazione sotto i punti di una griglia con cinque scorrimenti, lo
// scorrimento che porta in vista il cursore da tre scorrimenti
static uint64_t rowsGeomHash() {
    float g[5] = { A.cellX, A.cellW, A.cellH, tableContentLen(A, lines()), viewLen() };
    uint64_t h = fnvF(g, 5, 1469598103934665603ull);
    h = fnvI(A.perLine, h);
    for (const Group& gr : A.groups) h = fnvF(&gr.at, 1, h);
    int n = (int)A.view.size(), step = std::max(1, n / 997);
    for (int vi = 0; vi < n; vi += step) {
        float a = itemAlong(vi);
        h = fnvF(&a, 1, h);
        h = fnvI(A.groups.empty() ? -1 : groupOf(vi), h);
        for (int d = -1; d <= 1; d += 2) {
            h = fnvI(lineStep(vi, d), h);
            h = fnvI(pageStep(vi, d, viewLen()), h);
        }
    }
    float len = tableContentLen(A, lines());
    for (float a = -50; a < len + 50; a += len / 211 + 1) {
        int f, l;
        itemsInSpan(a, a + viewLen(), f, l);
        h = fnvI(f, h);
        h = fnvI(l, h);
    }
    float ms = maxScroll();
    for (int k = 0; k < 5; k++) {
        A.scrollY = A.scrollTarget = floorf(ms * (float)k / 4);
        for (int y = (int)A.listTop - 3; y < (int)(A.listTop + A.listH) + 3; y += 7)
            for (int x = (int)A.listX - 3; x < (int)A.listR + 3; x += 23) {
                h = fnvI(itemAt(x, y), h);
                h = fnvI(groupHeadAt(x, y), h);
            }
        h = fnvI(firstVisibleItem(), h);
    }
    for (int vi = 0; vi < n + step * 7; vi += step * 7) {
        int v = std::min(vi, n - 1);
        for (int k = 0; k < 3; k++) {
            A.scrollY = A.scrollTarget = floorf(ms * (float)k / 2);
            A.sel = v;
            h = fnvI((cursorInView(A.scrollY, true) ? 1 : 0) | (cursorInView(A.scrollY, false) ? 2 : 0), h);
            ensureVisible();
            h = fnvF(&A.scrollY, 1, h);
        }
        scrollToItem(v);
        h = fnvF(&A.scrollY, 1, h);
        A.scrollTarget = A.scrollY = A.scrollY + 1e6f;
        clampScroll();
        h = fnvF(&A.scrollY, 1, h);
    }
    A.sel = 0;
    A.scrollY = A.scrollTarget = 0;
    return h;
}
// La selezione con il cursore: un clic, Maiusc, Ctrl+Maiusc, Ctrl, poi il filtro che ne nasconde una
// parte. L'impronta di selFlags, del conteggio con i byte, del cursore e dell'ancora
static uint64_t selHash() {
    selReset();
    A.sel = 5;
    selOnly(5);
    uint64_t h = 1469598103934665603ull, bytes = 0;
    const struct { int vi; bool shift, ctrl; } steps[] = { { 40, true, false }, { 10, true, false }, { 300, false, true },
                                                         { 320, true, true }, { 2000, false, false }, { 1500, true, false },
                                                         { 99999, true, true }, { 7, false, false } };
    for (auto& s : steps) {
        moveCursorTo(s.vi, s.shift, s.ctrl);
        h = fnv(A.selFlags.data(), A.selFlags.size(), h);
        h = fnvI(selCount(&bytes), h);
        h = fnv(&bytes, sizeof bytes, h);
        h = fnvI(A.sel, h);
        h = fnvI(A.anchor, h);
        if (s.vi == 2000) { selRange(1990, 2100); selClear(); selRange(2100, 1990); h = fnv(A.selFlags.data(), A.selFlags.size(), h); }
    }
    moveCursorTo(60, true, false);
    A.filter = L"1";
    rebuildView(true);
    h = fnv(A.selFlags.data(), A.selFlags.size(), h);
    h = fnvI(selCount(nullptr), h);
    h = fnvI(A.sel, h);
    h = fnvI(viewIndexOf(A.anchor), h);
    h = fnvI(isSel(A.view[A.sel]), h);
    A.filter.clear();
    rebuildView(true);
    h = fnvI(selCount(nullptr), h);
    return h;
}
static void rowsVerify() {
    char buf[96];
    A.colOn = (1u << COL_COUNT) - 2;
    static const struct { const char* name; int zoom; } zooms[] = {
        { "Dettagli", ZOOM_DETAILS }, { "Elenco", ZOOM_LIST }, { "Icone piccole", ZOOM_ICONS }, { "Icone grandi", ZOOM_LARGE } };
    static const struct { const char* name; int col, sort; bool desc, close; } groups[] = {
        { "senza gruppi", -1, COL_NAME, false, false }, { "gruppi Tipo, due chiusi", COL_TYPE, COL_NAME, false, true },
        { "gruppi Data desc", COL_DATE, COL_DATE, true, false }, { "gruppi Dimensione, filtro \"12\"", COL_SIZE, COL_SIZE, false, false } };
    for (auto& gr : groups) {
        A.groupCol = gr.col;
        A.sortCol = gr.sort;
        A.sortDesc = gr.desc;
        A.groupClosed.clear();
        A.filter = gr.col == COL_SIZE ? L"12" : L"";
        resort();
        if (gr.close && A.groups.size() > 3) {
            A.groupClosed.push_back(A.groups[1].v);
            A.groupClosed.push_back(A.groups[3].v);
            applyFilter();
        }
        for (auto& z : zooms) {
            A.zoom = z.zoom;
            uint64_t h = 1469598103934665603ull;
            for (float w : { 700.0f, 1900.0f }) {
                colsLayout(w, false);
                h ^= rowsGeomHash() + (uint64_t)w;
            }
            snprintf(buf, sizeof buf, "righe: %s, %s", z.name, gr.name);
            out(buf, A.view.size(), h);
        }
        A.zoom = ZOOM_DETAILS;
        colsLayout(1900, false);
        if (!gr.close) {
            snprintf(buf, sizeof buf, "selezione: %s", gr.name);
            out(buf, A.view.size(), selHash());
        }
    }
    A.groupCol = -1;
    A.groupClosed.clear();
    A.filter.clear();
    A.sortCol = COL_NAME;
    A.sortDesc = false;
    A.zoom = ZOOM_DETAILS;
    resort();
    selReset();
    A.sel = 0;
}

static void verify() {
    char buf[96];
    resort();
    colsVerify();
    rowsVerify();
    static const char* const names[] = { "Nome", "Data", "Dimensione", "Destinazione", "Tipo", "Creazione", "Attributi" };
    for (int c = 0; c < COL_COUNT; c++)
        for (int d = 0; d < 2; d++) {
            A.sortCol = c;
            A.sortDesc = d != 0;
            resort();
            snprintf(buf, sizeof buf, "ordine %s%s", names[c], d ? " desc" : "");
            out(buf, A.order.size(), fnvV(A.order));
        }
    A.sortCol = COL_NAME;
    A.sortDesc = false;
    resort();

    static const wchar_t* const needles[] = { L"12", L"IMG", L"zz", L".JPG" };
    for (const wchar_t* n : needles) {
        A.filter = n;
        rebuildView(true);
        snprintf(buf, sizeof buf, "filtro per nome \"%ls\"", n);
        viewOut(buf);
    }
    A.filter.clear();

    struct Pick { int c; uint32_t key; const wchar_t* text; }; // non F: è lo stato dei font (ZF_WIN)
    struct Case { const char* name; Pick f[3]; int n; const wchar_t* needle; };
    static const Case cases[] = {
        { "Tipo jpg + cartelle", { { COL_TYPE, TK_EXT, L"jpg" }, { COL_TYPE, TK_DIR, nullptr } }, 2, nullptr },
        { "Tipo rara x17 + che non c'è", { { COL_TYPE, TK_EXT, L"x17" }, { COL_TYPE, TK_EXT, L"nonc'e" } }, 2, nullptr },
        { "Data settimana + anno", { { COL_DATE, DK_WEEK, nullptr }, { COL_DATE, DK_YEAR, nullptr } }, 2, nullptr },
        { "Data 2015 + domani", { { COL_DATE, 2015, nullptr }, { COL_DATE, DK_FUTURE, nullptr } }, 2, nullptr },
        { "Creazione oggi + senza data", { { COL_CTIME, DK_TODAY, nullptr }, { COL_CTIME, DK_NONE, nullptr } }, 2, nullptr },
        { "Dimensione 16K + oltre 4G", { { COL_SIZE, SK_16K, nullptr }, { COL_SIZE, SK_MORE, nullptr } }, 2, nullptr },
        { "Attributi R + nessuno", { { COL_ATTR, 1u, nullptr }, { COL_ATTR, AK_NONE, nullptr } }, 2, nullptr },
        { "Tipo jpg, Data anno, Attr. H, nome 1", { { COL_TYPE, TK_EXT, L"jpg" }, { COL_DATE, DK_YEAR, nullptr }, { COL_ATTR, 2u, nullptr } }, 3, L"1" },
    };
    for (const Case& k : cases) {
        A.colFilter.clear();
        for (int i = 0; i < k.n; i++) filterSet(k.f[i].c, k.f[i].key, k.f[i].text);
        A.filter = k.needle ? k.needle : L"";
        rebuildView(true);
        snprintf(buf, sizeof buf, "filtro %s", k.name);
        viewOut(buf);
        for (int c = 0; c < COL_COUNT; c++) {
            if (!colFilterable(c)) continue;
            std::wstring v = valuesOf(c);
            snprintf(buf, sizeof buf, "  valori %s", names[c]);
            out(buf, v.size(), fnvS(v));
            if (A.colFilter.on(c)) { std::wstring t = filterText(c); snprintf(buf, sizeof buf, "  testo del filtro %s", names[c]); out(buf, t.size(), fnvS(t)); }
        }
    }
    A.colFilter.clear();
    A.filter.clear();
    rebuildView(true);

    static const int gcols[] = { COL_TYPE, COL_DATE, COL_CTIME, COL_SIZE, COL_ATTR };
    for (int c : gcols)
        for (int s = 0; s < 3; s++) {
            A.groupCol = c;
            A.sortCol = s == 0 ? COL_NAME : c;
            A.sortDesc = s == 2;
            A.groupClosed.clear();
            resort();
            std::wstring g = groupsText();
            snprintf(buf, sizeof buf, "gruppi %s, ordine %s%s", names[c], names[A.sortCol], A.sortDesc ? " desc" : "");
            out(buf, A.groups.size(), fnvS(g) ^ fnvV(A.view));
            if (A.groups.size() > 3) {
                A.groupClosed.push_back(A.groups[1].v);
                A.groupClosed.push_back(A.groups[3].v);
                applyFilter();
                g = groupsText();
                snprintf(buf, sizeof buf, "  chiusi il 2 e il 4");
                out(buf, A.view.size(), fnvS(g) ^ fnvV(A.view));
            }
        }
    A.groupCol = -1;
    A.groupClosed.clear();

    // Questo PC: ordine, valori e gruppi per tipo di unità
    A.cur = &g_drives; // come onListing: vista, ordine e cursore della cartella di prima non valgono più
    A.selFlags.assign(g_drives.e.size(), 0);
    A.order.clear();
    A.view.clear();
    A.sel = 0;
    A.anchor = -1;
    A.colFilter.clear();
    for (int d = 0; d < 2; d++) {
        A.sortCol = COL_TYPE;
        A.sortDesc = d != 0;
        A.groupCol = COL_TYPE;
        resort();
        std::wstring g = groupsText(), v = valuesOf(COL_TYPE);
        out(d ? "Questo PC, Tipo desc" : "Questo PC, Tipo", A.groups.size(), fnvS(g) ^ fnvS(v) ^ fnvV(A.view));
    }
    filterSet(COL_TYPE, TK_DRIVE + DRIVE_NETPLACE, nullptr);
    A.groupCol = -1;
    rebuildView(true);
    viewOut("Questo PC, filtro percorsi di rete");
    A.colFilter.clear();
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); // un crash non perde le righe già scritte
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    double t0 = nowMs();
    // colFit salva le impostazioni (settingsSave): mai nella cartella dei dati vera. Una cartella che
    // non c'è, accanto all'exe: il salvataggio non trova dove scrivere e non scrive niente
    wchar_t exe[MAX_PATH];
    DWORD en = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    while (en && exe[en - 1] != L'\\') en--;
    SetEnvironmentVariableW(L"APPDATA", (std::wstring(exe, en) + L"non-c-e").c_str());
    fakeListing();
    winStateNew();
    textReady();
    G.w = 2560;
    G.h = 1400;
    A.zoom = ZOOM_DETAILS;
    A.cur = &g_l;
    A.selFlags.assign(g_l.e.size(), 0);
    // L'uscita senza distruttori: i Listing statici e lo stato della finestra, distrutti dal runtime
    // in un ordine che [z]f non prevede (lo stato è del thread della finestra), fermano il programma
    if (argc > 1 && !strcmp(argv[1], "verifica")) { verify(); ExitProcess(0); }
    printf("Listing finto: %d voci in %.1f ms\n", kN, nowMs() - t0);

    static const struct { const char* name; int col; } sorts[] = {
        { "resort Nome", COL_NAME }, { "resort Data", COL_DATE }, { "resort Dimensione", COL_SIZE }, { "resort Tipo", COL_TYPE } };
    for (auto& s : sorts) {
        A.sortCol = s.col;
        A.sortDesc = false;
        line(s.name, median([] { resort(); }));
    }
    A.sortCol = COL_NAME;
    resort();

    A.filter = L"12";
    line("filtro per nome \"12\"", median([] { rebuildView(true); }));
    A.filter.clear();

    filterSet(COL_TYPE, TK_EXT, L"jpg");
    filterSet(COL_TYPE, TK_DIR, nullptr);
    line("filtro Tipo (jpg, cartelle)", median([] { rebuildView(true); }));
    A.colFilter.clear();
    filterSet(COL_DATE, DK_YEAR, nullptr);
    filterSet(COL_DATE, DK_WEEK, nullptr);
    line("filtro Data (settimana, anno)", median([] { rebuildView(true); }));
    A.colFilter.clear();
    rebuildView(true);

    size_t n = 0;
    line("valori Tipo", median([&] { valuesOf(COL_TYPE, &n); }));
    printf("%-32s %zu valori\n", "", n);
    line("valori Data", median([&] { valuesOf(COL_DATE, &n); }));
    printf("%-32s %zu valori\n", "", n);

    static const struct { const char* name; int col; } groups[] = {
        { "gruppi Tipo", COL_TYPE }, { "gruppi Data", COL_DATE }, { "gruppi Dimensione", COL_SIZE } };
    for (auto& g : groups) {
        A.groupCol = g.col;
        line(g.name, median([] { applyFilter(); }));
    }
    A.groupCol = -1;
    applyFilter();

    // Colonne (prompt 079): la geometria, l'adattamento al contenuto, il menu del filtro
    A.colOn = (1u << COL_COUNT) - 2;
    line("colonne: geometria (x1000)", median([] { for (int i = 0; i < 1000; i++) colsLayout(1300.0f + (float)(i % 7), false); }));
    static const struct { const char* name; int col; } fits[] = {
        { "adatta Data", COL_DATE }, { "adatta Dimensione", COL_SIZE }, { "adatta Tipo", COL_TYPE },
        { "adatta Attributi", COL_ATTR }, { "adatta Destinazione", COL_LINK } };
    float w0[COL_COUNT];
    memcpy(w0, A.colW, sizeof w0);
    for (auto& f : fits) {
        colsLayout(1900, false);
        line(f.name, median([&] { memcpy(A.colW, w0, sizeof w0); colFit(f.col); }));
    }
    memcpy(A.colW, w0, sizeof w0);
    colsLayout(1900, false);
    line("menu del filtro Tipo", median([] { menuOpenFilter(COL_TYPE, 500); }));
    line("menu del filtro Data", median([] { menuOpenFilter(COL_DATE, 500); }));

    // Righe (prompt 080): Giù e PagGiù da cima a fondo, il cursore portato in vista, le voci di un frame
    static const struct { const char* name; int col, zoom; } walks[] = {
        { "Dettagli", -1, ZOOM_DETAILS }, { "Dettagli, gruppi Tipo", COL_TYPE, ZOOM_DETAILS }, { "Elenco, gruppi Tipo", COL_TYPE, ZOOM_LIST } };
    char buf[96];
    for (auto& w : walks) {
        A.groupCol = w.col;
        A.zoom = w.zoom;
        applyFilter();
        colsLayout(1900, false);
        snprintf(buf, sizeof buf, "righe: Giù fino in fondo, %s", w.name);
        line(buf, median([] { int n = 0; for (int v = 0; v >= 0; v = lineStep(v, 1)) n++; g_sink += (float)n; }));
        snprintf(buf, sizeof buf, "righe: PagGiù fino in fondo, %s", w.name);
        line(buf, median([] { int n = 0, last = (int)A.view.size() - 1; for (int v = 0; v < last; v = pageStep(v, 1, viewLen())) n++; g_sink += (float)n; }));
        snprintf(buf, sizeof buf, "righe: ensureVisible x1000, %s", w.name);
        line(buf, median([] { for (int i = 0; i < 1000; i++) { A.sel = (i * 97) % (int)A.view.size(); A.scrollTarget = A.scrollY = 0; ensureVisible(); } }));
        snprintf(buf, sizeof buf, "righe: voci di un frame x1000, %s", w.name);
        line(buf, median([] {
            float s = 0, m = maxScroll();
            for (int i = 0; i < 1000; i++) {
                int f, l;
                s = m * (float)((i * 37) % 1000) / 1000;
                itemsInSpan(s, s + viewLen(), f, l);
                for (int v = f; v < l; v++) g_sink += itemAlong(v);
            }
        }));
    }
    A.groupCol = -1;
    A.zoom = ZOOM_DETAILS;
    applyFilter();
    ExitProcess(0);
}
