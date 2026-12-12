// Il programma minimo del motore (prompt 081): include solo i file di core/, definisce i richiami
// (core/app-richiami.h) vuoti o minimi e apre una finestra con una tabella, un pannello, un menu, un
// tooltip, un avviso e un'icona della shell. È la prova che il motore sta in piedi da solo: se un
// file di core/ usa qualcosa di [z]f, qui non compila.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\motore-minimo.cpp /Ibuild /link /SUBSYSTEM:WINDOWS'
// (/Ibuild: gli shader precompilati da build.bat z-f; senza, si compilano all'avvio)
// Con zig, le opzioni di build_zig.bat più -Wno-unused-function: il programma non usa tutte le
// funzioni static del motore (workDrain, fontLineH…), e zig avvisa per ognuna; MSVC no.
// Uso: build\motore-minimo.exe [--prova-avvio] [--chiaro]   (--chiaro: il tema chiaro, anche con Windows scuro)
//   - a sinistra la tabella (core/table*): 300 righe lette "su un thread", che il primo frame
//     aspetta (firstWait); clic sul titolo ordina, il bordo della colonna Numero si trascina (Esc
//     torna a prima; il doppio clic qui non adatta la colonna: niente tableColFit), la barra di
//     scorrimento si prende o salta dove si clicca (Esc torna a prima),
//     digitare filtra, la × o Esc vuotano il filtro; il mouse fermo su titolo e filtro: i tooltip
//   - a destra il pannello; il mouse fermo sopra: il tooltip
//   - clic sul pannello, tasto destro o Ctrl+M (dalla tabella delle scorciatoie): il menu
//   - le voci del menu: un avviso informativo, un avviso d'errore, uno d'errore con lo scudo prima del
//     testo (drawNotice con IC_SHIELD), copiare il nome della riga, eliminare la
//     riga (la conferma sul posto: "Elimina?" in C_ERR; Canc o clic sulla domanda la conferma; Esc,
//     un altro tasto, il mouse che esce dalla riga o dalla finestra, un clic su altro la annullano; la
//     riga poi non sparisce),
//     chiudere la finestra
//   - il pannello ha l'icona grande della shell (iconBigForKey) e un percorso a capo anche dopo un "\"
//     (textLineEnd con i caratteri di rottura); Ctrl+C copia il nome della riga e l'avviso dell'esito
//     è quello del motore (clipSetNotice)
//   - in fondo al pannello l'interruttore (drawSwitch), che un lavoro periodico del motore
//     (workEveryStart) accende e spegne ogni TICK_MS: il pallino scorre
//   - sotto, due grafici degli ultimi secondi (core/graph.cpp), con un campione finto al secondo da un
//     altro lavoro periodico: una serie su scala fissa al 100% (parte con 40 campioni su 60: cresce da
//     destra), due serie su scala sul massimo arrotondato; il mouse sopra: la linea verticale e,
//     fermo, il tooltip (graphTip)
//   - a sinistra la barra laterale (core/sidebar.cpp): tre sezioni con titolo e freccia (clic: si
//     chiudono e si aprono), voci con icona e hover in dissolvenza, la corrente col fondo e la
//     pillola (clic su una voce: diventa lei la corrente), le unità con lo spazio libero a destra e la
//     barra d'uso (una oltre il 90% in C_ERR, una con la pillola attenuata: contiene la corrente),
//     nomi lunghi accorciati che tengono " (D:)", una sezione vuota con la sua nota; il bordo si
//     trascina (Esc torna a prima, doppio clic: la larghezza predefinita), la rotellina la scorre se
//     non ci sta, Ctrl+B la nasconde e la riapre
//   - F12: il pannello delle statistiche del motore (i peggiori ripartono da zero)
//   - --prova-avvio: dopo il primo frame 60 frame di seguito, la mediana e il 90% nel registro, poi chiude
// Non scrive impostazioni: niente nella cartella dei dati (%APPDATA%\z-motore-minimo).

// --- chi è l'app (come l'id.h di un'app) -----------------------------------------------------------
#define ZF_VERSION L"0.0.0"
#define ZF_NAME L"[z] motore minimo"
#define ZF_FILE L"z-motore-minimo"
#define ZF_REPO L"Zyruel/-z-"
#define ZF_TAG L"z-motore-minimo-v"
#define ZF_TAG_OLD L"z-motore-minimo-v"
#define ZF_TAG_RELEASE ZF_TAG
#define ZF_ID L"z-motore-minimo"
#define ZF_LOG_NAME L"z-motore-minimo-log.txt"
#define ZF_ICON 1 // nessuna risorsa: Windows lascia la sua icona generica

#include "../core/base.h"
#define WM_APP_ROWS (WM_APP + 1) // le righe della tabella "lette" su un thread: lParam RowsLoad*
#define WM_APP_TICK (WM_APP + 2) // un giro del lavoro periodico (WorkEvery): l'interruttore cambia, nessun dato
#define WM_APP_SAMPLE (WM_APP + 3) // un campione dei grafici: nessun dato, i valori finti li fa la finestra
struct WinLiveExtra {};
#include "../core/work.h"
#include "../core/theme.h"
#include "../core/gfx.cpp"
#include "../core/text.cpp"
#include "../core/table.h"
struct MenuExtra {};
#include "../core/ui.h"
#include "../core/anim.h"
#include "../core/app-richiami.h"
#include "../core/icons.cpp"
#include "../core/shortcuts.cpp"
#include "../core/draw.cpp"
#include "../core/graph.cpp"
#include "../core/menu.cpp"
#include "../core/table-cols.cpp"
#include "../core/table-rows.cpp"
#include "../core/sidebar.cpp"
#include "../core/notice.h"
#include "../core/stats.cpp"
#include "../core/chrome.cpp"
struct WinStartExtra {};
#include "../core/windows.cpp"
#include "../core/settings.cpp"
#include "../core/update.cpp"
#include "../core/hybrid.cpp"
#include "../core/loop.cpp"
#include "../core/avvio.cpp"
struct TooltipExtra {};
#include "../core/tooltip.cpp"
#include "../core/stato.cpp"

// --- la tabella: Nome e Numero ---------------------------------------------------------------------
enum { COL_NAME, COL_NUM, COL_COUNT };
static const TableColDef kColDefs[] = {
    { L"Nome", L"Ordina per nome", nullptr, nullptr, false, false, 0, true },
    { L"Numero", L"Ordina per numero", nullptr, "numero", true, true, 80, true },
};
static const int kColOrder[] = { COL_NUM };
static const TableCols kCols = { kColDefs, COL_COUNT, kColOrder, kColOrder };
constexpr uint32_t ROWS = 300;

// Le righe per le funzioni table* del motore: il nome "Riga N", il numero un valore sparso
struct MiniRows {
    static int num(uint32_t r) { return (int)(r * 37 % 1000); }
    static int name(uint32_t r, wchar_t* b) { return _snwprintf(b, 15, L"Riga %03u", r + 1); }
    uint32_t count() const { return ROWS; }
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        if (col == COL_NUM && num(a) != num(b)) return desc ? num(a) > num(b) : num(a) < num(b);
        return desc && col == COL_NAME ? a > b : a < b;
    }
    bool textHas(uint32_t row, const wchar_t* lower) const {
        wchar_t b[16];
        name(row, b);
        b[0] = L'r'; // "riga 001": il filtro è minuscolo
        return wcsstr(b, lower) != nullptr;
    }
    TableBucket bucket(int, uint32_t row) const { return TableBucket{ (uint32_t)(num(row) / 100), nullptr }; }
    std::wstring label(int, const TableValue& v) const { return L"da " + std::to_wstring(v.key * 100); }
    bool valueBefore(int, const TableValue& a, const TableValue& b) const { return a.key < b.key; }
    bool valueDesc(int) const { return false; }
    bool flags(int) const { return false; }
    bool groupable(int) const { return false; }
};

// Il bordo della colonna Numero, per il trascinamento del motore
static void layout();
static float sideContentH(); // la barra laterale: l'altezza del contenuto (sideWalk)
struct MiniEdges;

// --- lo stato della finestra ----------------------------------------------------------------------
enum { CMD_MENU = 1, CMD_INFO, CMD_ERROR, CMD_SHIELD, CMD_CLOSE, CMD_FILTER_CLEAR, CMD_COPY, CMD_DELETE, CMD_SIDEBAR }; // i comandi: voci del menu e tasti
enum { EDGE_SIDE = COL_COUNT };                       // il bordo della barra laterale, dopo quelli delle colonne (MiniEdges)
const int SIDE_SECS = 3;                              // le sezioni della barra laterale (kSideSecs)
static const wchar_t kAskText[] = L"Elimina?"; // la domanda della conferma sul posto
static const wchar_t kLongPath[] = L"C:\\Users\\utente\\Documenti\\Progetti\\una cartella con spazi\\e una sottocartella\\prova.txt";
enum { TIMER_NOTICE = 1, TIMER_PROBE };               // l'avviso scade: si ridisegna; --prova-avvio: sveglia il ciclo
enum { TIP_PANEL = 1, TIP_GRAPH };                     // il tooltip del pannello e quello dei grafici (index: age; owner: il grafico)
const int GRAPHS = 2, GRAPH_N = 60;                    // i grafici del pannello, campioni a vista
const DWORD SAMPLE_MS = 1000;                          // un campione al secondo, come in [z]t
static const wchar_t* const kGraphName[GRAPHS] = { L"Processore", L"Disco" };
static const wchar_t* const kGraphSeries[GRAPHS][2] = { { L"Uso", nullptr }, { L"Lettura", L"Scrittura" } };

struct Mini : UiState, TableState, TableLines, TableWin, TableLayout, TableFilterBar {
    Notice note;
    float px0 = 0, py0 = 0, pw = 0, ph = 0; // il pannello, all'ultimo frame
    double panelAt = 0;                      // per la dissolvenza d'ingresso
    float headY = 0, nameEnd = 0, footY = 0; // la tabella: intestazione, fine del nome, barra in fondo
    float nameRoom = 0;                      // lo spazio delle colonne dopo il nome (tableColsPlace, tableColMax)
    bool loaded = false;                     // le righe sono arrivate (WM_APP_ROWS)
    int mx = -1, my = -1;                    // il mouse nella finestra (-1: fuori), per l'hover che segue le righe
    bool menuClosedByClick = false;          // il clic ha chiuso il menu: il secondo di un doppio clic non fa altro
    bool sideOpen[SIDE_SECS] = { true, true, true }; // le sezioni della barra laterale aperte
    int sideCur = 0;                         // la voce corrente della barra laterale
    bool switchOn = false;                   // l'interruttore del pannello, che il lavoro periodico cambia
    float switchAnim = -1;                   // drawSwitch: sotto zero, al primo frame niente animazione
    std::shared_ptr<WorkEvery> ticker;       // il lavoro periodico (core/work.h): un giro ogni TICK_MS
    GraphHist graph[GRAPHS];                 // i grafici: Processore (una serie, 100%), Disco (due serie, sul massimo)
    Box graphBox[GRAPHS] = {};               // dove sono, all'ultimo frame
    int graphHover[GRAPHS] = { -1, -1 };     // il campione sotto il mouse (graphAgeAt)
    uint32_t seed = 12345;                   // i valori finti
    std::shared_ptr<WorkEvery> sampler;      // un campione ogni SAMPLE_MS
};
static thread_local Mini* t_mini = nullptr;
#define M ZF_WIN(t_mini, "M")

// La colonna Numero e il bordo della barra laterale, che sta a destra di ciò che comanda
struct MiniEdges {
    float& chosen(int b) { return b == EDGE_SIDE ? sidebarChosen() : M.colW[b]; }
    float shown(int b) { return b == EDGE_SIDE ? sidebarShown() : M.colWd[b]; }
    bool vertical(int) { return false; }
    bool before(int b) { return b == EDGE_SIDE; }
    void set(int b, float w) {
        if (b == EDGE_SIDE) sidebarWidthSet(w);
        else tableColSetWidth(M, b, w, tableColMax(kCols, M, b, M.nameRoom));
        layout();
    }
    void aside(int) {}
    void back(int) { layout(); }
    bool moved(int) { return false; }
};

static Shortcut kKeys[] = {
    { { K(CMD_MENU, KC, 'M') }, L"Apre il menu" },
    { { K(CMD_COPY, KC, 'C') }, L"Copia il nome della riga" },
    { { K(CMD_DELETE, 0, VK_DELETE) }, L"Elimina la riga, con la conferma sul posto" },
    { { K(CMD_SIDEBAR, KC, 'B') }, L"Nasconde o mostra la barra laterale" },
    { { { L"Digitare", 0 } }, L"Filtra le righe" },
    { { { L"Esc", CMD_FILTER_CLEAR } }, L"Svuota il filtro" }, // a mano (dipende dal contesto), con l'id per shortcutsOf
    { { { L"F12", 0 } }, L"Mostra statistiche e tempi" },
};
static const ShortcutGroup kGroups[] = { { L"Prova", kKeys, (int)(sizeof(kKeys) / sizeof(kKeys[0])) } };
#undef K // la macro serve solo alla tabella: un K( scritto altrove non si espande in silenzio

// A sinistra la barra laterale fino in fondo; a destra di lei la tabella nella metà sinistra, il
// pannello nella destra
static void layout() {
    UI.rowH = rowHeightNow();
    UI.statusH = UI.rowH;
    UI.sbW = px(ui::SCROLL_W);
    UI.padX = px(ui::PAD_X);
    UI.tabH = floorf(UI.rowH * ui::TAB_BAR);
    UI.capW = px(ui::CAPTION_W);
    float W = (float)G.w, H = (float)G.h;
    sidebarLayout(UI.tabH, H, 0); // nessuno spazio da tenere oltre la frazione massima
    M.headY = UI.tabH;
    M.listX = UI.sidebar.w;
    M.listR = M.listX + floorf((W - M.listX) * 0.5f);
    M.listTop = M.headY + UI.rowH;
    M.footY = H;
    M.listH = std::max(0.0f, H - UI.statusH - M.listTop);
    M.perLine = 1;
    M.cellX = M.listX;
    M.cellW = M.listR - UI.sbW - M.listX;
    M.cellH = UI.rowH;
    M.iconX = M.listX + UI.padX;
    M.nameX = M.iconX + (float)I.size + px(ui::GAP_M);
    M.colWd[COL_NUM] = px(M.colW[COL_NUM]);
    float right = M.listR - UI.sbW - UI.padX;
    M.nameRoom = right - M.listX - px(ui::COL_MIN) * 2; // il nome tiene almeno due colonne strette
    tableColsPlace(kCols, M, right, M.nameRoom);
    M.nameEnd = M.colX[COL_NUM] - UI.padX;
    tableFilterBarPlace(M, M);
    tableClampScroll(M, M);
    sidebarScrollClamp(sideContentH()); // più alta, la barra può non avere più niente da scorrere
}

// La vista da capo: ordine della colonna scelta, poi il filtro
static void viewRebuild() {
    confirmCancel(); // un filtro o un ordine nuovi: la riga della domanda può non esserci più
    if (!M.loaded) return;
    tableSort(MiniRows(), M.order, M.sortCol, M.sortDesc);
    tableFilterInto(MiniRows(), M, M.view, -1);
    M.sel = std::min(M.sel, std::max(0, (int)M.view.size() - 1));
    tableClampScroll(M, M);
    UI.dirty = true;
}

// La riga del cursore (il suo numero nella sorgente), -1 se non c'è
static int curRow() { return M.sel >= 0 && M.sel < (int)M.view.size() ? (int)M.view[M.sel] : -1; }

// Ctrl+C: il nome della riga negli appunti, su un thread; l'esito torna come WM_APP_CLIPSET
static void rowCopy() {
    int r = curRow();
    if (r < 0) return;
    wchar_t b[16];
    int n = MiniRows::name((uint32_t)r, b);
    clipSetText(new ClipSet{ UI.hwnd, std::wstring(b, (size_t)n), L"Nome copiato", L"Impossibile copiare il nome" });
}

// Il secondo gesto della conferma: la riga r "eliminata" (la prova non la toglie)
static void rowDeleted(int r) {
    wchar_t b[16];
    int n = MiniRows::name((uint32_t)r, b);
    notice(std::wstring(b, (size_t)n) + L" eliminata (la prova la lascia)", true);
}

// Canc, o la voce del menu: la prima volta la domanda, la seconda (o un clic sulla domanda) elimina. La
// riga poi non sparisce: la prova è la domanda
static void rowDelete() {
    int r = curRow();
    if (r < 0) return;
    if (confirmIs(r)) { confirmCancel(); rowDeleted(r); }
    else confirmSet(r);
}

// Le righe "lette" su un thread, come la prima lettura di un'app: il primo frame le aspetta (firstWait)
struct RowsLoad { HWND hwnd; };
ZF_WORK(WM_APP_ROWS, RowsLoad)
static void rowsLoadRun(std::unique_ptr<RowsLoad> L) {
    HWND h = L->hwnd;
    workPost<WM_APP_ROWS>(h, L.release());
}
// Il lavoro periodico del motore (workEveryStart): a ogni giro un messaggio senza dati, e la finestra
// cambia l'interruttore. Il contesto è solo del thread
struct Tick { HWND hwnd; };
const DWORD TICK_MS = 1500;
static void tickRun(Tick& t) { PostMessageW(t.hwnd, WM_APP_TICK, 0, 0); }
// I campioni dei grafici: in un'app il thread legge i valori e consegna solo il campione nuovo;
// qui i valori sono finti e li fa la finestra
static void sampleRun(Tick& t) { PostMessageW(t.hwnd, WM_APP_SAMPLE, 0, 0); }

// Un numero finto tra 0 e 1
static float fakeRand() {
    M.seed = M.seed * 1664525u + 1013904223u;
    return (float)(M.seed >> 8) / 16777216.0f;
}
// I valori come li scriverebbe l'app: "4,2%" e "1,5 MB/s", con la virgola
static std::wstring percentText(float v) {
    wchar_t b[32];
    _snwprintf(b, 31, L"%.1f%%", v);
    for (wchar_t* c = b; *c; c++) if (*c == L'.') *c = L',';
    return b;
}
static std::wstring rateText(float v) {
    const wchar_t* u[] = { L"B/s", L"KB/s", L"MB/s", L"GB/s" };
    int i = 0;
    while (v >= 1024 && i < 3) { v /= 1024; i++; }
    wchar_t b[32];
    _snwprintf(b, 31, i && v != floorf(v) ? L"%.1f %s" : L"%.0f %s", v, u[i]); // una scala tonda senza decimale: "5 MB/s"
    for (wchar_t* c = b; *c; c++) if (*c == L'.') *c = L',';
    return b;
}
static std::wstring graphValueText(int i, float v) { return i == 0 ? percentText(v) : rateText(v); }

static void graphHoverAt(int x, int y); // più sotto, con il mouse
static void tipMouseMove(int x, int y);

// Un campione nuovo per ogni grafico: il processore oscilla con qualche picco, il disco legge a
// raffiche e scrive meno
static void graphSample() {
    float cpu = std::min(100.0f, 4 + fakeRand() * 10 + (fakeRand() < 0.12f ? fakeRand() * 70 : 0));
    float rd = fakeRand() < 0.3f ? fakeRand() * 3e6f : fakeRand() * 2e4f, wr = fakeRand() * fakeRand() * 8e5f;
    graphPush(M.graph[0], cpu);
    graphPush(M.graph[1], rd, wr);
    // Il grafico si è spostato sotto il mouse fermo (DESIGN §6): mentre cresce da destra un campione
    // può arrivare dove prima non c'era niente; il tooltip che si vede ha un altro valore
    // (non durante un gesto o col menu aperto, come WM_MOUSEMOVE)
    if (M.mx >= 0 && !appBusy() && !UI.menu.open) { graphHoverAt(M.mx, M.my); tipMouseMove(M.mx, M.my); }
    if (T.visible && T.kind == TIP_GRAPH) tipShow();
    UI.dirty = true;
}
static void onRows(RowsLoad* raw) {
    std::unique_ptr<RowsLoad> L(raw);
    M.loaded = true;
    tableSelReset(M, ROWS);
    viewRebuild();
}

static TableHead headBox() {
    return TableHead{ M.listX, M.listR - UI.sbW, M.headY, UI.rowH, M.headY + floorf((UI.rowH - F.lineH) * 0.5f), M.nameX, M.nameEnd };
}

// Pannello, intestazione e lista, fuori dalla parte coperta da F12 (a ciò che sta sotto F12 non
// arriva niente, DESIGN §7)
static bool inPanel(int x, int y) {
    return !statsCovers(x, y) && x >= M.px0 && x < M.px0 + M.pw && y >= M.py0 && y < M.py0 + M.ph;
}
static bool inHead(int x, int y) { return !statsCovers(x, y) && y >= M.headY && y < M.listTop && x >= M.listX && x < M.listR - UI.sbW; }
static bool inList(int x, int y) { return !statsCovers(x, y) && y >= M.listTop && y < M.listTop + M.listH && x >= M.listX && x < M.listR; }
static int rowAt(int x, int y) {
    if (!inList(x, y) || x >= tableItemsRight(M)) return -1;
    float ox, oy;
    tableScrollOffset(M, M, ox, oy);
    int i = (int)floorf((y - M.listTop + oy) / UI.rowH);
    return i >= 0 && i < (int)M.view.size() ? i : -1;
}

// --- la barra laterale (core/sidebar.cpp): il contenuto è dell'app ---------------------------------
// Gli indici di hover: le voci da 0, di seguito tra le sezioni; il titolo della sezione s è -2 - s
struct MiniSideItem { const wchar_t* name; const wchar_t* free; float used; bool parent; };
static const MiniSideItem kSideFolders[] = {
    { L"Documenti", nullptr, -1, false },
    { L"Immagini", nullptr, -1, false },
    { L"Una cartella con un nome molto lungo che non ci sta", nullptr, -1, false },
};
static const MiniSideItem kSideDrives[] = {
    { L"Disco locale (C:)", L"112 GB", 0.55f, true }, // contiene la corrente: la pillola attenuata
    { L"Archivio con un nome molto lungo (D:)", L"20,4 GB", 0.95f, false }, // oltre il 90%
    { L"Chiavetta (E:)", L"3,1 GB", 0.2f, false },
};
struct MiniSideSec { const wchar_t* title; const MiniSideItem* items; int n; bool drives; const wchar_t* empty; };
static const MiniSideSec kSideSecs[SIDE_SECS] = {
    { L"Cartelle", kSideFolders, 3, false, nullptr },
    { L"Unità", kSideDrives, 3, true, nullptr },
    { L"Recenti", nullptr, 0, false, L"Nessuna cartella recente" },
};

// La geometria del contenuto, la stessa per il mouse e per l'altezza: l'elemento alla y py (-1
// nessuno) e, in contentH, l'altezza di tutto. Il disegno (drawSide) la segue passo per passo
static int sideWalk(float py, float* contentH) {
    float y = sidebarContentY(), y0 = y, sh = sidebarSectionH(), ih = UI.sidebar.itemH;
    int hit = -1, id = 0;
    for (int s = 0; s < SIDE_SECS; s++) {
        const MiniSideSec& sec = kSideSecs[s];
        if (s > 0) y += px(ui::GAP_L);
        if (py >= y && py < y + sh) hit = -2 - s;
        y += sh;
        int rows = !M.sideOpen[s] ? 0 : std::max(1, sec.n); // una sezione vuota ha la riga della nota
        for (int i = 0; i < rows; i++, y += ih)
            if (sec.n && py >= y && py < y + ih) hit = id + i;
        id += sec.n;
    }
    if (contentH) *contentH = y - y0 + px(ui::GAP_M);
    return hit;
}
static int sideHitAt(int x, int y) {
    return sidebarIn(x, y) && !statsCovers(x, y) && !sidebarEdgeAt(x, y) ? sideWalk((float)y, nullptr) : -1;
}
static float sideContentH() { float h = 0; sideWalk(-1e9f, &h); return h; }
// La voce i (indice di hover) e se è un'unità
static const MiniSideItem* sideItemOf(int i, bool& drive) {
    for (const MiniSideSec& sec : kSideSecs) {
        if (i < sec.n) { drive = sec.drives; return &sec.items[i]; }
        i -= sec.n;
    }
    return nullptr;
}

static void drawSide(double dt) {
    if (UI.sidebar.w <= 0) return;
    SidebarPen p = sidebarDrawBegin(dt, M.colDrag == EDGE_SIDE);
    // Icone della shell chieste su un thread: finché non arrivano, niente
    const IconEntry* folder = iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
    const IconEntry* drive = iconForKey(L"C:\\", L"C:\\", 0, false, false);
    int id = 0;
    for (int s = 0; s < SIDE_SECS; s++) {
        const MiniSideSec& sec = kSideSecs[s];
        if (s > 0) p.y += px(ui::GAP_L);
        sidebarSection(p, sec.title, UI.sidebar.hover == -2 - s, M.sideOpen[s]);
        if (M.sideOpen[s] && !sec.n) sidebarNote(p, sec.empty, px(ui::SIDE_INDENT));
        for (int i = 0; M.sideOpen[s] && i < sec.n; i++) {
            const MiniSideItem& it = sec.items[i];
            SidebarRow r;
            r.id = id + i;
            r.icon = sec.drives ? drive : folder;
            r.indent = px(ui::SIDE_INDENT);
            r.current = r.id == M.sideCur;
            r.parent = it.parent && !r.current;
            if (it.free) { r.rightText = it.free; r.used = it.used; }
            r.keepTail = sec.drives ? 5 : 0; // " (C:)" resta anche quando il nome non ci sta
            sidebarRow(p, r, it.name);
        }
        id += sec.n;
    }
}

// Il mouse in (x, y) sulla barra: l'elemento sotto di lui
static void sideMouse(int x, int y) { sidebarHoverSet(sideHitAt(x, y)); }

// L'hover di tutto ciò che sta sotto il mouse in (x, y): righe, bordi delle colonne, × del filtro,
// barra laterale. Da un movimento, o da un cambio che sposta le cose sotto il mouse fermo (Ctrl+B)
static void mouseHover(int x, int y) {
    int h = rowAt(x, y), b = inHead(x, y) ? tableColBorderAt(kCols, M, x, UI.padX) : -1;
    confirmHover(h >= 0 ? (int)M.view[h] : -1); // uscendo dalla riga la conferma si annulla
    bool fc = tableFilterClearAt(M, x, y);
    sideMouse(x, y);
    if (h != M.hover || b != M.colHover || fc != M.fltClearHover) {
        M.hover = h;
        M.colHover = b;
        M.fltClearHover = fc;
        UI.dirty = true;
    }
}

// Clic sulla barra: titolo (apre o chiude la sezione) o voce (diventa la corrente). true se era sulla barra
static bool sideClick(int x, int y) {
    if (!sidebarIn(x, y) || statsCovers(x, y)) return false;
    int h = sideHitAt(x, y);
    if (h <= -2) {
        M.sideOpen[-2 - h] = !M.sideOpen[-2 - h];
        sidebarScrollClamp(sideContentH());
        sideMouse(x, y); // le voci sotto si sono spostate
    } else if (h >= 0) {
        bool dr = false;
        if (const MiniSideItem* it = sideItemOf(h, dr)) notice(std::wstring(it->name) + L": la voce corrente", true);
        M.sideCur = h;
    }
    UI.dirty = true;
    return true;
}

static void menuOpenAt(float x, float y, bool key) {
    double t0 = nowMs();
    tipHide();
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    menuAdd(L"Mostra avviso informativo", CMD_INFO);
    menuAdd(L"Mostra avviso d'errore", CMD_ERROR);
    menuAdd(L"Mostra avviso con lo scudo", CMD_SHIELD);
    menuSep();
    menuAdd(L"Copia il nome della riga", CMD_COPY, curRow() >= 0); // la scorciatoia accanto viene dalla tabella (shortcutFor)
    menuAdd(L"Elimina la riga", CMD_DELETE, curRow() >= 0);
    menuSep();
    menuAdd(L"Apri menu", CMD_MENU, false); // la scorciatoia accanto viene dalla tabella (shortcutFor)
    menuSep();
    menuAdd(L"Chiudi finestra", CMD_CLOSE);
    menuPlace(x, y, key, t0);
}

// Fine del gesto in corso (bordo della colonna o barra di scorrimento): keep tiene il risultato,
// altrimenti (Esc) torna com'era. Durante il gesto WM_MOUSELEAVE non spegne niente: finito fuori
// dalla finestra, hover e bordo acceso si spengono qui
static bool gestureEnd(bool keep) {
    MiniEdges e;
    bool was = tableDragEnd(M, e, keep);
    if (was) layout();
    was = tableScrollBarEnd(M, M, keep) || was;
    // Solo nell'area client: sulla barra del titolo, sui pulsanti e sui bordi (anche quelli invisibili
    // fuori dalla cornice) arriva WM_NCMOUSEMOVE, nessun WM_MOUSEMOVE spegnerebbe il bordo
    POINT c;
    bool inside = GetCursorPos(&c) && WindowFromPoint(c) == UI.hwnd &&
                  SendMessageW(UI.hwnd, WM_NCHITTEST, 0, MAKELPARAM(c.x, c.y)) == HTCLIENT;
    if (was && !inside) {
        M.mx = M.my = -1;
        M.hover = M.colHover = -1;
        UI.dirty = true;
    }
    return was;
}

// --- i richiami del motore ------------------------------------------------------------------------
static void drawTable(double dt) {
    float rh = UI.rowH, textOff = floorf((rh - F.lineH) * 0.5f);
    float itemsR = tableItemsRight(M);
    float bpX = M.listX + px(ui::GAP_S), bpW = itemsR - M.listX - px(ui::GAP_S) * 2;
    hoverFadeUpdate(M.rowFade, M.hover, dt);
    float ox, oy;
    tableScrollOffset(M, M, ox, oy);
    int first, last;
    tableItemsInSpan(M, M, M.scrollY, M.scrollY + M.listH, first, last);
    wchar_t buf[16];
    for (int i = first; i < last; i++) {
        uint32_t r = M.view[i];
        float y = M.listTop + tableItemAlong(M, M, i) - oy;
        tableItemBgDraw(M, M, i, bpX, y, bpW, rh);
        int n = MiniRows::name(r, buf);
        float nEnd = M.nameEnd; // la conferma sul posto sta a destra del nome, che si accorcia per lasciarle posto
        if (confirmIs((int)r)) nEnd = confirmDraw(M.nameEnd, y + textOff, kAskText);
        drawText(M.nameX, y + textOff, buf, n, C_TEXT, nEnd);
        n = _snwprintf(buf, 15, L"%d", MiniRows::num(r));
        drawTextRight(tableColStart(kCols, M, COL_NUM, UI.padX), tableColEnd(kCols, M, COL_NUM, UI.padX), y + textOff, buf, n,
                      tableIsSel(M, r) ? C_DIM_SEL : C_DIM);
    }
    tableScrollBarDraw(M, M);
    if (M.loaded && M.view.empty()) drawText(M.iconX, M.listTop + floorf(rh * 0.5f), L"Nessun risultato per il filtro", C_DIM);
    // L'intestazione, dopo le righe: le copre quando scorrono
    rect(M.listX, M.headY, M.listR - M.listX, UI.rowH, C_HEADER);
    rect(M.listX, M.headY + UI.rowH - 1, M.listR - M.listX, 1, C_LINE);
    tableHeadDraw(kCols, M, M, M, headBox(), UI.padX, true, -1, dt);
}

static void appDrawWindow(double dt, double) {
    float W = (float)G.w, H = (float)G.h;
    drawTable(dt);
    drawSide(dt); // prima della barra del titolo, che copre le voci scorse in su
    rect(0, 0, W, UI.tabH, C_TABBAR);
    drawText(UI.padX, floorf((UI.tabH - F.lineH) * 0.5f), ZF_NAME, C_DIM);
    chromeFrame(dt);
    drawChromeSys();

    // Il pannello, nella metà destra, con una voce e un'icona della shell (quella dei .txt, chiesta su un thread)
    PanelEnter e = panelEnter(M.panelAt, ui::DUR_MENU);
    float half = W - M.listR;
    M.pw = half - px(ui::GAP_XL) * 2;
    float head = (float)I.bigSize + px(ui::GAP_M) * 2; // l'intestazione: l'icona grande e il titolo
    M.ph = head + UI.rowH * 7 + (UI.rowH * 4 + px(ui::GAP_M)) * GRAPHS + px(ui::GAP_M);
    M.px0 = M.listR + floorf((half - M.pw) * 0.5f);
    M.py0 = floorf((H - M.ph) * 0.5f) + e.dy;
    drawPanel(M.px0, M.py0, M.pw, M.ph, px(ui::R_M), e.k);
    float tx = M.px0 + UI.padX, te = M.px0 + M.pw - UI.padX, hy = M.py0 + px(ui::GAP_M);
    float ty = M.py0 + head + floorf((UI.rowH - F.lineH) * 0.5f); // la prima riga sotto l'intestazione
    // L'icona grande della shell (quella dei .txt, chiesta su un thread); finché non c'è, niente
    if (const IconEntry* ie = iconBigForKey(L".txt", L"file.txt", FILE_ATTRIBUTE_NORMAL, true))
        drawIconBig(tx, hy, *ie, fadeA(C_ICON, e.k));
    drawText(tx + I.bigSize + px(ui::GAP_M), hy + floorf(((float)I.bigSize - F.lineH) * 0.5f), std::wstring(L"Un pannello del motore (drawPanel)"), fadeA(C_TEXT, e.k), te);
    drawText(tx, ty, L"Clic, tasto destro o " + std::wstring(shortcutFor(CMD_MENU)) + L": il menu", fadeA(C_DIM, e.k), te);
    drawText(tx, ty + UI.rowH, std::wstring(L"Mouse fermo qui: il tooltip"), fadeA(C_DIM, e.k), te);
    drawText(tx, ty + UI.rowH * 2, std::wstring(L"F12: le statistiche"), fadeA(C_DIM, e.k), te);
    // Un percorso lungo, a capo dopo uno spazio o un "\" (textLineEnd con i caratteri di rottura)
    int pn = (int)wcslen(kLongPath);
    for (int start = 0, line = 0; start < pn && line < 3; line++) {
        int end = textLineEnd(kLongPath, pn, start, te - tx, L" \\");
        drawText(tx, ty + UI.rowH * (3 + line), kLongPath + start, end - start, fadeA(C_DIM, e.k));
        start = end;
        while (start < pn && kLongPath[start] == L' ') start++; // gli spazi all'inizio della riga dopo
    }
    // L'interruttore del motore, che il lavoro periodico accende e spegne
    float sy = M.py0 + head + UI.rowH * 6;
    drawText(tx, sy + floorf((UI.rowH - F.lineH) * 0.5f), std::wstring(L"Interruttore (drawSwitch, WorkEvery)"), fadeA(C_TEXT, e.k), te - px(ui::SWITCH_W) - px(ui::GAP_M));
    drawSwitch(te - px(ui::SWITCH_W), sy, UI.rowH, M.switchOn, M.switchAnim, dt, e.k);
    // I grafici (core/graph.cpp): sopra il nome e, a destra, il valore attuale, il massimo a vista e
    // per la scala sul massimo la scala (DESIGN §7)
    float gy = sy + UI.rowH + px(ui::GAP_M);
    for (int i = 0; i < GRAPHS; i++) {
        const GraphHist& g = M.graph[i];
        float top = graphTop(g, i == 0 ? 100.0f : 0.0f, 1024, 1024); // il disco in byte al secondo, scritti in KB/s, MB/s
        float ly = gy + floorf((UI.rowH - F.lineH) * 0.5f);
        drawText(tx, ly, std::wstring(kGraphName[i]), fadeA(C_DIM, e.k), te);
        std::wstring v = g.count ? graphValueText(i, graphAt(g, 0, 0)) + L" \x00B7 max " + graphValueText(i, graphMax(g)) : std::wstring();
        float vr = te; // la scala sul massimo, in C_DIM, dopo il valore
        if (i == 1) {
            std::wstring sc = L" \x00B7 su " + rateText(top);
            drawTextRight(tx, te, ly, sc.c_str(), (int)sc.size(), fadeA(C_DIM, e.k));
            vr = te - (float)textWidth(sc.c_str(), (int)sc.size());
        }
        drawTextRight(tx, vr, ly, v.c_str(), (int)v.size(), fadeA(C_TEXT, e.k));
        M.graphBox[i] = { tx, gy + UI.rowH, te - tx, UI.rowH * 3 };
        const Box& b = M.graphBox[i];
        graphDraw(g, b.x, b.y, b.w, b.h, top, M.graphHover[i], e.k);
        gy += UI.rowH * 4 + px(ui::GAP_M);
    }

    // La barra in fondo, a destra della barra laterale: il filtro della tabella (del motore), poi l'avviso
    float y0 = M.footY - UI.statusH;
    drawBarBand(M.listX, W, y0, UI.statusH);
    tableFilterBarDraw(M, M, M, M.listR, y0, dt, M.loaded, false);
    if (nowMs() < M.note.until) drawNotice(M.listR + UI.padX, y0, UI.statusH, W - UI.padX, M.note);

    if (UI.showStats) drawStats(W, UI.tabH, H - UI.statusH);
    else UI.statsW = 0;
    if (UI.menu.open) drawMenu(dt);
    else drawTooltip();
}
static bool appAnimating() { return false; }
static void appAnimEnd() {}
static bool appFrameHold() { return false; }
// Lo scorrimento con la rotellina, che insegue il suo obiettivo; l'hover va alla riga che ora sta
// sotto il mouse fermo, accesa com'era (DESIGN §5, §6)
static void appFrameBegin(double dt) {
    if (M.scrollY != M.scrollTarget) {
        M.scrollY = UI.animations ? approach(M.scrollY, M.scrollTarget, dt, ui::TAU_SCROLL, 0.5f) : M.scrollTarget;
        if (M.scrollY != M.scrollTarget) UI.animActive = true;
    }
    if (M.mx < 0 || appBusy() || UI.menu.open) return;
    int h = rowAt(M.mx, M.my);
    if (h == M.hover) return;
    confirmHover(h >= 0 ? (int)M.view[h] : -1); // la rotellina porta un'altra riga sotto il mouse fermo: anche questo è uscire dalla riga
    hoverFadeMoved(M.rowFade, h);
    M.hover = h;
    UI.dirty = true;
}

// Il campione sotto il mouse in ogni grafico (x -1: il mouse è uscito)
static void graphHoverAt(int x, int y) {
    for (int i = 0; i < GRAPHS; i++) {
        const Box& b = M.graphBox[i];
        int h = x < 0 || !inPanel(x, y) ? -1 : graphAgeAt(M.graph[i], b.x, b.y, b.w, b.h, (float)x, (float)y);
        if (h != M.graphHover[i]) { M.graphHover[i] = h; UI.dirty = true; }
    }
}

// Il tooltip dell'elemento sotto il mouse: titolo o imbuto di una colonna, filtro, grafico, pannello
static void tipMouseMove(int x, int y) {
    if (!tipAllowed()) return;
    int kind = 0, index = -1;
    const void* owner = nullptr;
    if (!statsCovers(x, y) && !tableTipHeadAt(kCols, M, M, M, headBox(), x, y, UI.padX, -1, kind, index)) {
        if (tableFilterFieldAt(M, x, y)) kind = TIP_TABLE_FILTER;
        else if (inPanel(x, y)) {
            kind = TIP_PANEL;
            for (int i = 0; i < GRAPHS; i++)
                if (M.graphHover[i] >= 0) { kind = TIP_GRAPH; index = M.graphHover[i]; owner = &M.graph[i]; }
        }
    }
    tipTrack(x, y, kind, index, owner);
}

static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_APP_ROWS: onRows((RowsLoad*)lp); return 0;
    case WM_APP_TICK: M.switchOn = !M.switchOn; UI.dirty = true; return 0;
    case WM_APP_SAMPLE: graphSample(); return 0;
    case WM_APP_CLIPSET: { // il nome è negli appunti, o no: l'avviso è quello del motore
        std::unique_ptr<ClipSet> c((ClipSet*)lp);
        clipSetNotice(*c);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        M.mx = x;
        M.my = y;
        if (!UI.trackingMouse) { // WM_MOUSELEAVE quando esce
            TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 };
            UI.trackingMouse = TrackMouseEvent(&t) != 0;
        }
        if (M.thumbDrag) { tableScrollBarMove(M, M, x, y); return 0; }
        if (M.colDrag >= 0) { MiniEdges e; tableDragMove(M, e, x, y); return 0; }
        if (UI.menu.open) {
            int h = menuInside(x, y) ? menuHit(x, y) : -1;
            if (h != UI.menu.hot) { UI.menu.hot = h; UI.dirty = true; }
            return 0;
        }
        mouseHover(x, y);
        graphHoverAt(x, y);
        tipMouseMove(x, y);
        return 0;
    }
    case WM_MOUSELEAVE: // fuori dalla finestra (o nella barra del titolo): niente hover né tooltip
        UI.trackingMouse = false;
        if (appBusy()) return 0; // il gesto ha il mouse catturato: lo segue anche fuori
        M.mx = M.my = -1;
        graphHoverAt(-1, -1);
        tipHide();
        confirmHover(-1); // fuori dalla finestra la conferma si annulla
        sidebarHoverSet(-1);
        if (M.hover >= 0 || M.colHover >= 0 || M.fltClearHover) { M.hover = M.colHover = -1; M.fltClearHover = false; UI.dirty = true; }
        return 0;
    case WM_SETCURSOR: {
        // Il bordo della barra dal punto del cursore adesso: dopo un gesto finito sopra la tabella
        // WM_SETCURSOR arriva prima del WM_MOUSEMOVE che aggiornerebbe un valore tenuto da parte
        POINT c;
        bool sideEdge = GetCursorPos(&c) && ScreenToClient(hwnd, &c) && !statsCovers(c.x, c.y) && sidebarEdgeAt(c.x, c.y);
        if (LOWORD(lp) == HTCLIENT && (M.colHover >= 0 || M.colDrag >= 0 || sideEdge)) { SetCursor(LoadCursorW(nullptr, IDC_SIZEWE)); return TRUE; }
        break;
    }
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        bool dbl = msg == WM_LBUTTONDBLCLK;
        tipHide(); // il tooltip sparisce a ogni clic, tasto o rotellina (DESIGN §8)
        // Il secondo clic di un doppio clic non tocca il menu appena aperto, né ciò che il primo ha
        // scoperto chiudendolo (DESIGN §7, "Pulsanti")
        bool closed = M.menuClosedByClick;
        M.menuClosedByClick = false;
        if (dbl && (UI.menu.open || closed)) return 0;
        if (UI.menu.open) {
            if (menuInside(x, y)) menuExec(menuHit(x, y));
            else menuClose();
            M.menuClosedByClick = !UI.menu.open; // chiuso da una voce o da un clic fuori
            return 0;
        }
        // La conferma sul posto: un clic sulla domanda è il secondo gesto, un clic (sinistro) su altro la
        // annulla; il secondo clic di un doppio clic non fa né l'uno né l'altro
        int vc = rowAt(x, y), asked = UI.confirm.id;
        if (confirmPress(vc >= 0 ? (int)M.view[vc] : -1, vc >= 0 && confirmAt((float)x, M.nameEnd, kAskText), dbl)) { rowDeleted(asked); return 0; }
        // Il bordo della barra laterale: si trascina; il doppio clic rimette la larghezza predefinita
        if (!statsCovers(x, y) && sidebarEdgeAt(x, y)) {
            if (dbl) { sidebarEdgeReset(); layout(); }
            else { MiniEdges e; tableDragStart(M, e, EDGE_SIDE, x, y); }
            return 0;
        }
        if (!dbl && sideClick(x, y)) return 0; // il secondo clic non richiude la sezione appena aperta
        if (inHead(x, y)) {
            int b = tableColBorderAt(kCols, M, x, UI.padX);
            if (b > 0) { if (!dbl) { MiniEdges e; tableDragStart(M, e, b, x, y); } return 0; } // qui il doppio clic non adatta la colonna
            if (dbl) return 0; // il secondo clic non rimette l'ordine di prima
            int c = tableColAt(kCols, M, x, UI.padX);
            if (c == M.sortCol) M.sortDesc = !M.sortDesc;
            else { M.sortCol = c; M.sortDesc = kCols[c].desc; }
            viewRebuild();
            return 0;
        }
        if (!statsCovers(x, y) && tableScrollBarDown(M, M, x, y)) return 0;
        int vi = rowAt(x, y);
        if (vi >= 0) { tableSelOnly(M, vi); M.sel = vi; UI.dirty = true; }
        else if (tableFilterClearAt(M, x, y)) { M.filter.clear(); viewRebuild(); }
        else if (inPanel(x, y)) menuOpenAt((float)x, (float)y, false);
        return 0;
    }
    case WM_LBUTTONUP:
        gestureEnd(true);
        return 0;
    case WM_CAPTURECHANGED: // un'altra finestra ha preso il mouse (Alt+Tab): il gesto finisce dov'è
        if ((HWND)lp != hwnd) gestureEnd(true);
        return 0;
    case WM_RBUTTONDOWN:
        tipHide();
        return 0;
    case WM_MOUSEWHEEL: {
        tipHide();
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        if (appBusy()) return 0;
        if (UI.menu.open) { // sul menu niente (le sue cinque voci non scorrono); fuori lo chiude e scorre ciò che c'è sotto
            if (menuInside(pt.x, pt.y)) return 0;
            menuClose();
        }
        if (!statsCovers(pt.x, pt.y) && sidebarWheel(pt.x, pt.y, (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA, sideContentH())) {
            sideMouse(pt.x, pt.y); // l'hover va alla voce che ora sta sotto il mouse
            return 0;
        }
        if (!inList(pt.x, pt.y)) return 0; // scorre ciò che sta sotto il mouse
        M.scrollTarget -= (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * ui::WHEEL_LINES * UI.rowH;
        tableClampScroll(M, M);
        UI.dirty = true;
        return 0;
    }
    case WM_RBUTTONUP: { // il menu del pannello, come col clic; fuori niente. Col menu aperto, fuori lo chiude e lo riapre lì
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (appBusy()) return 0;
        if (UI.menu.open) {
            if (menuInside(x, y)) return 0;
            menuClose();
        }
        if (inPanel(x, y)) menuOpenAt((float)x, (float)y, false);
        return 0;
    }
    case WM_SYSKEYDOWN:
    case WM_SYSCHAR: // un gesto in corso: niente menu di sistema né Alt+F4 (Esc lo annulla)
        if (appBusy()) return 0;
        break;
    case WM_KEYDOWN: {
        tipHide();
        if (UI.menu.open) { menuKey(wp); return 0; }
        if (appBusy()) { if (wp == VK_ESCAPE) gestureEnd(false); return 0; } // un gesto in corso: solo Esc, che lo annulla
        int mods = (GetKeyState(VK_CONTROL) < 0 ? KC : 0) | (GetKeyState(VK_SHIFT) < 0 ? KS : 0) | (GetKeyState(VK_MENU) < 0 ? KA : 0);
        int cmd = shortcutCmd((UINT)wp, mods);
        // Canc è il primo gesto e il secondo; tenuto premuto non fa niente (il tasto che ha chiesto non conferma)
        if (cmd == CMD_DELETE) { if (!(lp & (1 << 30))) rowDelete(); return 0; }
        if (confirmKey((UINT)wp, lp)) return 0; // Esc annulla la conferma; ogni altro tasto la annulla e prosegue
        if (wp == VK_F12) { statsToggle(); return 0; }
        if (wp == VK_ESCAPE) { if (!M.filter.empty()) { M.filter.clear(); viewRebuild(); } return 0; }
        if (wp == VK_BACK && !M.filter.empty()) { M.filter.pop_back(); viewRebuild(); return 0; }
        if (cmd == CMD_MENU) menuOpenAt(M.px0 + UI.padX, M.py0 + M.ph, true);
        else if (cmd == CMD_COPY) rowCopy();
        else if (cmd == CMD_SIDEBAR) { // barra e tabella si spostano sotto il mouse fermo: l'hover va a ciò che ora c'è (DESIGN §6)
            sidebarShow(!UI.sidebar.visible);
            layout();
            if (M.mx >= 0) mouseHover(M.mx, M.my);
        }
        return 0;
    }
    case WM_CHAR: { // digitare filtra
        wchar_t c = (wchar_t)wp;
        if (appBusy() || UI.menu.open || c < 32 || c == 127) return 0;
        if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) return 0; // Ctrl sì, AltGr (Ctrl+Alt) no
        M.filter += (wchar_t)towlower(c);
        viewRebuild();
        return 0;
    }
    case WM_TIMER:
        if (wp == TIMER_NOTICE) { // il timer di Windows può arrivare qualche ms prima della scadenza: si riprova
            KillTimer(hwnd, TIMER_NOTICE);
            double left = M.note.until - nowMs();
            if (left > 0) SetTimer(hwnd, TIMER_NOTICE, (UINT)left + 1, nullptr);
            UI.dirty = true;
        } // TIMER_PROBE: basta svegliare il ciclo, che guarda il tempo con nowMs; resta acceso finché la prova finisce
        return 0;
    case WM_KILLFOCUS: // un'altra app davanti: tooltip e menu si chiudono, come in [z]f
        tipHide();
        menuClose();
        break;
    case WM_DESTROY:
        if (M.ticker) workEveryStop(*M.ticker); // il thread non si aspetta: finisce il giro e smette
        if (M.sampler) workEveryStop(*M.sampler);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
static void appInput(UINT, WPARAM, LPARAM) {}
// Ridotta a icona il lavoro periodico si ferma; riaperta riparte con un giro subito (workEveryPause)
static void appResized() {
    if (M.ticker) workEveryPause(*M.ticker, IsIconic(UI.hwnd) != 0);
    if (M.sampler) workEveryPause(*M.sampler, IsIconic(UI.hwnd) != 0);
    layout();
}
static void appDpiChanged() { layout(); }
static void appStatsRows(StatsRows& s, int part) {
    if (part == STATS_TOP) s.head(L"Motore minimo");
}
static void appStatsReset() {}
static bool appTitleHit(int, int) { return false; }
// Nella barra del titolo il tooltip della tabella non resta; col mouse già sceso nell'area client
// (M.mx valido: WM_NCMOUSELEAVE arriva dopo il suo primo movimento) non si tocca quello appena partito
static void appTitleNcMouse() { if (M.mx < 0) tipHide(); }
static bool appBusy() { return M.colDrag >= 0 || M.thumbDrag; }
static void appDeviceChanged(Gfx&, bool) {}
// Le larghezze delle colonne (il motore le scrive; qui impostazioni.txt non si legge, quindi non si scrive)
static void appSettingsText(std::string& d, std::string* shared) { tableColsSettingsText(kCols, M, d, shared); }
static void appSettingsApply(const std::wstring& k, const std::wstring& v) { tableColsSettingsApply(kCols, M, k, v); }
static void appSettingsSaving() {}
static void appSettingsOtherBefore() {}
static void appSettingsOther(bool font) { if (font) layout(); }
static void appFontSize(int px) { F.px = px; fontCreate(UI.scale); layout(); }
static bool appSlowPath(const std::wstring&) { return false; } // qui nessun aggiornamento lo chiede
static std::string appRestartSave() { return std::string(); }
static std::wstring appRestartArgs() { return std::wstring(); }
static void appItemIcon(int, const std::wstring*, bool, float, float, float, float) {}
static bool appRowShowEnd(uint32_t) { return false; } // le righe sono alte una riga
static void appMenuExec(int i) {
    int id = UI.menu.items[i].id;
    menuClose();
    if (id == CMD_INFO) notice(L"Avviso informativo mostrato (noticeSet)", true);
    else if (id == CMD_ERROR) notice(L"Avviso d'errore mostrato (noticeSet)", false);
    else if (id == CMD_SHIELD) notice(L"Servono i diritti di amministratore (noticeSet con IC_SHIELD)", false, IC_SHIELD);
    else if (id == CMD_COPY) rowCopy();
    else if (id == CMD_DELETE) rowDelete();
    else if (id == CMD_CLOSE) PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
}
static void appMenuOpened() {}
static void appMenuFrame(double) {}
static float appMenuItemDraw(int, float, float, float textEnd, bool) { return textEnd; }
static bool appMenuKey(WPARAM) { return false; }
static const ShortcutGroup* appShortcuts(int& n) { n = (int)(sizeof(kGroups) / sizeof(kGroups[0])); return kGroups; }
static bool appTipWait() { return false; }
static bool appTipBuild() {
    switch (T.kind) {
    case TIP_TABLE_SORT: return tableTipSort(kCols, M, T.index, TIP_MENU_NONE); // qui nessun menu delle colonne
    case TIP_TABLE_COLFILTER: return tableTipColFilter(kCols, M, MiniRows(), T.index, std::wstring()); // qui nessuna colonna filtra
    case TIP_TABLE_FILTER: tableTipFilter(M, L"Scrivi in qualsiasi punto per filtrare le righe", shortcutsOf(CMD_FILTER_CLEAR)); return true;
    case TIP_PANEL:
        T.rows.clear(); // tipShow non le svuota: ogni volta si rifanno
        T.title = L"Il tooltip del motore";
        tipRow(L"Da", L"core/tooltip.cpp (tipRow)");
        tipRow(L"Menu", shortcutsOf(CMD_MENU));
        return true;
    case TIP_GRAPH: {
        int i = T.owner == &M.graph[1] ? 1 : 0;
        return graphTip(kGraphName[i], M.graph[i], T.index, kGraphSeries[i], SAMPLE_MS, [i](float v) { return graphValueText(i, v); });
    }
    }
    return false;
}
static void appTipHide() {}
static void notice(const std::wstring& text, bool info, uint32_t icon) {
    noticeSet(M.note, text, info, icon);
    SetTimer(UI.hwnd, TIMER_NOTICE, info ? ui::NOTICE_INFO : ui::NOTICE_ERROR, nullptr);
    UI.dirty = true;
}

// --- avvio (core/avvio.cpp) -----------------------------------------------------------------------
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    bool probe = false, light = false;
    for (int i = 1; __wargv && i < __argc; i++) {
        if (!wcscmp(__wargv[i], L"--prova-avvio")) probe = true;
        if (!wcscmp(__wargv[i], L"--chiaro")) light = true;
    }
    d3dPreloadStart();
    enableDpiAwareness();
    themeStart();
    if (light) themeColors(true); // il tema chiaro anche con Windows scuro (qui non c'è impostazioni.txt)
    winClassRegister(inst);
    saveInit();
    winsInit();

    // Lo stato della finestra: quello dell'app (con dentro UiState), poi quello del motore
    t_mini = new Mini();
    tableWinInit(kCols, *t_mini);
    t_ui = t_mini;
    coreStateNew();
    UI.inst = inst;
    UI.stMain = winAgeMs();

    HDC sdc = GetDC(nullptr);
    float sys = GetDeviceCaps(sdc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, sdc);
    UI.hwnd = CreateWindowExW(0, ZF_ID, ZF_NAME, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                              (int)(ui::WINDOW_W * sys), (int)(ui::WINDOW_H * sys), nullptr, nullptr, inst, nullptr);
    if (!UI.hwnd) return 1;
    SetWindowPos(UI.hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    UI.themeLight = g_themeLight != 0;
    themeWindow(UI.hwnd);
    UI.viewWnd = createView(UI.hwnd);
    InterlockedExchangePointer(&g_mainHwnd, UI.hwnd); // l'avvio ibrido: WARP, poi la GPU
    UI.scale = GetDpiForWindow(UI.hwnd) / 96.0f;
    std::unique_ptr<RowsLoad> L(new RowsLoad{ UI.hwnd });
    if (!workStart<rowsLoadRun>(L)) { M.loaded = true; tableSelReset(M, ROWS); } // senza thread: subito
    std::unique_ptr<Tick> tick(new Tick{ UI.hwnd });
    if (!workEveryStart<tickRun>(M.ticker, tick, TICK_MS, TICK_MS)) {
        DWORD err = GetLastError(); // subito, prima di altro (workEveryStart)
        notice(L"Il lavoro periodico non parte (codice " + std::to_wstring(err) + L")", false);
    }
    // I grafici: il processore con 40 campioni su 60 (cresce da destra), il disco già pieno
    graphInit(M.graph[0], GRAPH_N, 1);
    graphInit(M.graph[1], GRAPH_N, 2);
    for (int i = 0; i < GRAPH_N; i++) graphSample();
    graphInit(M.graph[0], GRAPH_N, 1);
    for (int i = 0; i < 40; i++) graphSample();
    std::unique_ptr<Tick> samp(new Tick{ UI.hwnd });
    if (!workEveryStart<sampleRun>(M.sampler, samp, SAMPLE_MS, SAMPLE_MS)) {
        DWORD err = GetLastError();
        notice(L"I campioni dei grafici non partono (codice " + std::to_wstring(err) + L")", false);
    }
    winShowFirst(UI.hwnd, startShow());
    UpdateWindow(UI.hwnd);
    UI.stWindow = winAgeMs();
    if (!winGfxStart(true)) { MessageBoxW(UI.hwnd, L"Direct3D 11 non parte.", ZF_NAME, MB_ICONERROR); return 1; }
    UI.stGfx = winAgeMs();
    fontCreate(UI.scale);
    UI.stFont = winAgeMs();
    iconInit();
    iconSetScaled();
    RECT rc;
    GetClientRect(UI.hwnd, &rc);
    gfxResize(rc.right, rc.bottom);
    layout();
    firstWait([] { return M.loaded; }, { WM_APP_ROWS });
    viewRebuild();
    M.panelAt = nowMs();

    bool first = true;
    std::vector<double> frames;
    double probeFrom = nowMs();
    // Senza frame da forzare (avvio ibrido non ancora passato alla GPU) il ciclo dorme: il timer lo
    // sveglia a ogni giro, così la prova si chiude lo stesso (un colpo solo può arrivare prima della
    // scadenza misurata con nowMs, e allora nessuno sveglierebbe più il ciclo)
    if (probe) SetTimer(UI.hwnd, TIMER_PROBE, (UINT)ui::PROBE_FRAME_WAIT, nullptr);
    for (;;) {
        bool drew = false; // loopStep lo scrive solo quando disegna
        if (!loopStep(&drew)) break;
        if (drew && first) { first = false; UI.stFirst = winAgeMs(); winIconSet(); continue; } // il frame dell'avvio non è nella serie
        if (!probe) continue;
        // Solo i frame del renderer definitivo: nell'avvio ibrido quelli di WARP e il passaggio alla
        // GPU non sono il regime (come in [z]f)
        if (drew && (UI.switched || g_gpuPref == GPU_WARP)) frames.push_back(UI.frameMs);
        // Ridotta a icona non disegna, e senza GPU i frame possono non arrivare: si chiude lo stesso
        if (frames.size() >= 60 || IsIconic(UI.hwnd) || nowMs() - probeFrom > ui::PROBE_FRAME_WAIT) {
            if (!frames.empty()) { // senza frame del regime non c'è una misura da scrivere
                hitchLog("prova avvio: frame", (unsigned)frames.size(), probeQuantile(frames, 50));
                hitchLog("prova avvio: frame 90%", (unsigned)frames.size(), probeQuantile(frames, 90));
            }
            // L'icona grande del pannello è arrivata dal thread e sta nell'atlante (stato 2): il suo lato e
            // quanto ha impiegato il thread (la shell e il raster)
            auto big = I.big.find(L".txt");
            hitchLog("prova avvio: icona grande, stato (2 = pronta)", big != I.big.end() ? (unsigned)big->second.state : 9u, big != I.big.end() ? big->second.loadMs : -1.0);
            hitchLog("prova avvio: icona grande, lato", (unsigned)I.bigSize, 0.0);
            probe = false;
            KillTimer(UI.hwnd, TIMER_PROBE);
            PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
        } else if (UI.switched || g_gpuPref == GPU_WARP) {
            UI.dirty = true; // un frame dopo l'altro, al ritmo del vsync, solo sul renderer definitivo
        }
    }
    coreStateFree();
    stateDelete(t_mini);
    t_ui = nullptr;
    logFlush();
    return 0;
}
