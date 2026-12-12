// La cornice comune delle finestre della suite: la barra del titolo la disegna l'app, che ci mette i
// suoi pulsanti (in [z]f le schede); il motore fa il resto della cornice.
//
// L'area client arriva fino al bordo superiore (WM_NCCALCSIZE); WM_NCHITTEST dice a Windows cos'è
// ogni punto: bordo superiore per ridimensionare, spazio vuoto per trascinare (doppio clic:
// ingrandisci; tasto destro: menu di sistema), i tre pulsanti – □ × come pulsanti di sistema (su
// Windows 11 il pulsante ingrandisci mostra gli snap layout). I clic sui pulsanti arrivano come
// messaggi non client e li gestisce il motore. Ciò che l'app ha nella barra (pulsanti, schede, bordi)
// lo dice appTitleHit; la barra è alta UI.tabH, i pulsanti di sistema larghi UI.capW (il layout dell'app).

// I pulsanti della cornice: quelli di sistema, poi quelli dell'app da CH_APP in su (un solo hover
// e una sola dissolvenza per tutti)
enum { CH_NONE = -1, CH_MIN = 1, CH_MAX, CH_CLOSE, CH_APP };

typedef int(WINAPI* PFN_GetSystemMetricsForDpi)(int, UINT);
static PFN_GetSystemMetricsForDpi pGetSystemMetricsForDpi;

static int sysMetric(int m) {
    if (!pGetSystemMetricsForDpi)
        pGetSystemMetricsForDpi = (PFN_GetSystemMetricsForDpi)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetSystemMetricsForDpi");
    UINT dpi = (UINT)lroundf(UI.scale * 96);
    return pGetSystemMetricsForDpi ? pGetSystemMetricsForDpi(m, dpi) : GetSystemMetrics(m);
}

// Spessore del bordo di ridimensionamento (come quello delle finestre di Windows)
static int frameY() { return sysMetric(SM_CYFRAME) + sysMetric(SM_CXPADDEDBORDER); }

static thread_local HICON t_iconBig, t_iconSmall; // di questa finestra (un thread per finestra)
// Le icone di winIconSet: a finestra distrutta o già sostituite, niente le usa più
static void winIconRelease() {
    if (t_iconBig) DestroyIcon(t_iconBig);
    if (t_iconSmall) DestroyIcon(t_iconSmall);
    t_iconBig = t_iconSmall = nullptr;
}
// Icona della finestra (la risorsa ZF_ICON dell'app, in [z]f app\z-f\z-f.rc) alla misura dello
// schermo su cui sta, grande e piccola (quale mostrare dove lo decide Windows). Si carica dopo il
// primo frame e a ogni cambio di DPI: prima della finestra le due LoadImageW costavano 1,3–2,7 ms
// (misurato) che ritardavano il contenuto; fino ad allora Windows mostra la sua icona generica. Il
// tempo è in F12; oltre LOG_MSG va nel registro, perché la chiamata dopo il primo frame (dall'app)
// non è dentro un messaggio e non si conterebbe (quella del cambio di DPI sì).
static void winIconSet() {
    double t0 = nowMs();
    HINSTANCE inst = GetModuleHandleW(nullptr);
    HICON b = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(ZF_ICON), IMAGE_ICON, sysMetric(SM_CXICON), sysMetric(SM_CYICON), 0);
    HICON s = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(ZF_ICON), IMAGE_ICON, sysMetric(SM_CXSMICON), sysMetric(SM_CYSMICON), 0);
    SendMessageW(UI.hwnd, WM_SETICON, ICON_BIG, (LPARAM)b);
    SendMessageW(UI.hwnd, WM_SETICON, ICON_SMALL, (LPARAM)s);
    winIconRelease(); // quelle di prima, non più usate dalla finestra
    t_iconBig = b;
    t_iconSmall = s;
    UI.iconMs = nowMs() - t0;
    if (UI.iconMs > ui::LOG_MSG) hitchLog("icona della finestra lenta", sysMetric(SM_CXICON), UI.iconMs);
}

struct Chrome {
    int hover = CH_NONE;     // pulsante sotto il mouse (anche nell'area non client)
    int pressed = CH_NONE;   // pulsante di sistema premuto
    HoverFade fade;
    bool ncTracking = false;
};
static thread_local Chrome CH; // della finestra: thread_local diretto, solo inizializzazioni costanti (base.h, ZF_WIN)

// Rettangolo di un pulsante di sistema (coordinate client): in alto a destra, a filo
static bool chromeSysRect(int id, float& x, float& y, float& w, float& h) {
    float W = (float)G.w;
    switch (id) {
    case CH_MIN:   x = W - UI.capW * 3; y = 0; w = UI.capW; h = UI.tabH; return true;
    case CH_MAX:   x = W - UI.capW * 2; y = 0; w = UI.capW; h = UI.tabH; return true;
    case CH_CLOSE: x = W - UI.capW;     y = 0; w = UI.capW; h = UI.tabH; return true;
    }
    return false;
}

static int chromeSysHit(int px_, int py) {
    for (int id = CH_MIN; id <= CH_CLOSE; id++) {
        float x, y, w, h;
        if (chromeSysRect(id, x, y, w, h) && px_ >= x && px_ < x + w && py >= y && py < y + h) return id;
    }
    return CH_NONE;
}

static void chromeSysExec(int id) {
    switch (id) {
    case CH_MIN:   ShowWindow(UI.hwnd, SW_MINIMIZE); break;
    case CH_MAX:   ShowWindow(UI.hwnd, IsZoomed(UI.hwnd) ? SW_RESTORE : SW_MAXIMIZE); break;
    case CH_CLOSE: PostMessageW(UI.hwnd, WM_CLOSE, 0, 0); break;
    }
    UI.dirty = true;
}

// --- area non client ---------------------------------------------------------------------
static LRESULT chromeNcCalcSize(HWND hwnd, WPARAM wp, LPARAM lp) {
    NCCALCSIZE_PARAMS* p = (NCCALCSIZE_PARAMS*)lp;
    int top = p->rgrc[0].top;
    LRESULT r = DefWindowProcW(hwnd, WM_NCCALCSIZE, wp, lp); // bordi laterali e inferiore come sempre
    p->rgrc[0].top = top;                                     // niente barra del titolo di Windows
    if (IsZoomed(hwnd)) p->rgrc[0].top += frameY();           // ingrandita: la finestra sborda dallo schermo
    return r;
}

static LRESULT chromeNcHitTest(HWND hwnd, WPARAM wp, LPARAM lp) {
    LRESULT hit = DefWindowProcW(hwnd, WM_NCHITTEST, wp, lp);
    if (hit != HTCLIENT) return hit; // bordi laterali e inferiore
    POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
    ScreenToClient(hwnd, &pt);
    if (!IsZoomed(hwnd) && pt.y < frameY()) { // bordo superiore: ridimensiona
        int corner = frameY() * 2;
        return pt.x < corner ? HTTOPLEFT : (pt.x >= G.w - corner ? HTTOPRIGHT : HTTOP);
    }
    if (pt.y >= UI.tabH) return HTCLIENT;
    int id = chromeSysHit(pt.x, pt.y);
    if (id == CH_MIN) return HTMINBUTTON;
    if (id == CH_MAX) return HTMAXBUTTON; // Windows 11: snap layout al passaggio del mouse
    if (id == CH_CLOSE) return HTCLOSE;
    if (appTitleHit(pt.x, pt.y)) return HTCLIENT; // un pulsante dell'app, una scheda, un bordo
    return HTCAPTION; // spazio vuoto: trascina la finestra
}

static int ncToChrome(WPARAM ht) {
    return ht == HTMINBUTTON ? CH_MIN : ht == HTMAXBUTTON ? CH_MAX : ht == HTCLOSE ? CH_CLOSE : CH_NONE;
}

static void chromeSetHover(int id) {
    if (id != CH.hover) { CH.hover = id; UI.dirty = true; }
}

// Tasto destro sullo spazio vuoto della barra del titolo: il menu di sistema. DefWindowProc non lo
// mostra, perché per lui lì è area client (WM_NCCALCSIZE): lo si apre qui, con le voci abilitate
// come le abilita Windows, e il comando scelto torna a DefWindowProc come WM_SYSCOMMAND.
static void chromeSysMenu(HWND hwnd, int x, int y) {
    HMENU m = GetSystemMenu(hwnd, FALSE);
    if (!m) return;
    bool max = IsZoomed(hwnd);
    EnableMenuItem(m, SC_RESTORE, max ? MF_ENABLED : MF_GRAYED);
    EnableMenuItem(m, SC_MOVE, max ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(m, SC_SIZE, max ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(m, SC_MAXIMIZE, max ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(m, SC_MINIMIZE, MF_ENABLED);
    EnableMenuItem(m, SC_CLOSE, MF_ENABLED);
    // Il ciclo modale del menu manda WM_ENTERMENULOOP: uiWindowProc lo esclude dal registro
    int cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, hwnd, nullptr);
    if (cmd) PostMessageW(hwnd, WM_SYSCOMMAND, (WPARAM)cmd, 0);
}

// true se il messaggio è stato gestito (va restituito 0)
static bool chromeNcMouse(HWND hwnd, UINT msg, WPARAM wp) {
    int id = ncToChrome(wp);
    switch (msg) {
    case WM_NCMOUSEMOVE:
        appTitleNcMouse(); // in [z]f: dai pulsanti di sistema al bordo destro, nessuna uscita in mezzo
        chromeSetHover(id);
        if (!CH.ncTracking) {
            TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE | TME_NONCLIENT, hwnd, 0 };
            TrackMouseEvent(&t);
            CH.ncTracking = true;
        }
        return false; // il resto (snap layout) lo fa Windows
    case WM_NCMOUSELEAVE:
        CH.ncTracking = false;
        appTitleNcMouse(); // dallo spazio vuoto o dai pulsanti di sistema verso fuori o verso la lista
        chromeSetHover(CH_NONE);
        CH.pressed = CH_NONE;
        return false;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        if (id == CH_NONE) return false;
        CH.pressed = id; // niente DefWindowProc: disegnerebbe i pulsanti classici
        UI.dirty = true;
        return true;
    case WM_NCLBUTTONUP:
        if (id == CH_NONE) { CH.pressed = CH_NONE; return false; }
        if (CH.pressed == id) chromeSysExec(id);
        CH.pressed = CH_NONE;
        return true;
    }
    return false;
}

// --- disegno ---------------------------------------------------------------------------
// Una volta per frame, prima dei pulsanti della barra (dell'app e di sistema): la dissolvenza
// dell'hover, comune a tutti
static void chromeFrame(double dt) { hoverFadeUpdate(CH.fade, CH.hover, dt); }

// I pulsanti di sistema – □ ×: squadrati e a filo, come in Windows; × rossa sotto il mouse
static void drawChromeSys() {
    for (int id = CH_MIN; id <= CH_CLOSE; id++) {
        float x, y, w, h;
        chromeSysRect(id, x, y, w, h);
        float a = hoverAlpha(CH.fade, id);
        bool closeBtn = id == CH_CLOSE;
        if (CH.pressed == id) a = 1;
        if (a > 0) rect(x, y, w, h, fadeA(closeBtn ? C_CLOSE : C_HOVER_STRONG, a));
        uint32_t col = closeBtn && a > 0.5f ? C_ON_CLOSE : C_TEXT;
        uint32_t cp = id == CH_MIN ? IC_MIN : id == CH_MAX ? (IsZoomed(UI.hwnd) ? IC_RESTORE : IC_MAX) : IC_WCLOSE;
        drawUiIcon(x, y, w, h, cp, col);
    }
}
