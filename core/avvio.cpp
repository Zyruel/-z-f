// [z] — l'avvio di una finestra, uguale in ogni app: DPI, Direct3D caricato in parallelo, la classe
// della finestra, la comparsa senza attivarsi, la breve attesa delle prime letture, le misure della
// prova d'avvio. Dopo core/loop.cpp (uiWindowProc); l'ordine delle chiamate resta all'app, che sa
// cosa leggere e quando (in [z]f winRun, in [z]t wWinMain).

// Per monitor (V2), così testo e icone sono nitidi a ogni scala. Senza (Windows prima del 10 1703) il
// DPI del sistema: la finestra resta nitida sul monitor principale invece di essere ingrandita
static void enableDpiAwareness() {
    typedef BOOL(WINAPI * PFN_Ctx)(HANDLE);
    PFN_Ctx setCtx = (PFN_Ctx)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (setCtx && setCtx((HANDLE)(LONG_PTR)-4)) return; // PER_MONITOR_AWARE_V2
    SetProcessDPIAware();
}

// d3d11.dll è a caricamento ritardato (build.bat): un processo che non apre finestre (in [z]f l'icona
// nell'area di notifica, o chi consegna una cartella e esce) non la carica. Chi apre una finestra la
// carica qui, su un thread, in parallelo con tema e finestra, come faceva Windows con le importazioni
// normali (alla prima chiamata finirebbe sul thread della GPU, in concorrenza con i driver)
static DWORD WINAPI d3dPreload(void*) {
    LoadLibraryExW(L"d3d11.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return 0;
}
static void d3dPreloadStart() {
    HANDLE h = CreateThread(nullptr, 0, d3dPreload, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// La classe della finestra (ZF_ID) e quella della finestra figlia della swapchain (core/hybrid.cpp).
// Dopo themeStart: il fondo che compare prima di Direct3D è già quello del tema
static void winClassRegister(HINSTANCE inst) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = uiWindowProc; // i messaggi comuni del motore, poi appWndProc
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION); // quella dell'app arriva dopo il primo frame (winIconSet)
    wc.hbrBackground = themeBrush(); // finché Direct3D non è pronto
    wc.lpszClassName = ZF_ID;
    RegisterClassExW(&wc);
    viewRegister(inst, wc.hbrBackground);
}

// Come chi avvia l'app chiede di mostrarla (un collegamento "Ridotta a icona", "Ingrandita")
static int startShow() {
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    GetStartupInfoW(&si);
    return (si.dwFlags & STARTF_USESHOWWINDOW) ? si.wShowWindow : SW_SHOWDEFAULT;
}

// La finestra compare senza attivarsi e si attiva dopo il primo frame (loopStep, UI.activateLater):
// la prima attivazione di una finestra costa a Windows 15 ms, a volte fino a 80, per avviare il Text
// Input Framework del thread (prove\ime-avvio.cpp), e qui ritarderebbe il contenuto. Ridotta a icona,
// ingrandita o già dietro un'altra (show) si mostra come chiesto. Un'app che la mette sotto un'altra
// (in [z]f winPutBehind) legge prima la finestra in primo piano, che ShowWindow può cambiare; dopo,
// UpdateWindow
static void winShowFirst(HWND h, int show) {
    UI.activateLater = show == SW_SHOWNORMAL || show == SW_SHOW || show == SW_SHOWDEFAULT;
    ShowWindow(h, UI.activateLater ? SW_SHOWNOACTIVATE : show);
}

// Breve attesa delle prime letture, così il primo frame mostra già il contenuto (in [z]f la cartella e
// la barra laterale, in [z]t i processi e impostazioni.txt): si eseguono solo i messaggi ids, finché
// done() o per FIRST_WAIT. Il resto della coda aspetta il ciclo dei messaggi
template <class D> static void firstWait(D done, std::initializer_list<UINT> ids) {
    double t0 = nowMs();
    MSG m;
    while (!done() && nowMs() - t0 < ui::FIRST_WAIT) {
        bool got = false;
        for (UINT id : ids)
            if (PeekMessageW(&m, nullptr, id, id, PM_REMOVE)) { DispatchMessageW(&m); got = true; break; }
        if (!got) Sleep(0);
    }
    UI.stWait = winAgeMs();
    UI.dirty = true;
}

// --prova-avvio: il valore sotto cui sta pct per cento delle misure (50: la mediana; 90 per i frame
// lenti). Ordina v; vuoto: 0
static double probeQuantile(std::vector<double>& v, int pct) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[std::min(v.size() - 1, v.size() * (size_t)pct / 100)];
}
