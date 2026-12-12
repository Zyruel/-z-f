// [z]f — riquadri della finestra (DESIGN §7, "Riquadri").
//
// Un riquadro è una lista con la sua navigazione e le sue schede, la sua riga del percorso e la sua
// anteprima. Quello attivo vive dove tutto viveva prima dei riquadri (la base PaneState di App, *t_cb,
// *t_pv, la texture dell'anteprima in G), così il codice resta scritto con A., CB e PV; gli altri
// nella loro Pane (app.h). Un PaneOn rende attivo per un momento un altro riquadro, come PaneScope
// fa con la lista dell'anteprima, per consegnargli un risultato. Con un riquadro solo A.panes ha
// solo il guscio di quello attivo, e nessuno scambio avviene.

// Il riquadro p e quello nei campi di App si scambiano tutto: stato, riga del percorso, anteprima e
// la sua texture. Con un guscio vuoto App si svuota; con un riquadro, App lo prende
static void paneExchange(Pane& p) {
    std::swap(static_cast<PaneState&>(A), p.st);
    std::swap(t_cb, p.cb);
    std::swap(t_pv, p.pv);
    std::swap(G.prevTex, p.prevTex);
    std::swap(G.prevSrv, p.prevSrv);
}

// App passa al riquadro i: quello di prima torna nella sua Pane, i lascia la sua vuota
static void paneEnter(int i) {
    paneExchange(A.panes[(size_t)A.pane]);
    A.pane = i;
    paneExchange(A.panes[(size_t)i]);
}

static int paneIndex(uint32_t id) {
    for (int k = 0; k < (int)A.panes.size(); k++)
        if (A.panes[(size_t)k].id == id) return k;
    return -1;
}

PaneOn::PaneOn(int i) {
    if (i < 0 || i == A.pane || i >= (int)A.panes.size() || g_inPane) return;
    back = A.panes[(size_t)A.pane].id;
    if (!g_paneOther) g_paneReal = back; // il più esterno: il riquadro attivo vero
    paneEnter(i);
    g_paneOther++;
}

PaneOn::~PaneOn() {
    if (!back) return;
    int i = paneIndex(back);
    paneEnter(i >= 0 ? i : 0); // il riquadro attivo non si chiude da dentro uno scope; per prudenza, il primo
    if (--g_paneOther || !g_paneLayout) return;
    g_paneLayout = false;
    layout(); // chiesto dal riquadro non attivo: si rifà quello della finestra, col riquadro attivo
    A.dirty = true;
}

// Una lettura che aspetta un riquadro non attivo: la generazione è unica nel processo (workGen), quindi tra i riquadri
static int paneOfListGen(uint64_t gen) {
    for (int k = 0; k < (int)A.panes.size(); k++)
        if (k != A.pane && A.panes[(size_t)k].st.gen == gen) return k;
    return -1;
}

// Il riquadro dell'anteprima owner (Preview::id), quello attivo compreso
static int paneOfPreview(uint32_t owner) {
    if (PV.id == owner) return A.pane;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const Pane& p = A.panes[(size_t)k];
        if (k != A.pane && p.pv && p.pv->id == owner) return k;
    }
    return -1;
}

// Un messaggio dell'osservatore di una lista (WM_APP_DIRCHANGED, WM_APP_DIRMOVED) o di un'anteprima
// (WM_APP_PVCHANGED) va al riquadro che l'ha avviato: la generazione (workGen) è unica nel processo e
// dice di chi è. Si consegna rendendo attivo il riquadro per un momento (PaneOn). Senza un riquadro che
// la riconosca (osservatore già fermato, riquadro chiuso) si scarta, liberando il percorso di DIRMOVED.
// Dentro il PaneScope dell'anteprima non si scambia: all'uscita
static void watchDeliver(UINT msg, uint64_t gen, LPARAM lp) {
    bool pv = msg == WM_APP_PVCHANGED;
    uint32_t id = 0;
    for (int k = 0; k < (int)A.panes.size() && !id; k++) {
        uint64_t g;
        if (k == A.pane) g = pv ? PV.watch.gen : A.watchGen;
        else g = pv ? (A.panes[(size_t)k].pv ? A.panes[(size_t)k].pv->watch.gen : 0) : A.panes[(size_t)k].st.watchGen;
        if (g == gen) id = A.panes[(size_t)k].id;
    }
    if (!id) {
        if (msg == WM_APP_DIRMOVED) free((wchar_t*)lp);
        return;
    }
    auto run = [msg, gen, lp, id] {
        int k = paneIndex(id);
        if (k < 0) { // chiuso intanto
            if (msg == WM_APP_DIRMOVED) free((wchar_t*)lp);
            return;
        }
        PaneOn on(k);
        if (msg == WM_APP_DIRCHANGED) onDirChanged(gen, (int)lp);
        else if (msg == WM_APP_DIRMOVED) onDirMoved(gen, (wchar_t*)lp);
        else onPreviewDirChanged(gen, (int)lp);
    };
    if (g_inPane) g_paneAfter.push_back(run);
    else run();
}

// Un riquadro ha una notifica che aspetta il timer: 3 per la lista, 17 per l'anteprima
static bool panesWatchPending(bool pv) {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (pv) {
            const Preview* p = k == A.pane ? &PV : A.panes[(size_t)k].pv;
            if (p && p->watch.changePending) return true;
        } else if (paneSt(k).changePending) return true;
    }
    return false;
}

// Il timer 3 o 17 della finestra scatta: ogni riquadro che aspetta una rilettura la fa, nel suo PaneOn.
// I timer sono uno per finestra e restano armati finché un riquadro aspetta (watchTimerStop,
// previewWatchPath)
static void panesWatchTimer(UINT id) {
    bool pv = id == 17;
    std::vector<uint32_t> ids;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        bool pend = pv ? (k == A.pane ? PV.watch.changePending : A.panes[(size_t)k].pv && A.panes[(size_t)k].pv->watch.changePending)
                       : paneSt(k).changePending;
        if (pend) ids.push_back(A.panes[(size_t)k].id);
    }
    for (uint32_t pid : ids) {
        int k = paneIndex(pid);
        if (k < 0) continue;
        PaneOn on(k);
        if (pv) { PV.watch.changePending = false; previewRefresh(); }
        else { watchTimerStop(); requestRefresh(); }
    }
    if (!panesWatchPending(pv)) KillTimer(A.hwnd, id);
}

// La finestra chiude (winStateFree): gli osservatori dei riquadri non attivi si fermano (quello del
// riquadro attivo l'ha fermato winStateFree). Tengono aperte le cartelle
static void panesWatchStop() {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == A.pane) continue;
        PaneOn on(k);
        stopWatch();
        previewWatchPath(std::wstring(), false);
    }
}

// La finestra chiude (winStateFree, prima del device): i riquadri non attivi lasciano texture, riga
// del percorso e anteprima, come quello attivo fa con stateDelete
static void panesFree() {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == A.pane) continue;
        Pane& p = A.panes[(size_t)k];
        safeRelease(p.prevSrv);
        safeRelease(p.prevTex);
        delete p.cb;
        delete p.pv;
        p.cb = nullptr;
        p.pv = nullptr;
    }
}

// Device nuovo (WARP → GPU, GPU persa e ricreata): anche le anteprime dei riquadri non attivi rifanno
// la texture dalla copia in RAM (previewUpload lascia quella del device di prima)
static void panesDeviceChanged() {
    if (g_inPane) { g_paneAfter.push_back(panesDeviceChanged); return; } // PaneOn non scambierebbe: all'uscita
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == A.pane || !A.panes[(size_t)k].pv) continue;
        PaneOn on(k);
        previewUpload();
    }
}

// f in ogni riquadro non attivo, reso attivo per un momento: i timer della finestra che servono a
// tutti (11, l'anteprima che aspetta un thread libero)
static void panesOthers(void (*f)()) {
    if (g_inPane || g_paneOther) return;
    int act = A.pane;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == act) continue;
        PaneOn on(k);
        f();
    }
}

// Lo stato del riquadro k: quello attivo è nei campi di App
static PaneState& paneSt(int k) { return k == A.pane ? static_cast<PaneState&>(A) : A.panes[(size_t)k].st; }

// path è la cartella aperta di un riquadro (non solo dell'attivo): l'esito di un lavoro sui file si vede
// lì, e l'avviso "Spostato in …" non serve
static bool paneShowsFolder(const std::wstring& path) {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const PaneState& s = paneSt(k);
        if (s.cur && samePath(path, s.cur->path)) return true;
    }
    return false;
}

// --- l'albero delle divisioni --------------------------------------------------------------------
// Ogni riquadro si divide a destra o in basso (DESIGN §7, "Dividere"): una foglia diventa una
// divisione con due figli, il riquadro di prima e il nuovo. Con un riquadro solo l'albero è vuoto.

static int paneNodeOf(uint32_t id) {
    for (int n = 0; n < (int)A.paneTree.size(); n++)
        if (A.paneTree[(size_t)n].a < 0 && A.paneTree[(size_t)n].pane == id) return n;
    return -1;
}
static int paneParent(int n) {
    for (int p = 0; p < (int)A.paneTree.size(); p++)
        if (A.paneTree[(size_t)p].a == n || A.paneTree[(size_t)p].b == n) return p;
    return -1;
}
// I riquadri del sottoalbero n nell'ordine in cui si leggono: da sinistra a destra, dall'alto in basso
static void paneLeaves(int n, std::vector<uint32_t>& out) {
    const PaneNode& d = A.paneTree[(size_t)n];
    if (d.a < 0) { out.push_back(d.pane); return; }
    paneLeaves(d.a, out);
    paneLeaves(d.b, out);
}
// Il sottoalbero n copiato in t, compatto (i nodi tolti chiudendo un riquadro restano fuori)
static int paneTreeCopy(int n, std::vector<PaneNode>& t) {
    PaneNode d = A.paneTree[(size_t)n];
    int at = (int)t.size();
    t.push_back(d);
    if (d.a >= 0) {
        int a = paneTreeCopy(d.a, t), b = paneTreeCopy(d.b, t);
        t[(size_t)at].a = a;
        t[(size_t)at].b = b;
    }
    return at;
}

// Larghezza e altezza minime del sottoalbero n: affiancati si sommano (più il bordo), uno sopra
// l'altro vale il più grande
static float paneMinW(int n) {
    const PaneNode& d = A.paneTree[(size_t)n];
    if (d.a < 0) return px(ui::PANE_MIN_W);
    float a = paneMinW(d.a), b = paneMinW(d.b);
    return d.down ? std::max(a, b) : a + b + 1;
}
static float paneMinH(int n) {
    const PaneNode& d = A.paneTree[(size_t)n];
    if (d.a < 0) return px(ui::PANE_MIN_H);
    float a = paneMinH(d.a), b = paneMinH(d.b);
    return d.down ? a + b + 1 : std::max(a, b);
}

// La parte del primo figlio del nodo n lungo la sua direzione (len senza il bordo di 1 px): la
// frazione scelta, ma ognuno almeno al suo minimo; con meno spazio dei due minimi, in proporzione
static float paneSplitLen(int n, float len, float frac) {
    const PaneNode& d = A.paneTree[(size_t)n];
    float ma = d.down ? paneMinH(d.a) : paneMinW(d.a), mb = d.down ? paneMinH(d.b) : paneMinW(d.b);
    if (ma + mb > len) return floorf(len * ma / (ma + mb));
    return std::min(std::max(floorf(len * frac), ma), len - mb);
}

// Il nodo n occupa x, y, w, h: ai riquadri delle foglie il loro rettangolo
static void paneTreePlace(int n, float x, float y, float w, float h) {
    PaneNode& d = A.paneTree[(size_t)n];
    d.x = x; d.y = y; d.w = w; d.h = h;
    if (d.a < 0) {
        int k = paneIndex(d.pane);
        if (k < 0) return;
        PaneState& s = paneSt(k);
        s.paneX = x; s.paneY = y; s.paneW = w; s.paneH = h;
        return;
    }
    float len = (d.down ? h : w) - 1, la = paneSplitLen(n, len, d.frac), lb = len - la;
    if (d.down) { paneTreePlace(d.a, x, y, w, la); paneTreePlace(d.b, x, y + la + 1, w, lb); }
    else { paneTreePlace(d.a, x, y, la, h); paneTreePlace(d.b, x + la + 1, y, lb, h); }
}

// Da layout: il rettangolo di ogni riquadro (a destra della barra laterale), le sue righe in alto, poi
// il suo layout. Quelle del riquadro in alto a sinistra cominciano al bordo della finestra, sopra la
// barra laterale; ⚙, profili e ▯ stanno lì (le sue schede cominciano a paneX, o dopo il blocco con la
// barra nascosta: titleLayout), – □ × in quello in alto a destra (DESIGN §7)
static void panesLayout() {
    float x0 = A.sidebar.w, W = (float)G.w, H = (float)G.h;
    if (A.paneTree.empty()) { A.paneX = x0; A.paneY = 0; A.paneW = W - x0; A.paneH = H; }
    else paneTreePlace(0, x0, 0, W - x0, H);
    for (int k = 0; k < (int)A.panes.size(); k++) {
        PaneState& s = paneSt(k);
        s.topRow = s.paneY <= 0;
        s.firstPane = s.topRow && s.paneX <= x0;
        s.lastPane = s.topRow && s.paneX + s.paneW >= W;
        s.rowX0 = s.firstPane ? 0 : s.paneX;
        s.rowX1 = s.paneX + s.paneW;
    }
    int act = A.pane;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == act) { paneLayout(); continue; }
        PaneOn on(k);
        paneLayout();
    }
}

// Durante WM_DPICHANGED la scala nuova non è ancora in A.scale (uiWndProc rifà la scala dopo il SetWindowPos che
// porta la finestra al rettangolo suggerito): i minimi si calcolano con quella di arrivo, per un
// fattore, perché tutte le loro misure sono px() (g_dpiTo, del motore: core/loop.cpp)
static float minScaleK() { return g_dpiTo > 0 ? g_dpiTo / A.scale : 1.0f; }

// La misura minima dell'area interna con questi riquadri (WM_GETMINMAXINFO): stringendo la
// finestra nessun riquadro scende sotto PANE_MIN_W × PANE_MIN_H. Con un riquadro solo l'altezza resta
// quella della finestra (WINDOW_MIN_H), ma la larghezza conta la barra laterale: le schede cominciano
// dopo di lei, e senza questo la fila scenderebbe sotto TAB_MIN e DRAG_MIN con la barra aperta. La
// barra conta al suo minimo (SIDE_MIN), non com'è ora: si restringe fino a lì (sidebarMaxW) per lasciare
// il posto ai riquadri, e un minimo che dipendesse dalla larghezza di adesso cambierebbe stringendo
static void panesMinSize(float* w, float* h) {
    float side = A.sidebar.visible ? px(ui::SIDE_MIN) : 0;
    *w = *h = 0;
    if (A.paneTree.empty()) { *w = (side + px(ui::PANE_MIN_W)) * minScaleK(); return; }
    *w = (side + paneMinW(0)) * minScaleK();
    *h = paneMinH(0) * minScaleK();
}

// Il riquadro di App dentro il suo rettangolo (il ritaglio: le voci che scorrono non sconfinano nei
// vicini), con la texture della sua anteprima nello slot 2 (render la lega a inizio frame per il
// riquadro attivo; quella di un altro, scambiata dal PaneOn, va legata di nuovo, dopo aver mandato
// i quadrati che usano la precedente, come le miniature con i loro atlanti)
static void paneDrawClipped(double dt, double now) {
    flushQuads();
    G.ctx->PSSetShaderResources(2, 1, &G.prevSrv);
    clipOuterBegin(A.rowX0, A.paneY, A.paneX + A.paneW, A.paneY + A.paneH);
    paneDraw(dt, now);
    clipOuterEnd();
}

// Da render: prima i riquadri non attivi, ognuno nel suo PaneOn (lo scorrimento con la rotellina
// avanza anche lì), poi quello attivo. Con un riquadro solo, com'era prima dei riquadri: niente
// ritaglio né draw call in più
static void panesDraw(double dt, double now) {
    if (A.panes.size() < 2) { paneDraw(dt, now); return; }
    int act = A.pane;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == act) continue;
        PaneOn on(k);
        A.scrollY = approach(A.scrollY, A.scrollTarget, dt, ui::TAU_SCROLL, 0.5f);
        clampScroll();
        previewSync(); // la sua lista può essere arrivata da poco (onListing nel suo PaneOn)
        paneDrawClipped(dt, now);
    }
    paneDrawClipped(dt, now);
}

// La riga di 1 px tra i due figli del nodo n
static void paneEdgeLine(int n, float& x, float& y, float& w, float& h) {
    const PaneNode& d = A.paneTree[(size_t)n];
    const PaneNode& a = A.paneTree[(size_t)d.a];
    if (d.down) { x = d.x; y = a.y + a.h; w = d.w; h = 1; }
    else { x = a.x + a.w; y = d.y; w = 1; h = d.h; }
}

// I bordi tra i riquadri, sopra tutto quello che contengono: C_LINE, C_SEL_EDGE mentre si trascina
// (come i bordi dei pannelli)
static void panesDrawEdges() {
    for (int n = 0; n < (int)A.paneTree.size(); n++) {
        if (A.paneTree[(size_t)n].a < 0) continue;
        float x, y, w, h;
        paneEdgeLine(n, x, y, w, h);
        rect(x, y, w, h, n == A.paneDrag ? C_SEL_EDGE : C_LINE);
    }
}

// --- il mouse e i riquadri ------------------------------------------------------------------------

static int paneAt(int x, int y) {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const PaneState& s = paneSt(k);
        if (y < s.paneY || y >= s.paneY + s.paneH || x >= s.paneX + s.paneW) continue;
        if (x >= s.paneX || (x >= s.rowX0 && y < s.bodyY)) return k;
    }
    return -1;
}

// Il punto è in un riquadro non attivo: hover, tooltip e manina sono solo del riquadro attivo (il
// clic lo rende attivo, paneClickActivate)
static bool paneOutside(int x, int y) {
    if (A.panes.size() < 2) return false;
    int k = paneAt(x, y);
    return k >= 0 && k != A.pane;
}

// Riquadro attivo: riceve tastiera, comandi, barra laterale e "Vai a" (DESIGN §7). Come una scheda
// che torna attiva: l'osservatore passa a lui e la sua cartella si rilegge (mentre non era attivo può
// essere cambiata); così anche la cartella mostrata dalla sua anteprima. Quello che lascia continua
// a caricare: la lettura torna a lui con la sua generazione
static void paneActivate(int i) {
    if (g_inPane) { g_paneAfter.push_back([i] { paneActivate(i); }); return; } // App è l'anteprima (PaneScope): all'uscita
    if (g_paneOther || i < 0 || i >= (int)A.panes.size() || i == A.pane) return;
    hoverClear(); // l'hover del riquadro che si lascia non resta acceso
    titleHoldRelease(); // la tenuta delle schede chiuse col mouse è della sua fila
    if (A.menu.open) menuClose();
    renameCommitAll(); // come un clic altrove: la rinomina si conferma, non si perde
    // I gesti in corso (F6 col tasto premuto) finiscono dove sono: col mouse catturato andrebbero
    // avanti nel riquadro nuovo, o in quello lasciato al suo ritorno. Rilasciare il mouse ferma il
    // resto (WM_CAPTURECHANGED: rettangolo, selezione del testo, casella)
    colDragEnd(true);
    paneDragEnd(true);
    dragDisarm();
    A.thumbDrag = PV.pane.thumbDrag = false;
    if (GetCapture() == A.hwnd) ReleaseCapture();
    paneEnter(i);
    A.rowFade = HoverFade();
    // Ogni riquadro visibile ha i suoi osservatori (della lista e della sua anteprima), che continuano
    // anche mentre non è attivo: cambiando riquadro non si fermano e non serve rileggere. Solo un
    // osservatore perso (cartella non osservabile, rete) riparte, con la rilettura (come F5)
    watchRetry(0);
    if (A.cur && !A.loading) {
        dirSizeQueueCurrent(); // le code di sfondo seguono il riquadro attivo (DESIGN §7)
        linksQueueCurrent();
    }
    // L'anteprima di una cartella che nessuno osserva (persa, o su una condivisione, dove non si osserva)
    // si rilegge: mentre il riquadro non era attivo nessuno l'ha avvisata
    if (PV.watch.off || (!PV.watch.path.empty() && !PV.watch.stop)) { previewWatchPath(PV.watch.path, true); previewRefresh(); }
    layout();
    clampScroll();
    updateTitle();
    A.dirty = true;
}

static bool paneClickActivate(int x, int y) {
    if (A.panes.size() < 2) return false;
    int k = paneAt(x, y);
    if (k < 0 || k == A.pane) return false;
    paneActivate(k);
    return k == A.pane;
}

// F6, Maiusc+F6: il riquadro dopo (o prima) nell'ordine in cui si leggono, in giro
static void paneNext(int dir) {
    if (A.paneTree.empty()) { // un tasto senza effetto lo dice (DESIGN §7, "Avvisi")
        notice(L"Un riquadro solo: " + shortcutsOf(M_SPLIT_RIGHT) + L" o " + shortcutsOf(M_SPLIT_DOWN) + L" lo dividono", true);
        return;
    }
    std::vector<uint32_t> ids;
    paneLeaves(0, ids);
    int n = (int)ids.size(), at = 0;
    for (int j = 0; j < n; j++) if (ids[(size_t)j] == A.panes[(size_t)A.pane].id) at = j;
    paneActivate(paneIndex(ids[(size_t)((at + dir + n) % n)]));
}

// Il riquadro target si divide dal lato side (0 sinistra, 1 destra, 2 sopra, 3 sotto): la metà non scende
// sotto la misura minima. Lo usa paneSplit (i comandi), la scheda trascinata (guideOk in tabdrag.cpp) per
// mostrare e accettare le guide di lato, e paneSplitWith
static bool paneSplitOk(uint32_t target, int side) {
    int k = paneIndex(target);
    if (k < 0) return false;
    const PaneState& s = paneSt(k);
    bool down = side >= 2;
    return floorf(((down ? s.paneH : s.paneW) - 1) * 0.5f) >= px(down ? ui::PANE_MIN_H : ui::PANE_MIN_W);
}

// Il riquadro target sta nell'albero (o è l'unico, e l'albero ancora vuoto): si può dividere. Prima di
// costruire il riquadro nuovo, così chi chiama non ha niente da disfare
static bool paneTreeCanSplit(uint32_t target) {
    if (A.paneTree.empty()) return A.panes.size() == 1 && A.panes[0].id == target;
    return paneNodeOf(target) >= 0;
}

// Il riquadro target diventa un nodo con due figli: lui e il riquadro nuovo np (before: np per primo,
// a sinistra o sopra), a metà. Il riquadro nuovo entra in A.panes ma non è attivo: lo rende chi chiama
static void paneTreeSplit(uint32_t target, bool before, bool down, Pane&& np) {
    if (A.paneTree.empty()) {
        PaneNode root;
        root.pane = target;
        A.paneTree.push_back(root);
    }
    int leaf = paneNodeOf(target);
    PaneNode a, b;
    a.pane = target;
    b.pane = np.id;
    A.panes.push_back(std::move(np));
    int ia = (int)A.paneTree.size();
    A.paneTree.push_back(a);
    A.paneTree.push_back(b);
    PaneNode& s = A.paneTree[(size_t)leaf];
    s.a = before ? ia + 1 : ia;
    s.b = before ? ia : ia + 1;
    s.pane = 0;
    s.down = down;
    s.frac = 0.5f;
}

// Un riquadro nuovo che eredita le scelte dell'anteprima di quello che si divide (index k)
static Pane paneNewFrom(int k) {
    Pane np;
    const PaneState& s = paneSt(k); // prima del push_back: la referenza al riquadro non vale più dopo
    np.st.prevOpen = s.prevOpen;
    np.st.prevBottom = s.prevBottom;
    np.st.prevWidth = s.prevWidth;
    np.st.prevHeight = s.prevHeight;
    np.cb = new CrumbBar();
    np.pv = new Preview();
    return np;
}

// Dividi a destra, Dividi in basso (DESIGN §7): il riquadro attivo lascia metà del suo spazio a uno
// nuovo, che apre la stessa cartella con la stessa voce, eredita le scelte dell'anteprima e diventa
// attivo. Se una delle due metà scenderebbe sotto la misura minima non si divide, e lo si dice
static void paneSplit(bool down) {
    if (g_inPane) { g_paneAfter.push_back([down] { paneSplit(down); }); return; }
    if (g_paneOther) return;
    uint32_t id = A.panes[(size_t)A.pane].id;
    if (!paneSplitOk(id, down ? 3 : 1)) {
        notice(down ? L"Il riquadro è troppo basso per dividerlo in basso" : L"Il riquadro è troppo stretto per dividerlo a destra", true);
        return;
    }
    if (!paneTreeCanSplit(id)) return;
    std::wstring path = A.loading ? A.loadPath : A.cur ? A.cur->path : std::wstring(), sel;
    if (A.loading) sel = A.pendingSelect;
    else if (A.cur && A.sel >= 0 && A.sel < (int)A.view.size()) {
        const Entry& e = A.cur->e[A.view[(size_t)A.sel]];
        sel.assign(A.cur->name(e), e.nameLen);
    }
    paneTreeSplit(id, false, down, paneNewFrom(A.pane));
    paneActivate((int)A.panes.size() - 1);
    navigate(path, 0, sel);
    sessionTouch();
}

// Come paneSplit, ma da una scheda trascinata (DESIGN §7, "Barra del titolo"): il riquadro target si
// divide dal lato side e il riquadro nuovo, dal lato della scheda (sinistra o sopra: primo figlio),
// ha solo quella scheda, che era in un altro riquadro o nello stesso, e diventa attivo. false: non si
// divide, la scheda resta a chi chiama (non è toccata)
static bool paneSplitWith(uint32_t target, int side, TabState& moved) {
    if (g_inPane || g_paneOther || !paneSplitOk(target, side) || !paneTreeCanSplit(target)) return false;
    Pane np = paneNewFrom(paneIndex(target));
    // La scheda davanti al guscio con cui nasce il riquadro (attivo, vuoto): tabActivate la porta in
    // primo piano come ogni cambio di scheda, e il guscio vuoto poi si toglie
    np.st.tabs.insert(np.st.tabs.begin(), std::move(moved));
    np.st.tab = 1;
    paneTreeSplit(target, side == 0 || side == 2, side >= 2, std::move(np));
    paneActivate((int)A.panes.size() - 1);
    tabActivate(0);
    A.tabs.erase(A.tabs.begin() + 1); // il guscio vuoto con cui è nato il riquadro
    A.tab = 0;
    A.tabOpenAfter = -1;
    titleLayout();
    layout();
    sessionTouch();
    A.dirty = true;
    return true;
}

// L'ultima scheda del riquadro attivo si chiude (tabClose): con un altro riquadro chiude questo, lo
// spazio va al riquadro accanto nell'albero e il primo di lì diventa attivo (DESIGN §7,
// "Richiudere"). false: è l'ultimo riquadro, si chiude la finestra
static bool paneCloseLast() {
    if (A.panes.size() < 2 || g_inPane || g_paneOther) return false;
    return paneClose(A.panes[(size_t)A.pane].id);
}

// Chiude il riquadro id, attivo o no (se è l'attivo, il primo del riquadro accanto lo diventa). Le sue
// schede si liberano con le loro cartelle: una scheda già spostata altrove (tabTake) non ci è più
static bool paneClose(uint32_t id) {
    if (A.panes.size() < 2 || g_inPane || g_paneOther) return false;
    paneDragEnd(false); // il bordo trascinato può essere un nodo che sparisce
    int leaf = paneNodeOf(id), parent = leaf < 0 ? -1 : paneParent(leaf);
    if (parent < 0) return false;
    int sib = A.paneTree[(size_t)parent].a == leaf ? A.paneTree[(size_t)parent].b : A.paneTree[(size_t)parent].a;
    std::vector<uint32_t> ids;
    paneLeaves(sib, ids);
    if (A.panes[(size_t)A.pane].id == id) paneActivate(paneIndex(ids[0]));
    // Il padre prende il posto del fratello (la frazione e i figli sono i suoi); poi l'albero compatto
    A.paneTree[(size_t)parent] = A.paneTree[(size_t)sib];
    std::vector<PaneNode> t;
    paneTreeCopy(0, t);
    if (t.size() == 1) t.clear(); // un riquadro solo: com'era prima di dividere
    A.paneTree.swap(t);
    int k = paneIndex(id);
    if (k >= 0) {
        { // osservatori, immagine, richiesta in corso e cartella dell'anteprima: i suoi
            PaneOn on(k);
            stopWatch();
            pvClear(); // ferma anche l'osservatore dell'anteprima (pvPaneClear)
        }
        thPaneClosed(id); // i suoi client di miniature (lista e anteprima) con le richieste non partite
        Pane& p = A.panes[(size_t)k];
        delete p.st.cur;
        for (TabState& ts : p.st.tabs) delete ts.cur;
        safeRelease(p.prevSrv);
        safeRelease(p.prevTex);
        delete p.cb;
        delete p.pv;
        A.panes.erase(A.panes.begin() + k);
        if (A.pane > k) A.pane--;
    }
    layout();
    sessionTouch();
    A.dirty = true;
    return true;
}

// --- salvare e riaprire i riquadri ----------------------------------------------------------------
// Le righe sono di tabsSerialize e layoutParse (tabs.cpp). Il riquadro attivo di prima è quello che
// già c'è nella finestra: prende il posto del riquadro attivo salvato (schede e anteprima sue), gli
// altri nascono nuovi con le loro schede in attesa come quelle aperte in background

// Un profilo in una finestra che c'è (PR_APPLY): i riquadri di prima se ne vanno, resta quello
// attivo, che diventa quello attivo del profilo. Come chiuderli uno a uno (paneClose)
static void panesCollapse() {
    if (g_inPane || g_paneOther) return;
    std::vector<uint32_t> ids;
    for (int k = 0; k < (int)A.panes.size(); k++) if (k != A.pane) ids.push_back(A.panes[(size_t)k].id);
    for (uint32_t id : ids) if (!paneClose(id)) break;
}

// La finestra non scende sotto la somma dei minimi dei suoi riquadri (WM_GETMINMAXINFO la ferma
// mentre la si stringe a mano, ma un posto salvato più piccolo o un riquadro in più non passano di lì):
// si allarga, con la stessa cornice di Windows. Ingrandita o ridotta a icona resta com'è, e i riquadri
// si stringono in proporzione (paneSplitLen). Non oltre l'area di lavoro dello schermo: un profilo
// salvato su uno schermo grande e riaperto su uno piccolo, o un file scritto male, non devono dare
// una finestra fuori dallo schermo; quello che manca lo stringe paneSplitLen
static void panesFit() {
    float pw, ph;
    panesMinSize(&pw, &ph);
    if (pw <= 0 || IsZoomed(A.hwnd) || IsIconic(A.hwnd)) return;
    RECT wr, cr;
    if (!GetWindowRect(A.hwnd, &wr) || !GetClientRect(A.hwnd, &cr)) return;
    LONG w = wr.right - wr.left, h = wr.bottom - wr.top;
    LONG nw = std::max(w, (LONG)ceilf(pw) + (w - cr.right)), nh = std::max(h, (LONG)ceilf(ph) + (h - cr.bottom));
    LONG x = wr.left, y = wr.top;
    MONITORINFO mi{ sizeof(mi) };
    if (GetMonitorInfoW(MonitorFromWindow(A.hwnd, MONITOR_DEFAULTTONEAREST), &mi)) {
        nw = std::min(nw, std::max(w, mi.rcWork.right - mi.rcWork.left));
        nh = std::min(nh, std::max(h, mi.rcWork.bottom - mi.rcWork.top));
        // cresce verso destra e in basso: se uscirebbe dallo schermo, si sposta indietro
        if (x + nw > mi.rcWork.right) x = std::max(mi.rcWork.left, mi.rcWork.right - nw);
        if (y + nh > mi.rcWork.bottom) y = std::max(mi.rcWork.top, mi.rcWork.bottom - nh);
    }
    if (nw != w || nh != h) SetWindowPos(A.hwnd, nullptr, x, y, nw, nh, SWP_NOZORDER | SWP_NOACTIVATE);
}

// I riquadri di L in questa finestra, che ha un riquadro solo: how dice cosa se ne fa (app.h, PR_*).
// L'anteprima del riquadro che c'è la mette il chiamante con PR_APPLY (profilePreview: apre e chiude
// con i suoi effetti); negli altri casi la finestra è appena nata e basta scriverla nei campi
static void panesRestore(const SavedLayout& L, int how) {
    if (L.panes.empty() || g_inPane || g_paneOther) return;
    double t0 = nowMs();
    const SavedPane& me = L.panes[(size_t)L.active];
    if (how != PR_APPLY && !me.prev.empty()) panePrevApply(A, me.prev);
    if (how == PR_REPLACE) tabsRestore(me.tabs, me.active, true);
    else if (how == PR_ADD) tabsRestore(me.tabs, me.active, false);
    else tabsReplace(me.tabs, me.active);
    if (L.panes.size() < 2 || L.tree.empty() || A.panes.size() != 1) return;
    std::vector<uint32_t> ids(L.panes.size(), 0);
    ids[(size_t)L.active] = A.panes[(size_t)A.pane].id;
    for (size_t i = 0; i < L.panes.size(); i++) {
        if ((int)i == L.active) continue;
        Pane np = paneNewFrom(A.pane); // eredita le scelte dell'anteprima del riquadro che c'è: quelle salvate le coprono
        panePrevApply(np.st, L.panes[i].prev);
        ids[i] = np.id;
        A.panes.push_back(std::move(np));
    }
    A.paneTree.clear();
    size_t leaf = 0; // i nodi sono in pre-ordine: l'i-esima foglia è l'i-esimo riquadro
    for (const SavedNode& n : L.tree) {
        PaneNode pn;
        pn.a = n.a;
        pn.b = n.b;
        pn.down = n.down;
        pn.frac = n.frac;
        if (n.a < 0) pn.pane = ids[leaf++];
        A.paneTree.push_back(pn);
    }
    panesFit();
    layout(); // il rettangolo di ogni riquadro, prima che i nuovi comincino a leggere
    for (size_t i = 0; i < L.panes.size(); i++) {
        if ((int)i == L.active) continue;
        int k = paneIndex(ids[i]);
        if (k < 0) continue;
        PaneOn on(k);
        tabsRestore(L.panes[i].tabs, L.panes[i].active, true);
    }
    layout();
    sessionTouch();
    A.dirty = true;
    hitchLog("riquadri: riaperti", (unsigned)L.panes.size(), nowMs() - t0); // raro (avvio, profilo): sempre nel registro, come "profilo: finestre raccolte"
}

// "caricamento…" di un riquadro che carica (timer 2): il timer è uno per la finestra, e l'ultimo
// riquadro che naviga lo sposta in avanti; quando scatta, lo si arma di nuovo per quelli che non
// sono ancora a LOADING_AFTER
static void panesLoadingTimer() {
    double now = nowMs(), wait = -1;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const PaneState& s = paneSt(k);
        double left = ui::LOADING_AFTER - (now - s.loadStart);
        if (s.loading && left > 0 && (wait < 0 || left < wait)) wait = left;
    }
    if (wait >= 0) SetTimer(A.hwnd, 2, (UINT)wait + 1, nullptr);
}

// Gli avvisi sono dei riquadri (notice), il timer 1 della finestra: toglie quelli scaduti e si
// riarma per il primo che resta
static void panesNoticeTimer() {
    double now = nowMs(), wait = -1;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        PaneState& s = paneSt(k);
        if (s.note.text.empty()) continue;
        double left = s.note.until - now;
        if (left <= 0) { s.note.text.clear(); A.dirty = true; }
        else if (wait < 0 || left < wait) wait = left;
    }
    if (wait >= 0) SetTimer(A.hwnd, 1, (UINT)wait + 1, nullptr);
    else KillTimer(A.hwnd, 1);
}

// Windows segnala delle unità arrivate (WM_DEVICECHANGE: una chiavetta, un disco, una lettera fatta
// con subst; units è la maschera delle lettere): gli osservatori persi su quelle unità, della lista e
// dell'anteprima, ripartono in tutti i riquadri, con una rilettura (DESIGN §7, "Riquadri non attivi").
// Una condivisione che torna raggiungibile non lo segnala: lì riparte quando si attiva il riquadro
// (paneActivate) o con F5
static void panesDriveArrived(DWORD units) {
    if (g_inPane) { g_paneAfter.push_back([units] { panesDriveArrived(units); }); return; } // App è l'anteprima: all'uscita
    if (g_paneOther || !units) return;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        PaneOn on(k); // il riquadro attivo: nessuno scambio
        watchRetry(units);
        previewWatchRetry(units);
    }
}

// L'elenco delle unità è cambiato (sideLoad): "Questo PC" non ha un osservatore, quindi si rilegge
// in ogni riquadro che lo mostra, non solo nell'attivo (altrimenti la chiavetta nuova comparirebbe
// negli altri solo con F5)
static void panesDrivesChanged() {
    if (g_inPane) { g_paneAfter.push_back([] { panesDrivesChanged(); }); return; } // App è l'anteprima: all'uscita
    if (g_paneOther) return;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        PaneOn on(k); // il riquadro attivo: nessuno scambio
        if (A.cur && A.cur->isDrives) requestRefresh();
    }
}

// --- i bordi tra i riquadri -----------------------------------------------------------------------
// Si trascinano come quelli dei pannelli (DESIGN §7, "Bordi"): fino alla misura minima
// dei due lati; Esc torna a prima; doppio clic: i due lati uguali

static bool paneEdgeVertical(int n) { return n >= 0 && n < (int)A.paneTree.size() && A.paneTree[(size_t)n].down; }

// La presa: GAP_XS verso il riquadro prima (a sinistra la sua barra di scorrimento, sopra la sua
// barra in fondo), COL_GRIP verso quello dopo, che lì comincia con la lista o la fila di schede;
// come i bordi dei pannelli (panelEdgeAt)
static int paneEdgeAt(int x, int y) {
    float g = px(ui::COL_GRIP), gb = px(ui::GAP_XS);
    for (int n = 0; n < (int)A.paneTree.size(); n++) {
        if (A.paneTree[(size_t)n].a < 0) continue;
        float lx, ly, lw, lh;
        paneEdgeLine(n, lx, ly, lw, lh);
        if (A.paneTree[(size_t)n].down ? (x >= lx && x < lx + lw && y >= ly - gb && y <= ly + g)
                                       : (y >= ly && y < ly + lh && x >= lx - gb && x <= lx + g)) return n;
    }
    return -1;
}

// Il punto è sulla fascia di un bordo che si trascina: tra due riquadri, della barra laterale o
// dell'anteprima di qualunque riquadro (panelEdgeAt guarda solo quello di App: gli altri dal loro
// PaneOn). Col tasto destro lì non succede niente (DESIGN §7, "Bordi")
static bool anyEdgeAt(int x, int y) {
    if (paneEdgeAt(x, y) >= 0 || panelEdgeAt(x, y) == EDGE_SIDE) return true;
    int k = paneAt(x, y);
    if (k < 0 || k == A.pane) return panelEdgeAt(x, y) >= 0;
    PaneOn on(k);
    return panelEdgeAt(x, y) >= 0;
}

static bool paneEdgeDown(int x, int y, bool dbl) {
    int n = paneEdgeAt(x, y);
    if (n < 0) return false;
    tipHide();
    if (dbl) {
        A.paneTree[(size_t)n].frac = 0.5f;
        sessionTouch(); // le misure tornano con le schede
    } else {
        A.paneDrag = n;
        A.paneDragAt0 = A.paneTree[(size_t)n].down ? y : x;
        A.paneDragFrac0 = A.paneTree[(size_t)n].frac;
        SetCapture(A.hwnd);
        SetCursor(LoadCursorW(nullptr, A.paneTree[(size_t)n].down ? IDC_SIZENS : IDC_SIZEWE)); // col mouse catturato WM_SETCURSOR non arriva
    }
    layout();
    A.dirty = true;
    return true;
}

static bool paneDragMove(int x, int y) {
    if (A.paneDrag < 0) return false;
    PaneNode& d = A.paneTree[(size_t)A.paneDrag];
    float len = (d.down ? d.h : d.w) - 1;
    if (len <= 0) return true;
    float from = floorf(len * A.paneDragFrac0), at = (float)((d.down ? y : x) - A.paneDragAt0);
    d.frac = paneSplitLen(A.paneDrag, len, (from + at) / len) / len; // la parte che si vede, non oltre i minimi
    layout();
    A.dirty = true;
    return true;
}

static bool paneDragEnd(bool keep) {
    if (A.paneDrag < 0) return false;
    if (!keep) A.paneTree[(size_t)A.paneDrag].frac = A.paneDragFrac0;
    else sessionTouch(); // le misure tornano con le schede
    A.paneDrag = -1;
    if (GetCapture() == A.hwnd) ReleaseCapture(); // da WM_CAPTURECHANGED l'ha già presa un altro
    layout();
    A.dirty = true;
    return true;
}
