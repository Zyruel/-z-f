// Le finestre del processo: l'elenco di quelle vive (per i messaggi a tutte, anche dai thread di
// lavoro), le impostazioni cambiate in una e mandate alle altre, dove e come compare una finestra
// che si apre o si riapre al suo posto. Ogni finestra vive sul suo thread con il suo ciclo dei
// messaggi (core/loop.cpp); come si apre e cosa contiene lo decide l'app (in [z]f winRun, main.cpp).

// Una finestra del processo (g_wins). WinLive (core/work.h) è la parte dello stato della finestra
// che leggono i thread; i campi dell'app sono in WinLiveExtra
struct WinEntry { HWND hwnd; std::shared_ptr<WinLive> live; };

// Le finestre vive, per i messaggi a tutte (impostazioni, profili scritti), anche dai thread di
// lavoro. Una finestra entra appena creata (l'app, con g_winsLock) ed esce all'inizio di WM_DESTROY
// (winsRemove): un messaggio mandato con il lock preso trova la finestra viva, e quello rimasto in
// coda lo libera workDrain. Il lock si tiene solo per PostMessage o InvalidateRect, che non aspettano
static std::vector<WinEntry> g_wins;  // con g_winsLock
static CRITICAL_SECTION g_winsLock;

// "Riavviati con l'exe nuovo" (core/update.cpp), tra le finestre dell'app anche di altri processi:
// registrato col nome dell'app (ZF_ID), così le build di prova non parlano con quelle vere
static UINT g_msgRestart = 0;
#ifdef ZF_DEV
// Prove (prove\finestre-prova.py aggiornamento): un controllo degli aggiornamenti chiesto da fuori a
// una finestra, come il clic sull'icona accanto alla versione, senza mouse né tastiera
static UINT g_msgUpdCheck = 0;
#endif

// Una volta per processo, prima della prima finestra
static void winsInit() {
    InitializeCriticalSection(&g_winsLock);
    g_msgRestart = RegisterWindowMessageW(ZF_ID L".riavvio");
#ifdef ZF_DEV
    g_msgUpdCheck = RegisterWindowMessageW(ZF_ID L".controlla");
#endif
}

static void winsEach(const std::function<void(HWND, const std::shared_ptr<WinLive>&)>& f) {
    EnterCriticalSection(&g_winsLock);
    for (const WinEntry& w : g_wins) f(w.hwnd, w.live);
    LeaveCriticalSection(&g_winsLock);
}

static void winsRemove(HWND hwnd) {
    EnterCriticalSection(&g_winsLock);
    g_wins.erase(std::remove_if(g_wins.begin(), g_wins.end(), [&](const WinEntry& w) { return w.hwnd == hwnd; }), g_wins.end());
    LeaveCriticalSection(&g_winsLock);
}

// Le impostazioni cambiate da quando il processo è partito, l'ultimo valore di ognuna
// (settingsMerge): una finestra che si apre le riceve sopra il file delle impostazioni, che può non
// averle ancora (l'app, all'ingresso in g_wins). Con g_winsLock: chi entra in g_wins dopo un cambio
// le trova qui, chi c'era già riceve il messaggio
static std::string g_setShared;
// Numero d'ordine dei cambi, con g_winsLock: la stessa impostazione cambiata insieme in due finestre
// vale per tutte com'è l'ultima in quest'ordine, che è anche quello di g_setShared (UI.setSeq)
static uint64_t g_setSeq = 0;
ZF_WORK(WM_APP_SETTINGS, std::string) // le righe cambiate in un'altra finestra
static void settingsMerge(std::string& into, const std::string& lines); // core/settings.cpp, dopo (usa winsShare)

// Le righe cambiate in questa finestra (settingsShare) a tutte le altre (wParam: il numero d'ordine).
// Torna il numero d'ordine del cambio
static uint64_t winsShare(const std::string& changed) {
    HWND me = UI.hwnd;
    EnterCriticalSection(&g_winsLock);
    uint64_t seq = ++g_setSeq;
    settingsMerge(g_setShared, changed);
    for (const WinEntry& w : g_wins) {
        if (w.hwnd == me) continue;
        workPost<WM_APP_SETTINGS>(w.hwnd, new std::string(changed), (WPARAM)seq);
    }
    LeaveCriticalSection(&g_winsLock);
    return seq;
}

// Questa finestra subito sotto behind, e il primo piano a chi l'aveva prima (fgBefore): ingrandire una
// finestra la attiva (Windows non ha un "ingrandisci senza attivare"), e SW_SHOWNOACTIVATE non
// attiva ma mette in cima. SetForegroundWindow riesce: il processo è quello in primo piano
static void winPutBehind(HWND behind, HWND fgBefore) {
    if (!behind || !IsWindow(behind)) return;
    if (GetForegroundWindow() == UI.hwnd && fgBefore && fgBefore != UI.hwnd && IsWindow(fgBefore)) SetForegroundWindow(fgBefore);
    SetWindowPos(UI.hwnd, behind, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

// Una finestra da aprire: dove e come compare. Il resto (cosa apre, da dove arriva) è dell'app, in
// WinStartExtra (in [z]f win-extra.h)
struct WinStart : WinStartExtra {
    bool first = false;                  // la prima del processo: avvio grafico ibrido, misure d'avvio
    RECT place = {};                     // dove riaprirla (aggiornamento, crash, profilo): posizione, stato, primo piano
    int placeState = -1, placeActive = 0;
    int show = SW_SHOWNORMAL;            // come mostrarla (la prima: come chiede chi avvia l'app)
    HWND opener = nullptr;               // la finestra che l'ha chiesta: l'avviso se non parte
    HWND behind = nullptr;               // compare sotto questa, senza attivarsi: le altre di un riavvio, un crash o un profilo
};

// Posizione e stato di una finestra da riaprire: "sinistra,alto,destra,basso,stato,primo piano"
// (stato 1 ingrandita, 2 ridotta a icona), scritto da placeText (--finestra= del riavvio dopo un
// aggiornamento; in [z]f anche schede.txt dopo un crash, un profilo)
static bool placeParse(const wchar_t* p, WinStart& s) {
    long v[6];
    int n = 0;
    for (; n < 6; n++) {
        wchar_t* e = nullptr;
        v[n] = wcstol(p, &e, 10);
        p = e;
        if (*p != L',') { n++; break; }
        p++;
    }
    if (n != 6) return false;
    s.place = RECT{ v[0], v[1], v[2], v[3] };
    s.placeState = (int)v[4];
    s.placeActive = (int)v[5];
    return true;
}

// Questa finestra al posto scritto da placeParse: la posizione normale, poi ingrandita o no.
// behind: la finestra sopra di lei (nullptr se è quella dove si è scelto il posto, che allora non
// si riduce a icona); quella in primo piano resta davanti
static void winPlaceSet(const std::wstring& place, HWND behind) {
    WinStart s;
    if (!placeParse(place.c_str(), s)) return;
    WINDOWPLACEMENT wp = { sizeof(wp) };
    if (!GetWindowPlacement(UI.hwnd, &wp)) return;
    wp.flags = 0;
    wp.rcNormalPosition = s.place;
    wp.showCmd = s.placeState == 1 ? SW_SHOWMAXIMIZED : s.placeState == 2 && behind ? SW_SHOWMINNOACTIVE
               : behind ? SW_SHOWNOACTIVATE : SW_SHOWNORMAL;
    HWND fgBefore = GetForegroundWindow();
    SetWindowPlacement(UI.hwnd, &wp);
    winPutBehind(behind, fgBefore);
}

// Dove è la finestra, per riaprirla lì, nel formato di placeParse. Per il riavvio (restartKeep) e, in
// [z]f, per schede.txt e i profili
static std::wstring placeText(const WINDOWPLACEMENT& p, bool active) {
    const RECT& r = p.rcNormalPosition;
    int state = p.showCmd == SW_SHOWMAXIMIZED ? 1 : p.showCmd == SW_SHOWMINIMIZED ? 2 : 0;
    wchar_t b[96];
    _snwprintf(b, 95, L"%ld,%ld,%ld,%ld,%d,%d", r.left, r.top, r.right, r.bottom, state, active ? 1 : 0);
    b[95] = 0;
    return b;
}

// Il testo di più finestre, per schede.txt e riavvio-<pid>.txt: le schede della prima, poi ogni altra
// dopo la sua riga "finestra=<posto>" (in [z]f letto da onStartTabs). W ha place e tabs (RestartWin;
// in [z]f anche SessionWin)
template <class W> static std::string winsSerialize(const std::vector<W>& w) {
    std::string d = w.empty() ? std::string() : w[0].tabs;
    for (size_t i = 1; i < w.size(); i++) d += "finestra=" + toUtf8(w[i].place) + "\r\n" + w[i].tabs;
    return d;
}

// Le finestre dell'app (classe ZF_ID) degli altri processi di questo exe (in [z]f aperti con
// --new-window, o una versione di prima ancora aperta): quelle di questo processo hanno l'elenco (winsEach) e le impostazioni
// (winsShare), questi solo un messaggio registrato
static void othersPost(UINT msg, WPARAM wp) {
    DWORD me = GetCurrentProcessId();
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, ZF_ID, nullptr)) != nullptr;) {
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid != me) PostMessageW(w, msg, wp, 0);
    }
}
