// [z]f — avvio: DPI, finestre, inizializzazione, ciclo dei messaggi.

typedef UINT(WINAPI* PFN_GetDpiForWindow)(HWND);
static PFN_GetDpiForWindow pGetDpiForWindow;

// In caso di crash: codice e indirizzo (relativo al modulo) in z-f-crash.txt accanto all'exe
static LONG WINAPI crashFilter(EXCEPTION_POINTERS* ep) {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    while (n && path[n - 1] != L'\\') n--;
    wcscpy(path + n, L"z-f-crash.txt");
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        char buf[512];
        HMODULE mod = nullptr;
        void* addr = ep->ExceptionRecord->ExceptionAddress;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)addr, &mod);
        char modName[MAX_PATH] = "?";
        if (mod) GetModuleFileNameA(mod, modName, MAX_PATH);
        int len = _snprintf(buf, 511, "eccezione 0x%08lX a %p\r\nmodulo %s + 0x%llX\r\n",
                            (unsigned long)ep->ExceptionRecord->ExceptionCode, addr, modName,
                            (unsigned long long)((uint8_t*)addr - (uint8_t*)mod));
        DWORD w;
        WriteFile(f, buf, (DWORD)len, &w, nullptr);
        CloseHandle(f);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// --- istanza unica ---------------------------------------------------------------
// Un solo processo di [z]f: aprire [z]f su una cartella quando è già in esecuzione consegna il
// percorso a una finestra del processo che c'è (WM_COPYDATA), ed esce subito, prima di creare
// finestre o D3D. La cartella diventa una scheda della finestra di [z]f più in alto (scelta di
// Zyruel, DESIGN §7), o con l'opzione finestre_separate una finestra nuova dello stesso processo.
// Con un'opzione "--" (--new-window, --gpu=...) si apre comunque un processo nuovo, le cui finestre
// non ricevono le cartelle aperte da fuori; tranne --principale, il processo principale che si
// riapre dopo un aggiornamento.

#define ZF_COPYDATA 0x7A66 // "zf"
#define ZF_COPYDATA_NOTICE 0x7A67 // un avviso da mostrare nella finestra che lo riceve (launcher.cpp, launcherNotice)
enum Forward { FWD_NONE, FWD_DONE, FWD_NEW }; // processo principale, consegnata, finestra separata
// Risposta "aprila tu" delle versioni fino alla 1.0.0-beta.12 con finestre_separate: un processo
// di prima ancora aperto dopo un aggiornamento la dà ancora
static const LRESULT kForwardNew = 2;

// La finestra del processo principale più in alto (FindWindowEx va in ordine di profondità), una
// visibile se c'è: una nascosta sta chiudendo e aspetta un'operazione sui file (onCopyData)
static HWND findMainInstance() {
    HWND hidden = nullptr;
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, ZF_ID, nullptr)) != nullptr;) {
        if (!GetPropW(w, kInstanceProp)) continue;
        if (IsWindowVisible(w)) return w;
        if (!hidden) hidden = w;
    }
    return hidden;
}

// Percorso dalla riga di comando: assoluto, senza virgolette; un file diventa cartella + voce
static void resolveStartArg(std::wstring arg, std::wstring& path, std::wstring& select) {
    bool sel = false;
    if (_wcsnicmp(arg.c_str(), L"/select,", 8) == 0) { arg = arg.substr(8); sel = true; } // come explorer.exe
    arg = normalizePath(arg);
    if (arg.empty()) return;
    wchar_t full[1024];
    DWORD n = GetFullPathNameW(arg.c_str(), 1024, full, nullptr);
    if (n && n < 1024) arg = full;
    // Prima della finestra: qui il thread non serve ancora l'interfaccia
    DWORD at = GetFileAttributesW(longPath(arg).c_str());
    bool file = at != INVALID_FILE_ATTRIBUTES && !(at & FILE_ATTRIBUTE_DIRECTORY);
    // Uno zip (doppio clic fuori da [z]f, con l'integrazione: integration.cpp) si apre come una cartella
    if (sel || (file && !zipNameEnd(arg, arg.size()))) {
        while (arg.size() > 3 && arg.back() == L'\\') arg.pop_back();
        size_t k = arg.find_last_of(L'\\');
        if (k != std::wstring::npos && arg.size() > 3) {
            select = arg.substr(k + 1);
            arg = arg.substr(0, k);
            if (arg.size() == 2 && arg[1] == L':') arg += L'\\';
        }
    }
    path = arg;
}

// La cartella (e la voce da selezionare) a una finestra del processo principale, come WM_COPYDATA: la
// risposta di onCopyData (1 consegnata), o -1 se la finestra non risponde. Anche il menu del launcher
// (launcher.cpp) apre così una cartella in un [z]f acceso. L'altra finestra può venire in primo piano
static LRESULT copyDataSendKind(HWND w, DWORD kind, const std::wstring& text) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    AllowSetForegroundWindow(pid);
    COPYDATASTRUCT cd = { kind, (DWORD)((text.size() + 1) * sizeof(wchar_t)), (void*)text.c_str() };
    DWORD_PTR r = 0;
    return SendMessageTimeoutW(w, WM_COPYDATA, 0, (LPARAM)&cd, SMTO_ABORTIFHUNG, ui::COPYDATA_WAIT, &r) ? (LRESULT)r : -1;
}
static LRESULT copyDataSend(HWND w, const std::wstring& path, const std::wstring& select) {
    return copyDataSendKind(w, ZF_COPYDATA, select + L'|' + path); // un nome di file non contiene mai '|'
}

// Consegna la cartella a una finestra di [z]f già aperta (Forward)
static Forward forwardToRunning(const std::wstring& path, const std::wstring& select) {
    // Il mutex resta aperto finché il processo principale ha una finestra (lo chiude l'ultima nel
    // suo WM_DESTROY, winsClosing): dice "[z]f principale in esecuzione".
    // Serve per i due avvii quasi simultanei: il secondo aspetta che la finestra del primo esista.
    HANDLE m = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-istanza");
    g_instanceMutex = m; // se non si consegna, il processo principale diventa questo (FWD_NONE)
    if (!m || GetLastError() != ERROR_ALREADY_EXISTS) return FWD_NONE;
    HWND w = nullptr;
    // A tempo, non a giri: Sleep(10) dura un passo del timer di Windows (15,6 ms), e 300 giri
    // erano 4,7 s invece di 3
    ULONGLONG until = GetTickCount64() + ui::FWD_WAIT;
    while (!(w = findMainInstance()) && GetTickCount64() < until) Sleep(ui::FWD_POLL);
    if (!w) return FWD_NONE;
    LRESULT r = copyDataSend(w, path, select);
    if (r < 0) return FWD_NONE;
    if (r == 1) return FWD_DONE;
    if (r != kForwardNew) return FWD_NONE;
    // Una finestra separata (risposta di una versione di prima) non tiene il mutex: chiusa la
    // principale, il prossimo avvio la diventa senza aspettare (findMainInstance non troverebbe
    // nessuno per FWD_WAIT)
    CloseHandle(m);
    g_instanceMutex = nullptr;
    return FWD_NEW;
}

// Ricezione in una finestra del processo principale (findMainInstance)
static LRESULT onCopyData(const COPYDATASTRUCT* cd) {
    if (cd && cd->dwData == ZF_COPYDATA_NOTICE && cd->cbData >= sizeof(wchar_t) && cd->lpData) { // il menu del launcher: un file che non si apre
        std::wstring t((const wchar_t*)cd->lpData, cd->cbData / sizeof(wchar_t));
        while (!t.empty() && t.back() == 0) t.pop_back();
        // L'avviso si vede solo se la finestra è davanti (come per una cartella): senza il giro di
        // finestre_separate, che aprirebbe una finestra nuova vuota
        if (A.closePending) { A.closePending = false; winHidden(false); sessionReshown(); ShowWindow(A.hwnd, SW_SHOW); }
        openFromOutside(std::wstring(), std::wstring());
        notice(t, false);
        A.dirty = true;
        PostMessageW(A.hwnd, WM_NULL, 0, 0); // come sotto: WM_COPYDATA non fa tornare GetMessageW al ciclo
        return 1;
    }
    if (!cd || cd->dwData != ZF_COPYDATA || cd->cbData < sizeof(wchar_t) || !cd->lpData) return 0;
    std::wstring msg((const wchar_t*)cd->lpData, cd->cbData / sizeof(wchar_t));
    while (!msg.empty() && msg.back() == 0) msg.pop_back();
    size_t bar = msg.find(L'|');
    if (bar == std::wstring::npos) return 0;
    // finestre_separate: una finestra nuova di questo processo, come Ctrl+N (chi ha avviato [z]f
    // ha già dato al processo il permesso di venire in primo piano)
    if (A.separateWindows) { winOpenNew(msg.substr(bar + 1), msg.substr(0, bar)); return 1; }
    // Chiusa ma ancora in attesa di un'operazione sui file: riaprire [z]f la fa tornare
    if (A.closePending) { A.closePending = false; winHidden(false); sessionReshown(); ShowWindow(A.hwnd, SW_SHOW); }
    openFromOutside(msg.substr(bar + 1), msg.substr(0, bar));
    // WM_COPYDATA arriva con SendMessage: GetMessageW lo esegue dentro di sé e non torna al ciclo, che
    // disegnerebbe solo al prossimo messaggio (la scheda già aperta con la voce scelta restava ferma
    // finché il mouse non si muoveva). Un messaggio vuoto lo fa tornare
    PostMessageW(A.hwnd, WM_NULL, 0, 0);
    return 1;
}

// Lo stato di una finestra, sul thread che la fa vivere (base.h, ZF_WIN): l'elenco intero dei
// puntatori thread_local dei moduli di [z]f, qui e solo qui (quelli del motore: coreStateNew,
// core/stato.cpp). Con le parentesi: i campi senza inizializzatore (le misure del layout in App)
// partono da zero come quando erano statici, anche se arrivano messaggi (WM_NCHITTEST) prima del
// primo layout
static void winStateNew() {
    t_app = new App();
    tableWinInit(kCols, *t_app); // larghezze e colonne della prima volta; impostazioni.txt le cambia dopo
    t_ui = t_app; // la base UiState di App: lo stato che il motore legge con UI (core/ui.h)
    coreStateNew();
    t_cb = new CrumbBar();
    t_dd = new DragState();
    t_gt = new GotoPanel();
    t_mq = new Marquee();
    t_op = new OptionsPanel();
    t_pv = new Preview();
    t_pm = new ProfileMenu();
    t_uh = new UndoState();
    t_sm = new std::vector<SmThread>();
    t_favPending = new std::vector<FavPending>();
    t_favOpenedInReconnect = new std::vector<std::wstring>();
    t_netReconnect = new std::wstring();
    t_paneAfter = new std::vector<std::function<void()>>();
    t_pf = new Profiles();
    t_th = new Thumbs();
    t_dsw = new DsPending();
    t_fd = new FileDialogs();
}

// La finestra ha finito, dopo il suo ciclo dei messaggi, e il processo resta per le altre: quello
// che è suo si libera (DESIGN §7). Prima ciò che tiene qualcosa fuori dalla memoria della
// finestra: gli osservatori (tengono aperte le cartelle), le richieste nelle code del processo, le
// texture dei riquadri, poi il motore (coreStateFree: code delle icone, oggetti GDI, device e il suo
// stato), i thread del menu della shell, OLE; poi lo stato di [z]f. I messaggi rimasti in coda li ha liberati WM_DESTROY (workDrain)
static void winStateFree() {
    double t0 = nowMs();
    stopWatch();
    previewWatchPath(std::wstring(), false);
    panesWatchStop(); // anche quelli dei riquadri non attivi
    thumbsWindowClosed();
    bgQueuesClosed();
    if (FD.hook) { UnhookWinEvent(FD.hook); FD.hook = nullptr; }
    panesFree();
    coreStateFree();
    shellMenusClose(); // dopo coreStateFree, che mette WinLive::closed: un WM_QUIT perso, smThread lo capisce da closed
    oleDone();
    stateDelete(t_app);
    t_ui = nullptr; // era dentro App
    stateDelete(t_cb);
    stateDelete(t_dd);
    stateDelete(t_gt);
    stateDelete(t_mq);
    stateDelete(t_op);
    stateDelete(t_pv);
    stateDelete(t_pm);
    stateDelete(t_uh);
    stateDelete(t_sm);
    stateDelete(t_favPending);
    stateDelete(t_favOpenedInReconnect);
    stateDelete(t_netReconnect);
    stateDelete(t_paneAfter);
    stateDelete(t_pf);
    stateDelete(t_th);
    stateDelete(t_dsw);
    stateDelete(t_fd);
    hitchLog("finestra chiusa: liberata", 0, nowMs() - t0); // device e stato compresi
}

// --- le finestre del processo -----------------------------------------------------------------
// La prima finestra vive sul thread principale, le altre ("Nuova finestra", un profilo in una
// finestra nuova, una cartella da fuori con finestre_separate, le altre dopo un aggiornamento)
// ognuna sul suo thread, con il suo ciclo dei messaggi (DESIGN §7). Il processo
// finisce con l'ultima: il thread principale, chiusa la sua, aspetta le altre e poi salva i file
// in coda una volta sola (wWinMain).
static volatile LONG g_winCount = 0;  // finestre vive o in partenza; si conta prima di creare il thread
// Le stesse, finché non comincia la loro chiusura (WM_DESTROY, winsClosing): l'ultima che chiude
// libera il mutex dell'istanza. Non g_winCount, che scende a fine thread: due finestre che
// chiudono insieme non lo vedrebbero mai a 1, e chi avvia [z]f aspetterebbe FWD_WAIT per niente
static volatile LONG g_winsOpen = 0;
static HANDLE g_winsGone = nullptr;   // evento: l'ultima finestra ha finito
static HINSTANCE g_inst = nullptr;
static float g_sysScale = 1;          // scala del sistema, per la misura della finestra prima di conoscerne lo schermo
// L'elenco delle finestre vive (g_wins, winsEach), le impostazioni mandate alle altre (winsShare) e il
// posto di una finestra (placeParse, winPlaceSet) sono del motore: core/windows.cpp

// Una finestra comincia a chiudere (WM_DESTROY, una volta): true se è l'ultima del processo, e
// nessun'altra sta partendo
static bool winsClosing() { return InterlockedDecrement(&g_winsOpen) == 0; }

// Le finestre chiuse dall'utente che aspettano la fine di un'operazione sui file (closeDeferred): sono
// ancora in g_winsOpen, ma per schede.txt la sessione è finita con l'ultima che si vedeva
static volatile LONG g_winsHidden = 0;
static void winHidden(bool on) {
    if (on) InterlockedIncrement(&g_winsHidden); else InterlockedDecrement(&g_winsHidden);
    sessionHidden(on);
}
// Dopo winsClosing (e winHidden(false) di una finestra che era nascosta): nessuna finestra visibile resta
static bool winsShownLast() { return InterlockedCompareExchange(&g_winsOpen, 0, 0) - InterlockedCompareExchange(&g_winsHidden, 0, 0) <= 0; }

// Una finestra in più che non parte: l'avviso nella finestra che l'ha chiesta (startFailed). e 0:
// nessun codice di Windows
static void winStartFailed(const WinStart& s, DWORD e, const wchar_t* fail) {
    hitchLog("finestra nuova: non parte", e, 0);
    if (!s.opener) return;
    workPost<WM_APP_STARTFAIL>(s.opener, new ProcStart{ s.opener, std::wstring(), std::wstring(), fail }, e);
}

static int menuWinRun(WinStart& s); // launcher.cpp: la finestra del menu del launcher, dalla creazione alla scelta
static int winRun(WinStart& s) {
    if (s.menu) return menuWinRun(s);
    winStateNew();
    A.startOptions = s.options;
    A.startNotice = s.notice;
    A.restartPid = s.restartPid;
    A.startLines = std::move(s.lines);
    A.startProfile = s.profile;
    A.mainInstance = s.mainInstance;
    A.stMain = winAgeMs();
    if (s.first) A.themeStartMs = g_themeStartMs; // F12: il tema prima della finestra (themeStart)
    A.inst = g_inst;

    // Senza cartella si va nella cartella utente; la finestra principale (o una che si riapre dopo un
    // aggiornamento, o una aperta con un profilo) prima guarda se ci sono schede da riaprire: lo dice
    // il thread veloce dell'avvio appena ha letto le impostazioni (WM_APP_START), meno di un
    // millisecondo dopo
    std::wstring start = s.start;
    bool deferStart = start.empty() && !s.thisPc && (A.mainInstance || A.restartPid || !A.startLines.empty() || !A.startProfile.empty());
    if (start.empty() && !s.thisPc) {
        wchar_t buf[MAX_PATH];
        DWORD n = GetEnvironmentVariableW(L"USERPROFILE", buf, MAX_PATH);
        start = (n && n < MAX_PATH) ? buf : L"C:\\";
    }

    A.hwnd = CreateWindowExW(0, ZF_ID, L"[z]f", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                             (int)(ui::WINDOW_W * g_sysScale), (int)(ui::WINDOW_H * g_sysScale), nullptr, nullptr, g_inst, nullptr);
    if (!A.hwnd) {
        DWORD e = GetLastError();
        if (!s.first) winStartFailed(s, e ? e : ERROR_GEN_FAILURE, L"Impossibile aprire una nuova finestra");
        if (winsClosing()) sessionAbandon(); // senza finestra niente WM_DESTROY; il mutex, se era l'ultima, lo chiude wWinMain
        return 1;
    }
    // Un'impostazione cambiata in un'altra finestra può non essere ancora in impostazioni.txt: quelle
    // cambiate finora valgono sopra il file, come se arrivassero da un'altra finestra. Con lo stesso
    // lock dell'ingresso in g_wins: un cambio arriva o da qui o con il suo messaggio
    EnterCriticalSection(&g_winsLock);
    g_wins.push_back(WinEntry{ A.hwnd, WIN_LIVE });
    // Un riavvio cominciato prima che entrasse in g_wins non le ha mandato il messaggio: se lo manda
    // da sé. Dopo l'ingresso, con il lock: un riavvio che comincia ora la trova in g_wins
    if (InterlockedCompareExchange(&g_restartAll, 0, 0)) PostMessageW(A.hwnd, g_msgRestart, 0, 0);
    if (!g_setShared.empty()) workPost<WM_APP_SETTINGS>(A.hwnd, new std::string(g_setShared), (WPARAM)g_setSeq);
    LeaveCriticalSection(&g_winsLock);
    SetWindowPos(A.hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); // cornice di [z]f
    // Ogni finestra del processo principale riceve le cartelle aperte da fuori (findMainInstance). Il
    // mutex non può chiudersi intanto: questa finestra conta già in g_winsOpen
    if (g_instanceMutex) SetPropW(A.hwnd, kInstanceProp, (HANDLE)1);
    if (s.placeState >= 0) { // si riapre dov'era (la posizione "normale"; ingrandita o ridotta si mostra dopo)
        WINDOWPLACEMENT wp = {};
        wp.length = sizeof(wp);
        wp.showCmd = SW_HIDE;
        wp.rcNormalPosition = s.place;
        SetWindowPlacement(A.hwnd, &wp);
    }
    // Prima il segno, poi la cornice: se un'altra finestra cambia tema in mezzo, questa ha il segno
    // vecchio e il suo themeApply rifà la cornice; al contrario la cornice resterebbe quella vecchia
    A.themeLight = g_themeLight != 0;
    themeWindow(A.hwnd);
    A.viewWnd = createView(A.hwnd);
    if (s.first) { // l'avvio grafico ibrido o solo GPU è della prima finestra
        InterlockedExchangePointer(&g_mainHwnd, A.hwnd);
        if (InterlockedCompareExchange(&g_hwDone, 0, 0)) PostMessageW(A.hwnd, WM_APP_GPU, 0, 0);
    }
    A.scale = pGetDpiForWindow ? pGetDpiForWindow(A.hwnd) / 96.0f : g_sysScale;

    // Prima lettura (cartella e barra laterale) in parallelo con l'inizializzazione della GPU
    if (deferStart) { A.startDeferred = true; A.startDefault = start; InterlockedExchange(&WIN_LIVE->starting, 1); }
    else navigate(start, 0, s.select);
    sideStartFast();

    // La finestra compare subito (sfondo del tema); il contenuto arriva quando D3D è pronto.
    // L'animazione di apertura di Windows copre buona parte dell'attesa del driver. Compare senza
    // attivarsi e si attiva dopo il primo frame (winShowFirst, core/avvio.cpp)
    int show = s.show;
    if (s.placeState >= 0) // dopo un aggiornamento, un crash, un profilo: com'era, e in primo piano solo quella che lo era
        show = s.placeState == 1 ? (s.placeActive ? SW_SHOWMAXIMIZED : SW_MAXIMIZE) : s.placeState == 2 ? SW_SHOWMINNOACTIVE
             : s.placeActive ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE;
    else if (s.behind) show = SW_SHOWNOACTIVATE; // un posto illeggibile (scritto a mano) non la porta davanti
    HWND fgBefore = GetForegroundWindow();
    winShowFirst(A.hwnd, show);
    // Per il registro della prova: loopStep la rimette a false quando attiva la finestra
    bool activateLater = A.activateLater;
    // Le altre finestre di un profilo, un riavvio o un crash compaiono sotto la precedente, e quella
    // in primo piano resta davanti, anche se una si ingrandisce
    winPutBehind(s.behind, fgBefore);
    UpdateWindow(A.hwnd);
    A.stWindow = winAgeMs();

    bool ok = winGfxStart(s.first);
    if (!ok) gfxRelease(G);
    if (s.first && g_hwTh) { CloseHandle(g_hwTh); g_hwTh = nullptr; }
    if (!ok) {
        if (s.first) MessageBoxW(A.hwnd, L"Impossibile inizializzare Direct3D 11.", L"[z]f", MB_ICONERROR);
        else { winStartFailed(s, 0, L"Impossibile aprire una nuova finestra: Direct3D 11 non parte"); DestroyWindow(A.hwnd); }
        return 1;
    }
    A.stGfx = winAgeMs();
    // La finestra è partita: da qui è in schede.txt (prima, una che non parte lascerebbe un falso crash)
    A.sessionOn = true;
    sessionTouch();
    sessionReopenArm(); // aperta mentre il file dice "riaperto=" (dopo un crash)
    fontCreate(A.scale);
    if (s.first) iconInit(); // una volta per processo, prima di iconSetScaled: inizializza il lock
    iconSetScaled();
    A.stFont = winAgeMs();
    RECT rc;
    GetClientRect(A.hwnd, &rc);
    gfxResize(rc.right, rc.bottom);
    // Disegna subito sul device definitivo (una finestra in più, o solo GPU): il primo Present su
    // una swapchain nuova costa al driver 15–30 ms, circa una volta su due (finestre-prova.py giri,
    // 4/12). Un frame del solo fondo presentato qui non lo nasconde: la cartella è già letta e il
    // costo si sposta soltanto. Il registro lo chiama col suo nome
    if (A.switched && !G.d->isWarp) A.firstGpuPresent = true;

    // Breve attesa delle prime letture, così il primo frame mostra già file e barra laterale
    firstWait([&] { return A.cur && A.sideFastDone; }, { WM_APP_LISTING, WM_APP_START, WM_APP_SIDEBAR });

    double probeIconsFrom = 0;          // --prova-avvio: si aspettano le prime icone da qui
    // --prova-avvio, dopo le icone: frame disegnati di seguito sulla stessa schermata, per il tempo
    // CPU di un frame (A.frameMs) a regime, senza schermo né F12 (prove/avvio-confronto.sh). Solo
    // sul renderer definitivo (nell'ibrido dopo il passaggio alla GPU: i frame di WARP e il passaggio
    // non sono il regime) e solo i frame disegnati davvero (g_frame: render() può uscire subito, con
    // la finestra ridotta a icona); senza GPU o senza frame si chiude dopo ui::PROBE_FRAME_WAIT
    const size_t kProbeFrames = 120;
    std::vector<double> probeFrames;
    double probeFramesFrom = 0;          // la serie (o l'attesa della GPU) è cominciata qui
    for (;;) {
        bool drew = false;
        if (!loopStep(&drew)) break;
        if (drew && probeFramesFrom > 0 && (A.switched || g_gpuPref == GPU_WARP)) probeFrames.push_back(A.frameMs);
        if (!A.sideStarted && A.firstFrameDone) { // dopo il primo frame (loopStep l'ha già attivata): nomi delle unità, spazio libero
            if (s.probe) { // --prova-avvio: i tempi nel registro, poi si chiude
                hitchLog("prova avvio: contenuto", activateLater, A.startupMs);
                hitchLog("prova avvio: primo fuoco", GetForegroundWindow() == A.hwnd, A.stActivate);
                probeIconsFrom = nowMs(); // si chiude quando arriva la prima icona vera (qui sotto)
                SetTimer(A.hwnd, 16, (UINT)ui::PROBE_ICON_WAIT, nullptr); // sveglia il ciclo se le icone non arrivano
            }
            if (!s.first) hitchLog("finestra nuova: contenuto", 0, A.startupMs); // dalla partenza del suo thread
            A.sideStarted = true;
            if (A.startOptions) { A.startOptions = false; optionsOpen(); } // dal menu del launcher
            if (!A.startNotice.empty()) { notice(A.startNotice, false); A.startNotice.clear(); }
            winIconSet();
            sideLoad();
            dropRegister(); // OLE per ricevere i file trascinati: dopo il primo frame, non all'avvio
            dirSizeQueueCurrent(); // dimensioni delle cartelle: il disco serve prima alla lista
            linksQueueCurrent();   // destinazioni dei collegamenti, per lo stesso motivo
            fdStart();             // dialoghi Apri e Salva
            if (s.first) updStartup(); // aggiornamento, del processo: pulizia della versione precedente, primo controllo più tardi
        }
        // Dopo un aggiornamento o un crash, le altre finestre: dopo il primo frame di questa e il suo passaggio
        // alla GPU (o la GPU che non parte). Prima, ognuna aspettava il driver che questa stava
        // caricando: 171–174 ms al contenuto invece dei 30 di un Ctrl+N
        // Ridotta a icona questa non disegna (area 0×0) e il primo frame non arriverebbe: subito
        if (!A.restartRest.empty() && ((A.sideStarted
            && (A.switched || g_gpuPref == GPU_WARP || (InterlockedCompareExchange(&g_hwDone, 0, 0) && !g_hwOk)))
            || IsIconic(A.hwnd)))
            restartOpenRest();
        // --prova-avvio: quando compare la prima icona vera al posto dei segnaposto (dall'avvio del processo)
        if (probeIconsFrom > 0 && (I.firstAt > 0 || nowMs() - probeIconsFrom >= (UINT)ui::PROBE_ICON_WAIT)) {
            hitchLog("prova avvio: icone", I.firstAt > 0, I.firstAt);
            hitchLog("prova avvio: icona fin.", sysMetric(SM_CXICON), A.iconMs); // winIconSet, codice = misura grande
            probeIconsFrom = 0;
            probeFrames.reserve(kProbeFrames);
            probeFramesFrom = nowMs();
        }
        if (probeFramesFrom > 0) { // il timer 16 sveglia il ciclo anche se non si disegna
            size_t n = probeFrames.size();
            // Ridotta a icona non c'è niente da misurare, e render() che esce prima del vsync
            // farebbe girare il ciclo a vuoto (provato: 4,3 s di CPU in 6 s): si chiude subito
            if (n >= kProbeFrames || nowMs() - probeFramesFrom >= ui::PROBE_FRAME_WAIT || IsIconic(A.hwnd)) {
                if (n) { // mediana e 90%; il codice è il numero di frame
                    hitchLog("prova avvio: frame", (unsigned)n, probeQuantile(probeFrames, 50));
                    hitchLog("prova avvio: frame 90%", (unsigned)n, probeQuantile(probeFrames, 90));
                }
                probeFramesFrom = 0;
                PostMessageW(A.hwnd, WM_CLOSE, 0, 0);
            } else if (A.switched || g_gpuPref == GPU_WARP) {
                A.dirty = true; // un frame dopo l'altro, al ritmo del vsync
            }
        }
    }
    return 0;
}

// Una finestra ha finito (o non è partita): l'ultima sveglia il thread principale
static void winEnded() {
    if (!InterlockedDecrement(&g_winCount)) SetEvent(g_winsGone);
}

static DWORD WINAPI winThread(void* p) {
    WinStart* s = (WinStart*)p;
    t_winBorn = processAgeMs();
    winRun(*s);
    delete s;
    winStateFree(); // anche se è l'ultima: il processo finisce sul thread principale, non qui
    winEnded();
    return 0;
}

// Una finestra in più che si apre (la prima: wWinMain): si conta prima del thread, così il processo
// non può finire, né liberare il mutex dell'istanza, tra la richiesta e la partenza
static void winCount() {
    InterlockedIncrement(&g_winCount);
    InterlockedIncrement(&g_winsOpen);
}

// Un thread con la sua finestra, nello stesso processo, chiesto da questa finestra
static void winLaunch(WinStart* s) {
    s->opener = A.hwnd;
    winCount();
    HANDLE h = CreateThread(nullptr, 0, winThread, s, 0, nullptr);
    if (h) { CloseHandle(h); return; }
    DWORD e = GetLastError();
    delete s;
    winsClosing();
    winEnded();
    startFailed(L"Impossibile aprire una nuova finestra", std::wstring(), e ? e : ERROR_GEN_FAILURE);
}

// "Nuova finestra" (path vuoto: la cartella utente) o una cartella aperta da fuori con
// finestre_separate (con la voce da selezionare). place: dove metterla (una scheda lasciata fuori dalla
// finestra, tabdrag.cpp), davanti alle altre; nullptr: dove la mette Windows
static void winOpenNew(const std::wstring& path, const std::wstring& select, const RECT* place, bool thisPc, bool options) {
    WinStart* s = new WinStart;
    s->options = options;
    s->start = path;
    s->select = select;
    s->thisPc = thisPc;
    if (place) {
        s->place = *place;
        s->placeState = 0;
        s->placeActive = 1;
    }
    winLaunch(s);
}

// Dopo un aggiornamento, un crash, con riapri_schede o con un profilo: le altre finestre, ognuna al suo
// posto e con le sue schede (A.restartRest, da onStartTabs, che le ha trovate dopo le righe
// "finestra=" di riavvio-<pid>.txt, schede.txt o delle righe di un profilo).
// Le apre il ciclo di winRun quando questa ha il suo frame e il suo device definitivo. Una alla volta:
// la prossima ha le righe delle altre e le apre lei sotto di sé, così l'ordine dall'alto in basso è
// quello del file (aperte tutte da qui, ognuna dal suo thread, starebbero in un ordine a caso)
static void restartOpenRest() {
    if (A.restartRest.empty()) return;
    RestartRest& r = A.restartRest[0];
    WinStart* s = new WinStart;
    placeParse(r.place.c_str(), *s);
    if (!s->placeActive) s->behind = A.hwnd; // dopo un aggiornamento quella che era in primo piano torna davanti
    s->lines = std::move(r.lines);
    for (size_t k = 1; k < A.restartRest.size(); k++) {
        s->lines.push_back(L"finestra=" + A.restartRest[k].place);
        s->lines.insert(s->lines.end(), A.restartRest[k].lines.begin(), A.restartRest[k].lines.end());
    }
    A.restartRest.clear();
    winLaunch(s);
}

// Una finestra di un profilo (profiles.cpp): al suo posto (vuoto o illeggibile: dove la mette
// Windows), con le righe del profilo come le schede da riaprire; behind: sotto questa, senza
// attivarsi (nullptr: davanti alle altre)
static void winOpenPlaced(const std::wstring& place, std::vector<std::wstring> lines, HWND behind) {
    WinStart* s = new WinStart;
    if (placeParse(place.c_str(), *s)) s->placeActive = behind ? 0 : 1;
    else s->placeState = -1;
    s->behind = behind;
    s->lines = std::move(lines);
    winLaunch(s);
}

// --- i richiami della GPU del motore (core/hybrid.cpp) -------------------------------------------
// Durante il nostro trascinamento, o sopra di noi quello di un altro, il passaggio alla GPU aspetta
static bool appBusy() { return DD.own || DD.over; }

// La finestra è su un device nuovo (glifi e icone li ha già sistemati il motore): la texture
// dell'anteprima, quelle dei riquadri non attivi e le miniature tornano dalle copie in RAM
static void appDeviceChanged(Gfx&, bool) {
    previewUpload();
    panesDeviceChanged();
    thumbsDeviceChanged();
}

#ifndef ZF_NO_MAIN // prove\tabella-misura.cpp compila [z]f intero, con il suo main
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    SetUnhandledExceptionFilter(crashFilter);
    t_winBorn = 0; // la prima finestra misura dalla creazione del processo

    // Argomenti già preparati dal runtime C: niente CommandLineToArgvW, che caricherebbe
    // shell32.dll all'avvio (con MSVC si carica solo quando serve, sul thread delle icone)
    WinStart s;
    s.first = true;
    bool newWindow = false, principal = false, menuOnly = false, iconOnly = false;
    int menuX = 0, menuY = 0;
    wchar_t** argv = __wargv;
    int argc = __argc;
    for (int i = 1; argv && i < argc; i++) {
        // Del launcher (launcher.cpp): --menu=x,y è il menu dei preferiti a (x, y) dello schermo; --opzioni
        // e --avviso=<testo> sono un avvio normale con le opzioni aperte, o con un avviso. Né l'uno né gli
        // altri sono un percorso da aprire. --icona è il processo con la sola icona nell'area di notifica
        if (!wcscmp(argv[i], L"--icona")) { iconOnly = true; continue; }
        if (!wcsncmp(argv[i], L"--menu=", 7)) {
            wchar_t* e = nullptr;
            menuX = (int)wcstol(argv[i] + 7, &e, 10);
            menuY = e && *e == L',' ? (int)wcstol(e + 1, nullptr, 10) : 0;
            menuOnly = true;
            continue;
        }
        if (!wcscmp(argv[i], L"--opzioni")) { s.options = true; continue; }
        if (!wcsncmp(argv[i], L"--avviso=", 9)) { s.notice = argv[i] + 9; continue; }
        // --predefinito=si|no: [z]f al posto di Explorer (o ripristino), poi esce
        if (!wcscmp(argv[i], L"--predefinito=si") || !wcscmp(argv[i], L"--predefinito=no"))
            return setDefault(argv[i][14] == L's') ? 0 : 1;
        if (!wcscmp(argv[i], L"--gpu=hw")) g_gpuPref = GPU_HW;
        else if (!wcscmp(argv[i], L"--gpu=warp")) g_gpuPref = GPU_WARP;
        else if (!wcscmp(argv[i], L"--prova-avvio")) s.probe = true; // prove\avvio.bat
        else if (!wcsncmp(argv[i], L"--riavvio=", 10)) s.restartPid = (DWORD)wcstoul(argv[i] + 10, nullptr, 10);
        else if (!wcscmp(argv[i], L"--principale")) principal = true; // il processo principale che si riapre
        else if (!wcsncmp(argv[i], L"--profilo=", 10)) s.profile = argv[i] + 10; // profiles.cpp, profileFind
        else if (!wcsncmp(argv[i], L"--finestra=", 11)) placeParse(argv[i] + 11, s);
        else if (!wcsncmp(argv[i], L"--aggiorna-da=", 14)) U.base = argv[i] + 14; // prova: server locale invece di GitHub
        if (argv[i][0] == L'-' && argv[i][1] == L'-') newWindow = true; // --new-window, --gpu=..., prove
        else resolveStartArg(argv[i], s.start, s.select);
    }
    g_msgMenu = RegisterWindowMessageW(ZF_ID L".menu");
    g_msgLaunch = RegisterWindowMessageW(ZF_ID L".launcher");
    g_msgIconQuit = RegisterWindowMessageW(ZF_ID L".icona-chiudi");
    // Il processo dell'icona prima di tutto il resto: niente tema, Direct3D, thread di lavoro, cache
    if (iconOnly) return iconRun(inst);
    // Un [z]f acceso fa lui il menu o le opzioni (una finestra in più nel suo processo): qui si chiede e
    // si esce, prima di creare finestre o D3D. Spento, il menu è questo processo, con WARP; le opzioni un
    // avvio normale
    if (menuOnly || s.options) {
        bool sent = menuOnly ? launcherPostMsg(g_msgMenu, 0, MAKELPARAM((WORD)menuX, (WORD)menuY))
                             : launcherPostMsg(g_msgLaunch, LA_OPTIONS, 0);
        if (sent) return 0;
    }
    if (menuOnly) {
        g_gpuPref = GPU_WARP; // un menu piccolo: nessun driver da caricare
        s.menu = s.menuOnly = true;
        s.menuX = menuX;
        s.menuY = menuY;
        s.menuT0 = 0; // il processo: winAgeMs
        newWindow = true;
    }
    Forward fwd = newWindow ? FWD_NONE : forwardToRunning(s.start, s.select);
    if (fwd == FWD_DONE) return 0;
    // d3d11.dll a caricamento ritardato: qui, che si apre una finestra (il processo dell'icona e quello
    // che consegna la cartella sono già usciti)
    d3dPreloadStart();
    if (fwd == FWD_NEW) newWindow = true; // risposta 2 di una versione di prima: un processo a sé
    // La prima finestra del processo principale è la principale (schede.txt, aggiornamenti). Il
    // processo principale che si riapre dopo un aggiornamento (--principale) tiene anche il mutex,
    // così chi avvia [z]f dopo lo trova (forwardToRunning)
    s.mainInstance = !newWindow || principal;
    g_sessionProc = s.mainInstance ? 1 : 0; // le sue finestre in schede.txt mentre si lavora (tabs.cpp)
    if (principal) g_instanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-istanza");
    g_msgSeparate = RegisterWindowMessageW(ZF_ID L".finestre-separate");

    hitchLog("--- avvio", GetCurrentProcessId(), 0);
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    initPunctRank();
    enableDpiAwareness();
    pGetDpiForWindow = (PFN_GetDpiForWindow)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");

    // Solo GPU: il driver si carica subito, in parallelo con la creazione della finestra.
    // In modalità ibrida invece si parte DOPO WARP: caricare le DLL del driver tiene occupato
    // il loader lock di Windows e bloccherebbe il caricamento di WARP (misurato: 25 → 98 ms).
    if (g_gpuPref != GPU_WARP && g_gpuPref != GPU_HYBRID) g_hwTh = hwStart();

    // Il tema prima della finestra, così il fondo che compare subito è già quello giusto. Si parte da
    // "Come Windows" (predefinito): un tema scelto a mano arriva con impostazioni.txt (onSideLoaded),
    // prima del primo frame di D3D
    themeStart();
    winClassRegister(inst); // con la finestra figlia della swapchain (core/hybrid.cpp)
    launcherRegister(inst);
    g_inst = inst;

    HDC sdc = GetDC(nullptr);
    g_sysScale = GetDeviceCaps(sdc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, sdc);
    saveInit();
    winsInit();
    g_winsGone = CreateEventW(nullptr, TRUE, FALSE, nullptr);

    s.show = startShow();

    winCount();
    int ret = winRun(s);
    // Le altre finestre del processo: questa libera il suo stato (con l'ultima no: il processo
    // finisce) e si aspetta che finiscano, rispondendo ai messaggi che possono ancora arrivare a
    // questo thread
    if (InterlockedDecrement(&g_winCount)) {
        winStateFree();
        for (;;) {
            DWORD w = MsgWaitForMultipleObjects(1, &g_winsGone, FALSE, INFINITE, QS_ALLINPUT);
            if (w != WAIT_OBJECT_0 + 1) break;
            MSG m;
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        }
    }
    bool restart = restartQueue(); // le finestre da riaprire dopo un aggiornamento, in riavvio-<pid>.txt
    saveFlush();
    logFlush();
    // Di solito l'ha già chiuso l'ultima finestra (WM_DESTROY); qui se nessuna è arrivata a chiudersi
    if (g_instanceMutex) { CloseHandle(g_instanceMutex); g_instanceMutex = nullptr; }
    if (restart) restartLaunch(); // dopo saveFlush: le schede sono già in riavvio-<pid>.txt
    return ret;
}
#endif
