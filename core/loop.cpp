// Il frame e il ciclo dei messaggi di una finestra della suite: aspettare il vsync insieme ai
// messaggi, disegnare solo se serve (UI.dirty o un'animazione), misurare frame, GPU e Present (F12),
// accorgersi della GPU persa. Il contenuto lo disegna l'app (appDrawWindow); il motore prepara il
// frame, lo presenta e lo misura. Qui anche la finestra principale dei messaggi (uiWindowProc): i
// messaggi comuni a ogni app (cornice, DPI, ridimensionamento, GPU, i timer del motore, icone,
// aggiornamento e riavvio) e la misura dei messaggi lenti,
// poi il resto all'app (appWndProc).

// Cicli modali sul thread UI (trascinamento, menu di Windows): il registro dei rallentamenti li
// ignora, perché il tempo è dell'utente (uiWindowProc). Chi apre un ciclo modale lo conta qui
static thread_local int g_modalCalls = 0;

// La scala di arrivo durante WM_DPICHANGED: il SetWindowPos chiede i minimi della finestra
// (WM_GETMINMAXINFO, dell'app) con la scala nuova prima che sia quella della finestra. 0 fuori dal cambio
static thread_local float g_dpiTo = 0;

// Qualcosa si muove ancora: un'animazione del motore (UI.animActive) o dell'app (appAnimating)
static bool animating() { return appAnimating() || UI.animActive; }

// Il permesso di disegnare un frame (lo swapchain ha posto): il ciclo principale lo ottiene
// aspettando il vsync insieme ai messaggi, così l'input non resta mai in coda dietro a un frame.
// Le chiamate dirette a render() (ridimensionamento) aspettano qui, al massimo 100 ms.
static thread_local bool g_vsyncToken = false;

static void noteVsyncWait(double d) {
    if (d > UI.waitMax) UI.waitMax = d;
    // Una finestra coperta riceve i vsync in ritardo: è normale e non blocca niente
    if (d > ui::LOG_VSYNC && GetForegroundWindow() == UI.hwnd) hitchLog("attesa vsync lunga", 0, d);
}

#ifdef ZF_DEV
// Solo nella build di prova, alla chiusura della finestra: i frame disegnati (tempo CPU) e quanto
// hanno aspettato il contesto delle altre finestre, per le misure con più finestre che disegnano
// insieme (prove\finestre-prova.py scorri). Il codice è il numero di frame (di attese sopra 0,01 ms)
static void devFrameStats() {
    size_t n = UI.devFrames.size();
    if (n < 20) return;
    std::vector<float> f = UI.devFrames, w = UI.devWaits;
    std::sort(f.begin(), f.end());
    std::sort(w.begin(), w.end());
    unsigned waited = (unsigned)std::count_if(w.begin(), w.end(), [](float x) { return x > 0.01f; });
    hitchLog("frame: mediana", (unsigned)n, f[n / 2]);
    hitchLog("frame: 90%", (unsigned)n, f[n * 9 / 10]);
    hitchLog("frame: 99%", (unsigned)n, f[n * 99 / 100]);
    hitchLog("contesto: attese 90%", waited, w[n * 9 / 10]);
    hitchLog("contesto: attese 99%", waited, w[n * 99 / 100]);
    hitchLog("contesto: peggiore", waited, w[n - 1]);
}
#endif

static void render() {
    // Si disegna di nuovo quando il device nuovo è pronto (gpuRecovered rimette UI.dirty). Senza UI.dirty
    // il ciclo dei messaggi non gira a vuoto: senza l'oggetto d'attesa della swapchain (Windows 7 e 8)
    // chiamerebbe render di continuo; anche ciò che il ciclo guarda con UI.dirty (animating): UI.animActive
    // e le animazioni dell'app, che render porta avanti solo a frame disegnato. Quelle dell'app
    // arrivano subito alla fine (appAnimEnd); il resto lo riaccende chi anima, dopo il ripristino
    if (UI.gpuLost) { g_vsyncToken = false; UI.dirty = false; UI.animActive = false; appAnimEnd(); return; }
    if (appFrameHold()) { UI.dirty = true; return; } // l'app non può disegnare adesso: si disegna dopo
    // Senza render target per un ridimensionamento col device perso non si arriva al Present, che
    // è dove la perdita si vede: la si guarda qui (una chiamata al device, solo in questo caso)
    if (!G.rtv && G.dev && G.dev->GetDeviceRemovedReason() != S_OK) { gpuLost(G.dev->GetDeviceRemovedReason()); return; }
    if (G.w <= 0 || G.h <= 0 || !G.rtv) { UI.dirty = false; return; }
    if (G.waitable && !g_vsyncToken) {
        double tw = nowMs();
        WaitForSingleObjectEx(G.waitable, 100, TRUE);
        noteVsyncWait(nowMs() - tw);
    }
    g_vsyncToken = false;
    g_frame++; // le caselle di testo disegnate qui sotto si cliccano (TextField::at)

    // Il contesto è di tutte le finestre (gfx.cpp, GDev): da qui al Present ci disegna solo questa.
    // Preso prima del layout, che può già caricare un glifo nuovo nell'atlante: così l'attesa è
    // tutta qui, misurata a parte, e non entra nel tempo del frame
    double tLock = nowMs();
    CtxLock ctxLock(G.d);
    UI.ctxWaitMs = nowMs() - tLock;
    if (UI.ctxWaitMs > UI.ctxWaitMax) UI.ctxWaitMax = UI.ctxWaitMs;
    if (UI.ctxWaitMs > ui::LOG_FRAME) hitchLog("attesa contesto D3D", 0, UI.ctxWaitMs);

    double t0 = nowMs();
    // Dopo una pausa il primo frame di un'animazione avanza di un vsync, non del tempo trascorso
    double dt = (UI.prevAnimating && UI.lastFrame > 0) ? std::min(50.0, t0 - UI.lastFrame) : 16.7;
    UI.lastFrame = t0;
    UI.animActive = false;

    appFrameBegin(dt); // le animazioni e il layout dell'app, prima del disegno

    float W = (float)G.w, H = (float)G.h;

    G.ctx->OMSetRenderTargets(1, &G.rtv, nullptr);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    G.ctx->RSSetViewports(1, &vp);
    uint32_t bg = UI.menuWin ? C_MENU : C_BG; // il menu riempie tutta la sua finestra
    float clear[4] = { (bg & 0xff) / 255.f, ((bg >> 8) & 0xff) / 255.f, ((bg >> 16) & 0xff) / 255.f, 1 };
    G.ctx->ClearRenderTargetView(G.rtv, clear);
    float cbData[4] = { 1.0f / W, 1.0f / H, 0, 0 };
    G.ctx->UpdateSubresource(G.d->cb, 0, nullptr, cbData, 0, 0);
    UINT stride = sizeof(Vtx), off = 0;
    G.ctx->IASetInputLayout(G.d->il);
    G.ctx->IASetVertexBuffers(0, 1, &G.vb, &stride, &off);
    G.ctx->IASetIndexBuffer(G.d->ib, DXGI_FORMAT_R16_UINT, 0);
    G.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    G.ctx->VSSetShader(G.d->vs, nullptr, 0);
    G.ctx->VSSetConstantBuffers(0, 1, &G.d->cb);
    G.ctx->PSSetShader(G.d->ps, nullptr, 0);
    ID3D11ShaderResourceView* srvs[5] = { G.atlasSrv, G.iconSrv, G.prevSrv, G.thumbSrv[0], G.thumbSrv[1] };
    G.ctx->PSSetShaderResources(0, 5, srvs);
    G.ctx->PSSetSamplers(0, 1, &G.d->samp);
    float bf[4] = { 0, 0, 0, 0 };
    G.ctx->OMSetBlendState(G.d->blend, bf, 0xffffffff);
    G.ctx->RSSetState(G.d->rs);
    bool timing = UI.showStats && G.d->tsDisjoint && G.d->tsBegin && G.d->tsEnd;
    if (timing) { G.ctx->Begin(G.d->tsDisjoint); G.ctx->End(G.d->tsBegin); }
    mapVB();

    double now = t0;
    if (UI.menuWin) { if (UI.menu.open) drawMenu(dt); } // una finestra che è solo un menu: solo lui
    else appDrawWindow(dt, now);
    flushQuads(false);
    UI.frameMs = nowMs() - t0; // tempo CPU per costruire e inviare il frame (senza l'attesa del contesto)

    // Con F12 aperto: aspetta che la GPU (o WARP sui thread della CPU) abbia finito davvero.
    // Costa latenza, per questo non è sempre attivo.
    if (timing) { G.ctx->End(G.d->tsEnd); G.ctx->End(G.d->tsDisjoint); }
    if (UI.frameMs > UI.prepMax) UI.prepMax = UI.frameMs;
    if (UI.frameMs > ui::LOG_FRAME) hitchLog("frame lento (CPU)", 0, UI.frameMs);
    if (UI.showStats && G.d->doneQuery) {
        G.ctx->End(G.d->doneQuery);
        while (G.ctx->GetData(G.d->doneQuery, nullptr, 0, 0) == S_FALSE) YieldProcessor();
        UI.execMs = nowMs() - t0;
        if (UI.execMs > UI.execMax) UI.execMax = UI.execMs;
        if (timing) {
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj;
            UINT64 b = 0, e = 0;
            while (G.ctx->GetData(G.d->tsDisjoint, &dj, sizeof(dj), 0) == S_FALSE) YieldProcessor();
            if (G.ctx->GetData(G.d->tsBegin, &b, sizeof(b), 0) == S_OK && G.ctx->GetData(G.d->tsEnd, &e, sizeof(e), 0) == S_OK &&
                !dj.Disjoint && dj.Frequency) {
                UI.gpuMs = (double)(e - b) * 1000.0 / (double)dj.Frequency;
                if (UI.gpuMs > UI.gpuMax) UI.gpuMax = UI.gpuMs;
            }
        }
    }
    double tp = nowMs();
    HRESULT pr = G.swap->Present(1, 0);
    UI.presentMs = nowMs() - tp;
#ifdef ZF_DEV
    // Prove: ZF_GPU_PERSA=<ms> fa perdere il device (una volta per processo) alla finestra che
    // disegna dopo <ms> dalla sua nascita, per provare il ripristino di tutte (hybrid.cpp, devLost)
    // senza reimpostare il driver vero, che toccherebbe anche gli altri programmi. Dopo la misura
    // di Present, e la variabile si legge una volta sola
    static volatile LONG lostDone = 0;
    static const int lostAfter = [] { wchar_t ms[16]; return GetEnvironmentVariableW(L"ZF_GPU_PERSA", ms, 16) - 1u < 15u ? _wtoi(ms) : -1; }();
    if (!lostDone && lostAfter >= 0 && pr == S_OK && winAgeMs() > lostAfter && !InterlockedExchange(&lostDone, 1))
        pr = DXGI_ERROR_DEVICE_RESET;
#endif
    if (pr == DXGI_ERROR_DEVICE_REMOVED || pr == DXGI_ERROR_DEVICE_RESET) {
        gpuLost(pr == DXGI_ERROR_DEVICE_REMOVED ? G.dev->GetDeviceRemovedReason() : pr);
        return; // render azzera UI.dirty finché la GPU è persa, e gpuRecovered lo rimette: il primo frame del device nuovo ridisegna tutto
    }
    // Il primo Present su una swapchain nuova della GPU (passaggio da WARP, ripristino, finestra nuova) è lento per il
    // driver, ogni volta: lo si registra col suo nome, così nel log non sembra un rallentamento nuovo
    if (UI.presentMs > ui::LOG_FRAME) hitchLog(UI.firstGpuPresent ? "primo Present GPU" : "Present lento", 0, UI.presentMs);
    UI.firstGpuPresent = false;
    if (UI.showStats && UI.presentMs > UI.presentMax) UI.presentMax = UI.presentMs;
    UI.dirty = false;
#ifdef ZF_DEV
    if (UI.devFrames.size() < 100000) { UI.devFrames.push_back((float)UI.frameMs); UI.devWaits.push_back((float)UI.ctxWaitMs); }
#endif
    UI.prevAnimating = animating();
    if (!UI.firstFrameDone) {
        UI.firstFrameDone = true;
        UI.startupMs = winAgeMs();
        UI.dirty = true; // un frame in più per mostrare il tempo di avvio
    }
}

// Un giro del ciclo dei messaggi di una finestra: aspetta un messaggio (con un frame da disegnare,
// il vsync: qualsiasi messaggio sveglia subito), esegue quelli in coda e disegna se serve. false: WM_QUIT.
// drew: ha disegnato un frame (render può uscire senza)
static bool loopStep(bool* drew) {
    MSG msg;
    if (!UI.dirty && !animating()) {
        if (GetMessageW(&msg, nullptr, 0, 0) <= 0) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    } else if (G.waitable && !g_vsyncToken) {
        // C'è un frame da disegnare: si aspetta il vsync, ma qualsiasi messaggio sveglia subito.
        // Senza vsync per 100 ms (finestra coperta) si disegna comunque, come prima.
        double tw = nowMs();
        DWORD r = MsgWaitForMultipleObjectsEx(1, &G.waitable, 100, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        if (r == WAIT_OBJECT_0) { g_vsyncToken = true; noteVsyncWait(nowMs() - tw); }
        else if (r == WAIT_TIMEOUT) g_vsyncToken = true;
    }
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if ((UI.dirty || animating()) && (g_vsyncToken || !G.waitable)) {
        uint64_t before = g_frame;
        render();
        if (drew) *drew = g_frame != before;
    }
    // Dopo il primo frame la finestra comparsa senza attivarsi (winShowFirst) va in primo piano, se
    // Windows lo permette ancora (nessun clic altrove nel frattempo). Qui e non in render: la prima
    // attivazione costa 15–80 ms e lì terrebbe il contesto Direct3D alle altre finestre
    if (UI.activateLater && UI.firstFrameDone) {
        UI.activateLater = false;
        double ta = nowMs();
        SetForegroundWindow(UI.hwnd);
        UI.stActivate = nowMs() - ta;
    }
    return true;
}

// --- i messaggi della finestra -------------------------------------------------------------------
static void tipOnTimer();     // core/tooltip.cpp, dopo (la sua struttura vuole i campi dell'app)
static void tipOnInfoTimer();

// I messaggi comuni a ogni finestra della suite: cornice (core/chrome.cpp), GPU (core/hybrid.cpp),
// ridimensionamento, cambio di DPI, disegno di Windows, i timer del motore (GPU, tooltip,
// aggiornamento), i risultati delle icone e dell'aggiornamento, il riavvio. true: gestito, con il
// risultato in *r; false: tocca all'app (appWndProc), anche dopo una parte fatta qui (inizio e fine
// di uno spostamento)
static bool uiWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, LRESULT* r) {
    *r = 0;
    if ((msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) || (msg >= WM_KEYFIRST && msg <= WM_KEYLAST) ||
        msg == WM_NCLBUTTONDOWN) {
        UI.lastInputAt = nowMs();
        appInput(msg, wp, lp); // prima di tutto, anche dei clic sui pulsanti di sistema
    }
    if (msg == g_msgRestart && msg) { restartBegin(false); return true; } // un'altra finestra ha cliccato "Aggiorna"
#ifdef ZF_DEV
    if (msg == g_msgUpdCheck && msg) { updCheck(true); return true; } // una prova chiede un controllo (windows.cpp)
#endif
    switch (msg) {
    case WM_NCCALCSIZE:
        if (!wp) return false;
        *r = chromeNcCalcSize(hwnd, wp, lp);
        return true;
    case WM_NCHITTEST:
        *r = chromeNcHitTest(hwnd, wp, lp);
        return true;
    case WM_NCMOUSEMOVE: case WM_NCMOUSELEAVE: case WM_NCLBUTTONDOWN: case WM_NCLBUTTONUP: case WM_NCLBUTTONDBLCLK:
        return chromeNcMouse(hwnd, msg, wp);
    case WM_NCRBUTTONUP: // spazio vuoto della barra del titolo: il menu di sistema
        if (wp != HTCAPTION) return false;
        chromeSysMenu(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        return true;
    case WM_APP_GPU:
        UI.gpuRegainTries = 0; // un device nuovo: i tentativi di una finestra su un WARP suo ricominciano
        onGpuReady(); // il device del processo è cambiato (driver pronto, GPU persa e ricreata)
        return true;
    case WM_APP_WARP:
        onOwnWarp((GDev*)lp, (double)wp);
        return true;
    case WM_ENTERSIZEMOVE:
        UI.inSizeMove = true;
        return false;
    case WM_EXITSIZEMOVE:
        UI.inSizeMove = false;
        UI.dirty = true; // in [z]f l'anteprima di un'immagine si rifà alla misura finale
        return false;
    case WM_SIZE:
        menuClose();
        if (UI.viewWnd) MoveWindow(UI.viewWnd, 0, 0, LOWORD(lp), HIWORD(lp), FALSE);
        gfxResize(LOWORD(lp), HIWORD(lp));
        appResized();
        if (G.swap && LOWORD(lp) > 0) { UI.dirty = true; render(); } // ridimensionamento fluido
        return true;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        UI.dirty = true;
        return true;
    }
    case WM_ERASEBKGND:
        if (!G.swap) return false; // prima di D3D: sfondo del tema disegnato da GDI
        *r = 1;
        return true;
    case WM_DPICHANGED: {
        RECT* rc = (RECT*)lp;
        g_dpiTo = HIWORD(wp) / 96.0f; // il SetWindowPos chiede i minimi (WM_GETMINMAXINFO) con la scala di arrivo
        SetWindowPos(hwnd, nullptr, rc->left, rc->top, rc->right - rc->left, rc->bottom - rc->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        g_dpiTo = 0;
        UI.scale = HIWORD(wp) / 96.0f;
        fontCreate(UI.scale);
        iconSetScaled();
        appDpiChanged();
        if (UI.iconMs >= 0) winIconSet(); // prima del primo frame la carica l'app
        UI.dirty = true;
        return true;
    }
    case WM_DESTROY: // poi l'app (appWndProc), con workDrain
        updWindowClosed();
        return false;
    case WM_APP_SETTINGS: settingsFromOther((std::string*)lp, (uint64_t)wp); return true;
    case WM_APP_ICON: onIconResults(); return true;
    case WM_APP_UPDATE: onUpdate((UpdJob*)lp); return true;
    case WM_APP_UPDCLEAN: onUpdClean(); return true;
    case WM_TIMER:
        if (wp == TIMER_GPU) { KillTimer(hwnd, TIMER_GPU); onGpuReady(); UI.dirty = true; return true; }
        if (wp == TIMER_GPU_LOST) { KillTimer(hwnd, TIMER_GPU_LOST); if (UI.gpuLost) devLost(G.d); return true; } // GPU persa: nuovo tentativo
        if (wp == TIMER_TIP) { tipOnTimer(); return true; }
        if (wp == TIMER_TIP_INFO) { tipOnInfoTimer(); return true; }
        if (wp == TIMER_UPD) { updOnTimer(); return true; } // aggiornamento: un controllo al giorno
        return false;
    }
    return false;
}

// La procedura della finestra principale di ogni app (la sua classe): i messaggi comuni, poi quelli
// dell'app; e il tempo di ognuno, per F12 e il registro dei messaggi lenti. Non si contano i cicli
// modali, dove il tempo è dell'utente: spostamento, menu di Windows, trascinamento (g_modalCalls)
static LRESULT CALLBACK uiWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    bool modal = msg == WM_NCLBUTTONDOWN || msg == WM_SYSCOMMAND || msg == WM_NCLBUTTONDBLCLK ||
                 msg == WM_NCRBUTTONDOWN || msg == WM_ENTERSIZEMOVE || msg == WM_ENTERMENULOOP;
    if (msg == WM_ENTERMENULOOP) g_modalCalls++;
    double t0 = modal ? 0 : nowMs();
    int modalBefore = g_modalCalls;
    LRESULT r = 0;
    if (!uiWndProc(hwnd, msg, wp, lp, &r)) r = appWndProc(hwnd, msg, wp, lp);
    if (g_modalCalls != modalBefore) modal = true; // trascinamento o menu di Windows: tempo dell'utente
    if (!modal) {
        double d = nowMs() - t0;
        if (d > UI.slowMsgMs) { UI.slowMsgMs = d; UI.slowMsg = msg; }
        if (d > ui::LOG_MSG_F12) UI.slowMsgCount++;
        if (d > ui::LOG_MSG) hitchLog("messaggio lento", msg, d);
    }
    return r;
}
