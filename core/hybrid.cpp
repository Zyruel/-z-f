// Avvio grafico ibrido: si disegna subito con WARP, poi si passa alla GPU quando il driver è pronto.
// Il device è del processo (gfx.cpp, GDev): qui come diventa il corrente per una finestra, come la
// finestra ci arriva (winGfxStart) e come si sostituisce quando si perde. Le risorse dell'app sul
// device (in [z]f anteprima, miniature) le rifà l'app, con appDeviceChanged; glifi e icone sono del motore.

static void render(); // core/loop.cpp

// Del processo, per l'avvio grafico: il thread del driver (ibrido o solo GPU) pubblica il device
// della GPU e lo dice alla prima finestra (g_mainHwnd), che passa da WARP a lui. Le finestre che
// partono intanto lo aspettano (devForWindow)
static volatile LONG g_hwDone = 0;
static PVOID volatile g_mainHwnd = nullptr;
static bool g_hwOk = false;
static volatile LONG g_hwStarted = 0;
static HANDLE g_hwReady = nullptr; // evento: il thread del driver ha finito, con o senza GPU
static HANDLE g_hwTh = nullptr;    // il thread del driver: con solo GPU parte prima della prima finestra, nell'ibrido dopo WARP

static DWORD WINAPI hwThread(void*) {
    GDev* d = gdevCreate(false);
    g_hwOk = d != nullptr;
    if (d) devPublish(d);
    InterlockedExchange(&g_hwDone, 1);
    SetEvent(g_hwReady);
    HWND h = (HWND)InterlockedCompareExchangePointer(&g_mainHwnd, nullptr, nullptr);
    if (h) PostMessageW(h, WM_APP_GPU, 0, 0); // altrimenti lo fa il thread UI quando crea la finestra
    return 0;
}

// Il thread del driver, dal thread principale (wWinMain o la prima finestra). Senza thread è come
// una GPU che non parte
static HANDLE hwStart() {
    if (!g_hwReady) g_hwReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_hwReady) return nullptr;
    InterlockedExchange(&g_hwStarted, 1);
    HANDLE h = CreateThread(nullptr, 0, hwThread, nullptr, 0, nullptr);
    if (!h) { InterlockedExchange(&g_hwDone, 1); SetEvent(g_hwReady); }
    return h;
}

// Il device per una finestra che parte, con un riferimento suo: quello del processo, dopo il driver
// se sta partendo. Se non c'è (la GPU non parte, o la prima finestra non è ancora arrivata a
// crearlo) WARP, che diventa il corrente per le finestre dopo. Se il corrente è perso, WARP solo
// suo, finché il device nuovo non arriva a tutte (WM_APP_GPU)
static GDev* devForWindow() {
    if (InterlockedCompareExchange(&g_hwStarted, 0, 0)) WaitForSingleObject(g_hwReady, INFINITE);
    GDev* d = devCurrent();
    if (d) return d;
    GDev* w = gdevCreate(true);
    if (!w) return nullptr;
    AcquireSRWLockExclusive(&g_devLock);
    if (!g_dev) { g_dev = w; gdevRef(w); d = w; w = nullptr; } // un riferimento del processo, uno della finestra
    else if (g_dev->lost) { d = w; w = nullptr; }              // perso: si ricrea, intanto WARP di questa finestra
    else { d = g_dev; gdevRef(d); }                            // un'altra finestra è arrivata prima
    ReleaseSRWLockExclusive(&g_devLock);
    gdevUnref(w);
    return d;
}

static void dwmFlush() {
    typedef HRESULT(WINAPI * PFN)();
    static PFN f = (PFN)GetProcAddress(LoadLibraryW(L"dwmapi.dll"), "DwmFlush");
    if (!f || FAILED(f())) Sleep(16);
}

// La finestra figlia su cui disegna la swapchain (UI.viewWnd): al passaggio a un device nuovo ne
// nasce un'altra sotto, così non c'è mai un frame vuoto. La classe è dell'app (ZF_ID), con "-view"
#define VIEW_CLASS ZF_ID L"-view"

static LRESULT CALLBACK viewProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT; // mouse e tastiera vanno alla finestra principale
    if (msg == WM_PAINT) UI.dirty = true;
    return DefWindowProcW(h, msg, wp, lp);
}

// Una volta per processo, prima della prima finestra; bg: il fondo finché D3D non disegna
static void viewRegister(HINSTANCE inst, HBRUSH bg) {
    WNDCLASSEXW wv = {};
    wv.cbSize = sizeof(wv);
    wv.lpfnWndProc = viewProc;
    wv.hInstance = inst;
    wv.hbrBackground = bg;
    wv.lpszClassName = VIEW_CLASS;
    RegisterClassExW(&wv);
}

static HWND createView(HWND parent) {
    RECT rc;
    GetClientRect(parent, &rc);
    return CreateWindowExW(0, VIEW_CLASS, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, rc.right, rc.bottom,
                           parent, nullptr, UI.inst, nullptr);
}

// Il device e la swapchain di una finestra che parte (UI.viewWnd c'è già). first: la prima del processo
static bool winGfxStart(bool first) {
    bool ok = false;
    if (!first || g_gpuPref == GPU_HW) {
        // Una finestra in più, o la prima con solo GPU: niente ibrido, il device del processo (quello
        // che la prima ha scelto, dopo il driver se sta partendo), con la sua swapchain
        UI.switched = true;
        GDev* d = devForWindow();
        ok = d && gfxAttach(G, d) && gfxCreateSwapchain(G, UI.viewWnd, UI.hwnd);
        if (!ok && d) { // il device del processo non va per questa finestra: un WARP suo, finché non arriva WM_APP_GPU
            gfxRelease(G);
            d = gdevCreate(true);
            ok = d && gfxAttach(G, d) && gfxCreateSwapchain(G, UI.viewWnd, UI.hwnd);
            if (ok) { // come gpuRecovered: la GPU si riprova (TIMER_GPU → onGpuReady) per GPU_REGAIN_TRIES volte
                UI.ownWarp = true;
                UI.gpuRegainTries = 0;
                SetTimer(UI.hwnd, TIMER_GPU, ui::GPU_REGAIN, nullptr);
            }
        }
    } else {
        // WARP: nessun driver da caricare, primo frame in poche decine di ms. È anche il device del
        // processo finché il driver della GPU non è pronto (ibrido) o per sempre (--gpu=warp)
        GDev* d = gdevCreate(true);
        if (d) { gdevRef(d); devPublish(d); }
        ok = d && gfxAttach(G, d) && gfxCreateSwapchain(G, UI.viewWnd, UI.hwnd);
        if (ok && g_gpuPref == GPU_HYBRID) g_hwTh = hwStart();
    }
    return ok;
}

static void gpuRecovered(GDev* d);
static void devLost(GDev* d);

// WM_APP_GPU: il device corrente del processo è cambiato (driver pronto, GPU persa e ricreata). Se
// non è quello di questa finestra, la finestra passa a lui.
// Nell'avvio ibrido la prima finestra passa da WARP alla GPU: nuova finestra figlia SOTTO quella di
// WARP, primo frame lì, attesa che il compositore lo mostri, poi si rimuove WARP. Nessun frame vuoto.
// Il passaggio tiene occupato il thread UI per qualche millisecondo: se l'utente sta usando
// la finestra (o la sta trascinando) si aspetta un momento tranquillo, al massimo GPU_SWITCH_WAIT.
static void onGpuReady() {
    GDev* d = devCurrent();
    if (!d) { // perso: il nuovo arriva con un altro WM_APP_GPU; il timer riprova se non arrivasse
        if (UI.gpuLost) SetTimer(UI.hwnd, TIMER_GPU_LOST, ui::GPU_RETRY, nullptr);
        return;
    }
    if (d == G.d) { // nessun device nuovo
        gdevUnref(d);
        // Perso, e il driver dell'avvio ibrido non ha dato la GPU: lo sostituisce gpuRecoverThread
        if (UI.gpuLost) devLost(G.d);
        return;
    }
    bool busy = UI.inSizeMove || UI.menu.open || appBusy() || nowMs() - UI.lastInputAt < ui::GPU_SWITCH_IDLE;
    // Una finestra rimasta sul suo WARP riprova la GPU (TIMER_GPU, GPU_REGAIN) solo in un momento
    // tranquillo: il tentativo costa decine di ms sul thread UI anche quando la swapchain non si crea.
    // Se l'utente sta usando la finestra si riprova al giro dopo, non ogni GPU_SWITCH_TICK (un menu
    // lasciato aperto terrebbe il thread sveglio)
    if (UI.ownWarp && !UI.gpuLost && busy) { gdevUnref(d); SetTimer(UI.hwnd, TIMER_GPU, ui::GPU_REGAIN, nullptr); return; }
    // Già passata, o con il device perso (anche WARP perso senza averlo visto: dagli atlanti
    // non si copierebbe niente) la finestra rifà la sua parte da capo
    if (UI.gpuLost || UI.switched || G.d->dev->GetDeviceRemovedReason() != S_OK) { gpuRecovered(d); return; }
    if (!UI.gpuReadyAt) UI.gpuReadyAt = nowMs();
    if (busy && nowMs() - UI.gpuReadyAt < ui::GPU_SWITCH_WAIT) { gdevUnref(d); SetTimer(UI.hwnd, TIMER_GPU, ui::GPU_SWITCH_TICK, nullptr); return; }
    UI.switched = true;
    double t0 = nowMs();
    HWND v2 = createView(UI.hwnd);
    if (!v2) { gdevUnref(d); return; }
    SetWindowPos(v2, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    Gfx hw;
    if (!gfxAttach(hw, d) || !gfxCreateSwapchain(hw, v2, UI.hwnd)) { DestroyWindow(v2); gfxRelease(hw); return; }

    UI.warpDevMs = G.d->deviceMs;
    UI.warpSwapMs = G.swapMs;
    // Gli atlanti dei glifi e delle icone passano così come sono dal device WARP a quello nuovo
    gfxCopyRows(G, G.atlas, hw, hw.atlas, (UINT)(F.penY + F.shelfH));
    gfxCopyRows(G, G.iconAtlas, hw, hw.iconAtlas, (UINT)iconRowsUsed());
    Gfx old = G;
    G = hw;
    appDeviceChanged(old, true); // le risorse dell'app (in [z]f anteprima, miniature)
    UI.dirty = true;
    UI.firstGpuPresent = true; // il driver prepara la swapchain nuova: 15–30 ms, atteso (render lo registra col suo nome)
    render();
    dwmFlush(); // il primo frame della GPU è a schermo: ora si può togliere WARP
    HWND oldView = UI.viewWnd;
    UI.viewWnd = v2;
    gfxRelease(old); // l'ultimo riferimento a WARP: si libera
    DestroyWindow(oldView);
    UI.switchAt = winAgeMs();
    UI.switchCost = nowMs() - t0;
    UI.dirty = true;
}

// --- GPU persa (driver aggiornato o reimpostato, scheda rimossa) -------------------------------
// Il device vecchio non disegna più e non si può copiare niente da lì. Le finestre smettono di
// disegnare (render) e un thread crea un device nuovo, una volta per tutte: la GPU, o WARP se la
// GPU non risponde; né GPU né WARP: riprova dopo ui::GPU_RETRY. Poi ogni finestra ricostruisce la
// sua parte come all'avvio: glifi e icone si rifanno al primo uso, anteprima e miniature tornano
// dalle copie in RAM. Il thread UI non aspetta la creazione del device.

static ULONGLONG g_recoverAt = 0; // quando è partito l'ultimo ripristino: i thread si susseguono, uno alla volta

static DWORD WINAPI gpuRecoverThread(void*) {
    GDev* d = nullptr;
    // Se ogni device nuovo nasce già perso, i ripristini non devono susseguirsi senza pausa
    ULONGLONG since = GetTickCount64() - g_recoverAt;
    if (g_recoverAt && since < (ULONGLONG)ui::GPU_RETRY) Sleep((DWORD)(ui::GPU_RETRY - since));
    g_recoverAt = GetTickCount64();
    for (;;) {
        if (g_gpuPref != GPU_WARP) d = gdevCreate(false);
        if (!d) d = gdevCreate(true);
        if (d) break;
        Sleep(ui::GPU_RETRY); // un thread di lavoro: finisce con il processo
    }
    devPublish(d);
    winsEach([](HWND h, const std::shared_ptr<WinLive>&) { PostMessageW(h, WM_APP_GPU, 0, 0); });
    return 0;
}

// d non disegna più. Se è il corrente lo sostituisce gpuRecoverThread, partito dalla prima finestra
// che se ne accorge (le altre aspettano il suo WM_APP_GPU); se il corrente è già un altro, la
// finestra passa a lui
static void devLost(GDev* d) {
    if (!d) return;
    AcquireSRWLockExclusive(&g_devLock);
    bool current = d == g_dev, start = current && !d->lost;
    if (start) d->lost = true;
    ReleaseSRWLockExclusive(&g_devLock);
    if (!current) { PostMessageW(UI.hwnd, WM_APP_GPU, 0, 0); return; }
    // Il ripristino è già partito: il suo WM_APP_GPU arriva a tutte; se a questa non arrivasse, il
    // timer ricontrolla finché la finestra non ha il device nuovo (UI.gpuLost torna falso)
    if (!start) { SetTimer(UI.hwnd, TIMER_GPU_LOST, ui::GPU_RETRY, nullptr); return; }
    HANDLE h = CreateThread(nullptr, 0, gpuRecoverThread, nullptr, 0, nullptr);
    if (h) { CloseHandle(h); return; }
    AcquireSRWLockExclusive(&g_devLock);
    d->lost = false; // il prossimo tentativo (TIMER_GPU_LOST) lo fa ripartire
    ReleaseSRWLockExclusive(&g_devLock);
    SetTimer(UI.hwnd, TIMER_GPU_LOST, ui::GPU_RETRY, nullptr);
}

static void gpuLost(HRESULT why) {
    if (UI.gpuLost) return;
    UI.gpuLost = true;
    hitchLog("GPU persa", (unsigned)why, 0);
    // Avvio ibrido, prima del passaggio: la GPU che il driver sta preparando sostituisce WARP; se
    // non arriva, onGpuReady fa partire il ripristino
    if (g_gpuPref == GPU_HYBRID && !UI.switched && !InterlockedCompareExchange(&g_hwDone, 0, 0)) return;
    devLost(G.d);
}

// WARP suo di una finestra a cui il device nuovo non va (gpuRecovered): creato su un thread, che lo
// consegna con WM_APP_WARP (nullptr: non è partito). Il thread UI non aspetta la creazione
struct WarpReq { HWND hwnd; };
static void ownWarpRun(std::unique_ptr<WarpReq> r) {
    double t0 = nowMs();
    GDev* w = gdevCreate(true);
    // wParam: la durata della creazione in ms, per il registro (onOwnWarp)
    workPost<WM_APP_WARP>(r->hwnd, w, (WPARAM)lround(nowMs() - t0));
}

// La parte della finestra sul device nuovo (hw, con la sua vista v2) prende il posto della vecchia
static void gpuAdopt(Gfx& hw, HWND v2, bool own, double t0) {
    KillTimer(UI.hwnd, TIMER_GPU_LOST);
    KillTimer(UI.hwnd, TIMER_GPU);
    UI.ownWarp = own;
    UI.gpuRegainTries = 0;
    if (own) SetTimer(UI.hwnd, TIMER_GPU, ui::GPU_REGAIN, nullptr); // il device nuovo non andava per questa finestra: si riprova (onGpuReady)
    Gfx old = G;
    G = hw;
    UI.switched = true; // in modalità ibrida il passaggio non serve più
    glyphReset();
    iconsForget(); // l'atlante delle icone si rifà al primo uso
    appDeviceChanged(old, false); // dal device vecchio non si copia niente: l'app rifà le sue risorse
    HWND oldView = UI.viewWnd;
    UI.viewWnd = v2;
    gfxRelease(old);
    if (oldView) DestroyWindow(oldView);
    UI.gpuLost = false;
    UI.firstGpuPresent = !G.d->isWarp; // ripristinato su WARP il primo Present non è del driver
    UI.gpuRecoveries++;
    hitchLog("GPU ripristinata", (unsigned)UI.gpuRecoveries, nowMs() - t0);
    UI.dirty = true;
}

// WM_APP_WARP: il WARP suo è pronto (w, con il suo riferimento: passa alla finestra)
static void onOwnWarp(GDev* w, double createMs) {
    double t0 = nowMs();
    if (!UI.warpPending) { gdevUnref(w); return; } // non è quello che questa finestra ha chiesto
    UI.warpPending = false;
    if (createMs > ui::LOG_MSG) hitchLog("WARP suo creato su un thread", 0, createMs);
    HWND v2 = w ? createView(UI.hwnd) : nullptr;
    Gfx hw;
    bool ok = false;
    if (v2) ok = gfxAttach(hw, w) && gfxCreateSwapchain(hw, v2, UI.hwnd);
    else gdevUnref(w);
    if (!ok) {
        if (v2) DestroyWindow(v2);
        gfxRelease(hw);
        hitchLog("GPU: tentativo non riuscito", 1, nowMs() - t0);
        if (UI.gpuLost) SetTimer(UI.hwnd, TIMER_GPU_LOST, ui::GPU_RETRY_SLOW, nullptr); // ogni tentativo crea un WARP e lo butta
        return;
    }
    gpuAdopt(hw, v2, true, t0);
}

// d: il device corrente, con un riferimento che passa alla finestra; la sua parte si ricrea lì
static void gpuRecovered(GDev* d) {
    double t0 = nowMs();
    if (UI.warpPending) { gdevUnref(d); return; } // il WARP suo è in arrivo (WM_APP_WARP)
    HWND v2 = createView(UI.hwnd);
    Gfx hw;
    bool ok = false;
    if (v2) ok = gfxAttach(hw, d) && gfxCreateSwapchain(hw, v2, UI.hwnd);
    else gdevUnref(d);
    if (!ok && v2 && UI.gpuLost) {
        if (hw.d->dev->GetDeviceRemovedReason() != S_OK) {
            // Perso anche il nuovo (due reimpostazioni di fila): questa finestra non ci arriva al
            // Present per accorgersene, quindi lo segna qui e se ne crea un altro per tutte
            devLost(hw.d);
            gfxRelease(hw);
            DestroyWindow(v2);
            return;
        }
        // Il device va, ma non per questa finestra: un WARP suo, creato su un thread
        // (onOwnWarp), come una finestra che parte
        gfxRelease(hw);
        DestroyWindow(v2);
        std::unique_ptr<WarpReq> r(new WarpReq{ UI.hwnd });
        if (workStart<ownWarpRun>(r)) UI.warpPending = true;
        else SetTimer(UI.hwnd, TIMER_GPU_LOST, ui::GPU_RETRY_SLOW, nullptr);
        return;
    }
    if (!ok) {
        if (v2) DestroyWindow(v2);
        gfxRelease(hw);
        // Il device della finestra è perso e lei non l'ha ancora visto (WARP dell'avvio ibrido):
        // senza un frame nessuno lo direbbe, quindi lo si dice qui
        if (!UI.gpuLost && G.d && G.d->dev->GetDeviceRemovedReason() != S_OK) gpuLost(G.d->dev->GetDeviceRemovedReason());
        // Si riprova solo con il device perso: una finestra che disegna resta su quello che ha
        // (riprovare ogni GPU_RETRY una swapchain che non si crea terrebbe sveglio il thread)
        hitchLog("GPU: tentativo non riuscito", 0, nowMs() - t0);
        if (UI.gpuLost) SetTimer(UI.hwnd, TIMER_GPU_LOST, ui::GPU_RETRY, nullptr);
        // Resta sul suo WARP: la GPU si riprova per GPU_REGAIN_TRIES volte; un device nuovo (WM_APP_GPU)
        // ricomincia il conto. Una swapchain che non si crea non tiene sveglio il thread per sempre
        else if (UI.ownWarp && ++UI.gpuRegainTries < ui::GPU_REGAIN_TRIES) SetTimer(UI.hwnd, TIMER_GPU, ui::GPU_REGAIN, nullptr);
        return;
    }
    gpuAdopt(hw, v2, false, t0);
}
