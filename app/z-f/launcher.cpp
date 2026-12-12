// [z]f — il launcher: il menu dei preferiti dell'icona nell'area di notifica, in una finestra sua
// (DESIGN §7, "Launcher"). La finestra è un popup senza cornice che disegna solo il pannello C_MENU
// (drawMenu, lo stesso del menu contestuale), sul suo thread come le altre finestre del processo
// (main.cpp). Si apre in due modi: in un [z]f acceso con un messaggio registrato (g_msgMenu, che
// l'icona manda alla finestra del processo principale), o in un processo nuovo che parte solo per il
// menu (--menu=x,y, con WARP, senza altre finestre: wWinMain). La scelta si esegue a finestra chiusa,
// su questo thread: cartelle, nuova finestra e opzioni vanno a una finestra di un [z]f acceso, o a un
// [z]f normale avviato qui (il processo del menu non diventa il principale: parte con WARP, e il
// principale ha l'avvio grafico ibrido). Questo file sta dopo main.cpp: usa le sue finestre. In fondo,
// il processo dell'icona nell'area di notifica (--icona, iconRun), che apre il menu in uno di questi due modi.

static const wchar_t kMenuClass[] = ZF_ID L"-menu";
static const wchar_t kIconClass[] = ZF_ID L"-icona"; // la finestra del processo dell'icona (--icona)

// Un menu per volta nel processo: l'icona premuta mentre il menu è aperto lo chiude (il clic fuori lo
// prende il menu), non ne apre un secondo
static volatile LONG g_menuLive = 0;

// Cosa si è scelto, da eseguire a finestra chiusa (launcherAct)
enum { LCH_NONE, LCH_FOLDER, LCH_FILE, LCH_NEW, LCH_OPTIONS, LCH_QUIT };
struct LaunchChoice { int kind = LCH_NONE; std::wstring path; };
static thread_local LaunchChoice t_choice;

// --- le voci -----------------------------------------------------------------------------------

// I preferiti nell'ordine della barra laterale, con l'icona e il nome che hanno lì (un file con la sua
// icona, una cartella la cartella), poi le voci fisse. Il testo vive in PopupMenu::labels, il percorso
// in PopupMenu::paths (stesso indice delle voci). La scorciatoia non si mostra: qui non vale
static void launcherBuild() {
    PopupMenu& m = A.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    m.vals.clear();
    m.kind = MENU_LAUNCHER;
    m.target = -1;
    m.hot = -1;
    m.background = false;
    m.screenPt = POINT{};
    auto add = [&](const wchar_t* label, int id, int icon, const std::wstring& path) {
        menuAdd(label, id, true, L"");
        m.items.back().icon = icon;
        m.paths.resize(m.items.size()); // i separatori non hanno percorso, ma tengono il posto
        m.paths.back() = path;
    };
    for (const SideItem& f : A.favs) {
        m.labels.push_back(f.label.empty() ? folderTitle(f.path) : f.label);
        add(m.labels.back().c_str(), M_LAUNCH_FAV, f.file ? 4 : 1, f.path);
    }
    menuSep();
    add(L"Nuova finestra", M_LAUNCH_NEW, 0, L"");
    add(L"Opzioni\x2026", M_LAUNCH_OPTIONS, 0, L"");
    menuSep();
    add(L"Chiudi", M_LAUNCH_QUIT, 0, L"");
}

// La voce i è stata scelta (clic, Invio): si ricorda cosa e il menu si chiude. Il resto (aprire la
// cartella, il file) lo fa launcherAct, a finestra chiusa
static void launcherExec(int i) {
    PopupMenu& m = A.menu;
    LaunchChoice& c = t_choice;
    switch (m.items[i].id) {
    case M_LAUNCH_FAV:
        c.path = m.paths[i];
        // Un file con la sua app; uno zip, come la barra laterale (favPlain), si apre come una cartella
        c.kind = m.items[i].icon == 4 && !zipNameEnd(c.path, c.path.size()) ? LCH_FILE : LCH_FOLDER;
        break;
    case M_LAUNCH_NEW:     c.kind = LCH_NEW; break;
    case M_LAUNCH_OPTIONS: c.kind = LCH_OPTIONS; break;
    case M_LAUNCH_QUIT:    c.kind = LCH_QUIT; break;
    default: return;
    }
    menuClose();
}

// --- la scelta ---------------------------------------------------------------------------------

static std::wstring quoteArg(const std::wstring& p) { // i backslash finali si raddoppiano: D:\ non chiude le virgolette
    size_t n = 0;
    while (n < p.size() && p[p.size() - 1 - n] == L'\\') n++;
    return L"\"" + p + std::wstring(n, L'\\') + L"\"";
}

// Un [z]f normale in un processo nuovo (args: la riga di comando dopo l'exe, già con le virgolette): per
// quando nessun [z]f è acceso. Parte come un avvio qualunque, quindi con l'avvio grafico ibrido e il
// suo mutex; il processo del menu intanto finisce. Con keep (l'icona, che ha appena ricevuto il clic)
// il nuovo processo può portarsi in primo piano e il suo handle resta a chi chiama, che lo chiude
static bool launcherSpawn(const std::wstring& args, HANDLE* keep = nullptr) {
    std::wstring exe = exePath();
    if (exe.empty()) { hitchLog("menu del launcher: percorso dell'exe non letto", GetLastError(), 0); return false; }
    std::wstring cmd = quoteArg(exe) + (args.empty() ? std::wstring() : L" " + args);
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        hitchLog("menu del launcher: [z]f non parte", GetLastError(), 0);
        return false;
    }
    CloseHandle(pi.hThread);
    if (keep) { AllowSetForegroundWindow(pi.dwProcessId); *keep = pi.hProcess; }
    else CloseHandle(pi.hProcess);
    return true;
}

// Un messaggio registrato del launcher a una finestra del processo principale; il suo processo può
// portarsi in primo piano (l'ultimo input è stato qui). false se non c'è o non risponde: chi chiama
// ripiega su un processo suo
static bool launcherPostMsg(UINT msg, WPARAM wp, LPARAM lp) {
    HWND w = findMainInstance();
    if (!w) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    AllowSetForegroundWindow(pid);
    return PostMessageW(w, msg, wp, lp) != 0;
}

// Un comando senza percorso (LA_*)
static bool launcherPost(int action) { return launcherPostMsg(g_msgLaunch, (WPARAM)action, 0); }

// Un comando arrivato a una finestra del processo principale (appWndProc): una finestra in più nel suo
// processo, come Ctrl+N; le opzioni la vogliono col pannello aperto
static void launcherCommand(int action) {
    if (action == LA_NEW) winOpenNew(std::wstring());
    else if (action == LA_OPTIONS) winOpenNew(std::wstring(), std::wstring(), nullptr, false, true);
}

// Un avviso (un file che non si apre) nella finestra più in alto di un [z]f acceso, o in quella del
// [z]f che parte per questo: mai un dialogo
static void launcherNotice(const std::wstring& text) {
    HWND w = findMainInstance();
    if (w && copyDataSendKind(w, ZF_COPYDATA_NOTICE, text) == 1) return; // la finestra si porta davanti da sé
    launcherSpawn(quoteArg(L"--avviso=" + text));
}

// La scelta, dopo la chiusura della finestra e sullo stesso thread (che non ha più niente da disegnare:
// può aspettare una rete lenta o la finestra che risponde)
static void launcherAct(LaunchChoice c) {
    if (c.kind == LCH_NONE) return;
    if (c.kind == LCH_QUIT) { iconStop(); return; } // toglie l'icona (fino al prossimo accesso); senza il processo dell'icona non c'è niente da togliere
    if (c.kind == LCH_NEW) { if (!launcherPost(LA_NEW)) launcherSpawn(std::wstring()); return; }
    if (c.kind == LCH_OPTIONS) { if (!launcherPost(LA_OPTIONS)) launcherSpawn(L"--opzioni"); return; }
    if (c.kind == LCH_FILE) { // come favOpenRun: un'occhiata al file, poi la shell
        sideNoDiskBox();
        DWORD a = GetFileAttributesW(longPath(c.path).c_str()), err = 0;
        if (a == INVALID_FILE_ATTRIBUTES) err = GetLastError();
        else if (!(a & FILE_ATTRIBUTE_DIRECTORY)) {
            // Se la shell non lo apre lo dice Windows da sé (e "annullato", un UAC rifiutato, non è un
            // errore): come favOpenRun, solo nel registro
            DWORD shellErr = shellOpenNow(c.path.c_str());
            if (shellErr) hitchLog("menu del launcher: la shell non apre il file", shellErr, 0);
        } else c.kind = LCH_FOLDER; // intanto è diventato una cartella: si apre come tale
        if (err) {
            wchar_t buf[512];
            _snwprintf(buf, 511, L"%s: %s (codice %lu)", errText(err, true), c.path.c_str(), (unsigned long)err);
            buf[511] = 0;
            launcherNotice(buf);
            return;
        }
        if (c.kind == LCH_FILE) return;
    }
    HWND w = findMainInstance(); // LCH_FOLDER
    if (w && copyDataSend(w, c.path, std::wstring()) == 1) return;
    launcherSpawn(quoteArg(c.path));
}

// --- la finestra -------------------------------------------------------------------------------

// Angoli arrotondati e niente bordo di Windows 11 (il contorno è quello del pannello, drawPanel); le
// altre versioni di Windows ignorano gli attributi
static void menuWinFrame(HWND hwnd) {
    HMODULE dwm = GetModuleHandleW(L"dwmapi.dll"); // già caricata da themeWindow
    typedef HRESULT(WINAPI * PFN)(HWND, DWORD, LPCVOID, DWORD);
    PFN set = dwm ? (PFN)GetProcAddress(dwm, "DwmSetWindowAttribute") : nullptr;
    if (!set) return;
    DWORD round = 2;           // DWMWA_WINDOW_CORNER_PREFERENCE = DWMWCP_ROUND
    set(hwnd, 33, &round, sizeof(round));
    DWORD none = 0xFFFFFFFE;   // DWMWA_BORDER_COLOR = DWMWA_COLOR_NONE
    set(hwnd, 34, &none, sizeof(none));
}

// Mouse, tastiera e messaggi della finestra del menu: il resto (i risultati dei thread, le impostazioni
// delle altre finestre) lo sanno già uiWndProc e appWndProc. Il mouse è catturato (WM_LBUTTONDOWN fuori dal menu lo
// chiude, come i menu di Windows), la tastiera è del menu mentre ha il fuoco
static LRESULT CALLBACK menuWinProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg >= WM_APP && msg <= WM_APP_LAST) { LRESULT r; return uiWndProc(hwnd, msg, wp, lp, &r) ? r : appWndProc(hwnd, msg, wp, lp); }
    PopupMenu& m = A.menu;
    switch (msg) {
    case WM_NCCALCSIZE:
        if (wp) return 0; // tutto client: il pannello riempie la finestra
        break;
    case WM_NCHITTEST:
        return HTCLIENT;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        A.dirty = true;
        return 0;
    }
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, IDC_ARROW));
        return TRUE;
    case WM_SIZE:
        if (A.viewWnd) MoveWindow(A.viewWnd, 0, 0, LOWORD(lp), HIWORD(lp), FALSE);
        gfxResize(LOWORD(lp), HIWORD(lp));
        A.dirty = true;
        return 0;
    case WM_MOUSEMOVE: {
        if (!m.open) return 0;
        int h = menuHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (h != m.hot) { m.hot = h; A.dirty = true; }
        return 0;
    }
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
        if (!m.open) return 0;
        if (!menuInside(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) menuClose(); // fuori: chiude e basta
        else if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK) m.pressed = true;
        return 0;
    // Gli altri tasti rilasciati e il menu di scelta rapida: a DefWindowProc, che con la finestra
    // catturata libera il mouse e manda WM_CONTEXTMENU, un clic fuori non chiuderebbe più il menu
    case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP: case WM_CONTEXTMENU:
        return 0;
    case WM_LBUTTONUP:
        if (m.open && m.pressed) {
            m.pressed = false;
            menuExec(menuHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (m.open && m.visible < (int)m.items.size()) { // scorre solo se le voci non stanno (tanti preferiti)
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            menuScroll(-wheelSteps((float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * ui::WHEEL_LINES));
            m.hot = menuHit(c.x, c.y);
        }
        return 0;
    case WM_KEYDOWN:
        if (m.open) menuKey(wp);
        return 0;
    case WM_ACTIVATE: // un'altra finestra davanti (Alt+Tab, un clic dove il mouse non è catturato)
        if (LOWORD(wp) == WA_INACTIVE) menuClose();
        return 0;
    case WM_KILLFOCUS:
        menuClose();
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        workDrain(hwnd, WM_APP_LISTING, WM_APP_LAST);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void launcherRegister(HINSTANCE inst) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS | CS_DROPSHADOW; // l'ombra di Windows intorno al pannello
    wc.lpfnWndProc = menuWinProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kMenuClass;
    RegisterClassExW(&wc);
}

// La finestra del menu, dalla creazione alla chiusura, sul thread che la chiama (winRun); poi la
// scelta. 0 se è vissuta, 1 se non è partita
static int menuWinRun(WinStart& s) {
    winStateNew();
    A.menuWin = true;
    A.inst = g_inst;
    A.hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, kMenuClass, L"[z]f", WS_POPUP | WS_CLIPCHILDREN,
                             s.menuX, s.menuY, 1, 1, nullptr, nullptr, g_inst, nullptr); // dove si clicca: lo schermo giusto, e la sua scala
    if (!A.hwnd) { hitchLog("menu del launcher: non parte (finestra)", GetLastError(), 0); InterlockedExchange(&g_menuLive, 0); return 1; }
    A.themeLight = g_themeLight != 0;
    themeWindow(A.hwnd);
    menuWinFrame(A.hwnd);
    A.viewWnd = createView(A.hwnd);
    A.scale = pGetDpiForWindow ? pGetDpiForWindow(A.hwnd) / 96.0f : g_sysScale;
    sideStartFast(); // i preferiti, su un thread, mentre parte la grafica
    bool ok = winGfxStart(s.first);
    if (s.first && g_hwTh) { CloseHandle(g_hwTh); g_hwTh = nullptr; }
    if (!ok) {
        hitchLog("menu del launcher: non parte (Direct3D)", 0, 0);
        gfxRelease(G);
        DestroyWindow(A.hwnd);
        InterlockedExchange(&g_menuLive, 0);
        return 1;
    }
    fontCreate(A.scale);
    if (s.first) iconInit(); // una volta per processo, prima di iconSetScaled
    iconSetScaled();
    // I preferiti letti (e il tema e il corpo del testo, che arrivano con loro): senza non si sa quante
    // voci sono. Come la prima finestra (winRun), solo i messaggi che servono, al massimo MENU_FAV_WAIT
    double tw = nowMs();
    MSG pm;
    while (!A.sideFastDone && nowMs() - tw < ui::MENU_FAV_WAIT) {
        if (PeekMessageW(&pm, nullptr, WM_APP_SIDEBAR, WM_APP_SIDEBAR, PM_REMOVE)) DispatchMessageW(&pm);
        else Sleep(0);
    }
    A.rowH = rowHeightNow(); // dopo i preferiti: il corpo del testo è quello delle impostazioni. layout() qui non gira
    launcherBuild();
    // Dentro l'area di lavoro dello schermo del clic: a destra e sotto se ci sta, se no dall'altra
    // parte del punto; le voci che non ci stanno scorrono (menuPlace, con le misure dello schermo)
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromPoint(POINT{ s.menuX, s.menuY }, MONITOR_DEFAULTTONEAREST), &mi);
    const RECT& work = mi.rcWork;
    int gw = G.w, gh = G.h;
    G.w = work.right - work.left;
    G.h = work.bottom - work.top;
    menuPlace(0, 0, false, nowMs());
    G.w = gw;
    G.h = gh;
    PopupMenu& m = A.menu;
    int w = (int)ceilf(m.w), h = (int)ceilf(m.h);
    m.w = (float)w;
    m.h = (float)h;
    m.x = m.y = 0;
    m.openedAt = -1e9; // senza l'entrata del pannello: è la finestra a comparire
    int left = s.menuX + w > work.right ? s.menuX - w : s.menuX;
    int top = s.menuY + h > work.bottom ? s.menuY - h : s.menuY;
    left = std::max((int)work.left, std::min(left, (int)work.right - w));
    top = std::max((int)work.top, std::min(top, (int)work.bottom - h));
    SetWindowPos(A.hwnd, HWND_TOPMOST, left, top, w, h, SWP_NOACTIVATE);
    m.open = true;
    A.dirty = true;
    render(); // il primo frame prima di mostrarla: niente lampo del fondo
    ShowWindow(A.hwnd, SW_SHOWNOACTIVATE);
    SetForegroundWindow(A.hwnd); // dopo il clic sull'icona: l'icona ha passato il diritto (AllowSetForegroundWindow)
    SetCapture(A.hwnd);
    hitchLog("menu del launcher: primo frame", s.menuOnly ? 0 : 1, s.menuOnly ? winAgeMs() : nowMs() - s.menuT0);
    A.dirty = true;
    while (loopStep(nullptr)) {}
    InterlockedExchange(&g_menuLive, 0);
    launcherAct(t_choice);
    return 0;
}

// Il menu in una finestra sua, in questo processo (da una finestra del processo principale, che ha
// ricevuto g_msgMenu)
static void winOpenMenu(int x, int y) {
    if (InterlockedCompareExchange(&g_menuLive, 1, 0)) return; // già aperto
    WinStart* s = new WinStart;
    s->menu = true;
    s->menuX = x;
    s->menuY = y;
    s->menuT0 = nowMs();
    InterlockedIncrement(&g_winCount); // il processo resta finché il menu non finisce, ma non conta tra le finestre di schede.txt (g_winsOpen)
    HANDLE h = CreateThread(nullptr, 0, winThread, s, 0, nullptr);
    if (h) { CloseHandle(h); return; }
    hitchLog("menu del launcher: non parte (thread)", GetLastError(), 0);
    delete s;
    InterlockedExchange(&g_menuLive, 0);
    winEnded();
}

// --- l'icona -----------------------------------------------------------------------------------

// Il processo che tiene l'icona nell'area di notifica (--icona, DESIGN §7, "Launcher"): una finestra nascosta e
// Shell_NotifyIcon, nient'altro. Niente tema, niente Direct3D, niente thread di lavoro, niente cache:
// sta acceso tutto il giorno. Non usa lo stato di una finestra (A, G…): chi lo usa è il menu, che è in
// un altro processo. Ce n'è uno solo (mutex Local\z-f-icona); la finestra è di primo livello (mai
// mostrata) e non "solo messaggi": FindWindow di "Chiudi" e il TaskbarCreated di Explorer non
// arrivano a una finestra solo messaggi
enum { ICON_CALLBACK = WM_APP + 1, ICON_ID = 1 };
static NOTIFYICONDATAW g_iconNid;
static UINT g_msgTaskbar = 0;        // "TaskbarCreated": Explorer si è riavviato e l'area di notifica è nuova
static HANDLE g_iconMenuProc = nullptr; // il processo di solo menu partito da qui, finché è vivo
static int g_iconTries = 0;          // tentativi di aggiungere l'icona non riusciti di fila (ICON_RETRY_MS)
enum { ICON_RETRY_TIMER = 1 };

// Dall'opzione "Icona di [z]f all'avvio di Windows" (integration.cpp, su un thread): accesa avvia l'icona
// subito, spenta la toglie. Entrambe aspettano che sia fatto (finestra comparsa, processo finito, al
// massimo ICON_WAIT_MS): l'opzione si libera solo dopo, così un secondo clic non trova il processo a
// metà (una finestra non ancora creata che "Chiudi" non vede, il mutex ancora tenuto da quello che esce)
static bool iconStart() {
    if (FindWindowW(kIconClass, nullptr)) return true; // già accesa
    if (!launcherSpawn(L"--icona")) return false;
    for (int t = 0; t < ui::ICON_WAIT_MS; t += 10) {
        if (FindWindowW(kIconClass, nullptr)) return true;
        Sleep(10);
    }
    return false; // intanto può ancora comparire; chi chiama lo dice
}

static void iconStop() {
    HWND ic = FindWindowW(kIconClass, nullptr);
    if (!ic) return;
    DWORD pid = 0;
    GetWindowThreadProcessId(ic, &pid);
    HANDLE p = pid ? OpenProcess(SYNCHRONIZE, FALSE, pid) : nullptr;
    PostMessageW(ic, g_msgIconQuit, 0, 0);
    if (p) { WaitForSingleObject(p, ui::ICON_WAIT_MS); CloseHandle(p); } // il mutex lo libera l'uscita del processo
}

// L'icona nell'area di notifica (e ancora, dopo un riavvio di Explorer). L'icona piccola dell'exe
// (app\z-f\z-f.rc) alla misura dello schermo; la versione 4 dà la posizione del clic sullo schermo. false se
// Windows non la prende (all'accesso l'area di notifica può non essere ancora pronta)
static bool iconAdd(HWND hwnd) {
    NOTIFYICONDATAW& n = g_iconNid;
    if (n.hIcon) DestroyIcon(n.hIcon);
    n = {};
    n.cbSize = sizeof(n);
    n.hWnd = hwnd;
    n.uID = ICON_ID;
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP;
    n.uCallbackMessage = ICON_CALLBACK;
    n.hIcon = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(ZF_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                GetSystemMetrics(SM_CYSMICON), 0);
    if (!n.hIcon) n.hIcon = LoadIconW(nullptr, IDI_APPLICATION); // condivisa: DestroyIcon non la tocca; meglio un'icona qualunque che un clic su uno spazio vuoto
    wcscpy(n.szTip, L"[z]f");
    // Un NIM_ADD andato in timeout può aver aggiunto l'icona lo stesso: NIM_MODIFY riesce solo se c'è
    if (!Shell_NotifyIconW(NIM_ADD, &n) && !Shell_NotifyIconW(NIM_MODIFY, &n)) {
        hitchLog("icona del launcher: non si aggiunge", GetLastError(), 0);
        return false;
    }
    n.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &n);
    return true;
}

// iconAdd con il suo nuovo tentativo: se non riesce, un timer ci riprova (ICON_RETRY_MAX volte, poi il
// processo esce: senza icona non serve a niente, e la voce Run lo riavvia al prossimo accesso)
static void iconAddRetry(HWND hwnd) {
    if (iconAdd(hwnd)) { KillTimer(hwnd, ICON_RETRY_TIMER); g_iconTries = 0; return; }
    if (++g_iconTries > ui::ICON_RETRY_MAX) { DestroyWindow(hwnd); return; }
    SetTimer(hwnd, ICON_RETRY_TIMER, ui::ICON_RETRY_MS, nullptr);
}

// Il clic sull'icona, in (x, y) dello schermo: il menu. Un [z]f acceso lo apre lui, in una finestra in
// più (g_msgMenu, come --menu=x,y); spento, parte un processo di solo menu. Finché quel processo è vivo
// un altro clic (il doppio clic, Invio che manda due messaggi) non ne fa partire un secondo
static void iconMenu(int x, int y) {
    // L'ultimo input è stato qui: la finestra del menu può prendere il fuoco. Se la finestra intanto
    // si chiude (o non risponde) il clic non va perso: parte il processo di solo menu
    if (launcherPostMsg(g_msgMenu, 0, MAKELPARAM((WORD)x, (WORD)y))) return;
    if (g_iconMenuProc) {
        if (WaitForSingleObject(g_iconMenuProc, 0) == WAIT_TIMEOUT) return;
        CloseHandle(g_iconMenuProc);
        g_iconMenuProc = nullptr;
    }
    wchar_t arg[48];
    _snwprintf(arg, 47, L"--menu=%d,%d", x, y);
    arg[47] = 0;
    launcherSpawn(arg, &g_iconMenuProc);
}

static LRESULT CALLBACK iconWinProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == ICON_CALLBACK) {
        // Versione 4: il clic sinistro è NIN_SELECT, il destro WM_CONTEXTMENU, la tastiera NIN_KEYSELECT; gli
        // altri messaggi del mouse (anche i WM_*BUTTONUP) arrivano ancora e non contano
        switch (LOWORD(lp)) {
        case NIN_SELECT: case NIN_KEYSELECT: case WM_CONTEXTMENU:
            iconMenu(GET_X_LPARAM(wp), GET_Y_LPARAM(wp));
            break;
        }
        return 0;
    }
    if (msg == g_msgTaskbar && msg) { g_iconTries = 0; iconAddRetry(hwnd); return 0; }
    if (msg == WM_TIMER && wp == ICON_RETRY_TIMER) { iconAddRetry(hwnd); return 0; }
    if (msg == g_msgIconQuit && msg) { DestroyWindow(hwnd); return 0; } // "Chiudi" del menu
    if (msg == WM_DESTROY) {
        Shell_NotifyIconW(NIM_DELETE, &g_iconNid);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// Il processo dell'icona, da wWinMain (--icona): 0 se ha vissuto e ha finito ("Chiudi", o
// iconAddRetry che ha rinunciato), 1 se non è partito
static int iconRun(HINSTANCE inst) {
    // Una sola icona: un secondo avvio (l'opzione, Windows all'accesso) esce subito
    HANDLE mx = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-icona");
    if (!mx) { hitchLog("icona del launcher: non parte (mutex)", GetLastError(), 0); logFlush(); return 1; }
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    enableDpiAwareness(); // senza, l'icona piccola è quella a 96 dpi, ingrandita da Explorer
    g_inst = inst;
    g_msgTaskbar = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = iconWinProc;
    wc.hInstance = inst;
    wc.lpszClassName = kIconClass;
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, kIconClass, L"[z]f", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    if (!hwnd) { hitchLog("icona del launcher: non parte (finestra)", GetLastError(), 0); logFlush(); return 1; } // il processo finisce: il thread del registro non farebbe in tempo
    iconAddRetry(hwnd);
#ifdef ZF_DEV
    hitchLog("icona del launcher: pronta", 0, processAgeMs()); // dalla creazione del processo; solo in prova, a ogni avvio
#endif
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    logFlush(); // l'ultima riga ("non si aggiunge", se ha rinunciato) prima che il processo finisca
    return 0;
}
